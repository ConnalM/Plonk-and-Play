"""Owner-approved, scratch-only Core engineering bench collection and offline review."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import http.client
import json
from pathlib import Path
import socket
import statistics
import time
from urllib.parse import urlsplit

import multiclient_http_acceptance as bench
from pr54_artifact_preflight import PINNED


SOURCE = PINNED["candidate"]["source_sha"]
ELF = PINNED["candidate"]["elf_sha256"]
CASES = ("baseline", "normal", "throttled", "aborted")
PERIOD = 1.15
PACED_BYTES_PER_SECOND = 12_000
PACED_SAMPLE_BYTES = 768
MIN_ABORT_SECONDS = 3 * PERIOD
READINESS_SECONDS = 20
MAX_PACED_SNAPSHOT_BYTES = 90_000


def require(condition, message):
    if not condition:
        raise ValueError(message)


def save_json(path, value):
    path.write_text(json.dumps(value, indent=2) + "\n", encoding="utf-8")


def check_export(raw, complete=True, canary=None):
    require(raw.endswith(b"\n") or not complete, "NDJSON ended mid-line")
    lines = raw.splitlines() if raw.endswith(b"\n") else raw.splitlines()[:-1]
    require(bool(lines), "missing complete NDJSON header")
    rows = [json.loads(line) for line in lines]
    header = rows[0]
    require(header.get("type") == "header" and header.get("schema") == "pp-diagnostics-v1"
            and header.get("sourceCommit") == SOURCE and header.get("appElfSha256") == ELF
            and header.get("snapshotSource") == "settled-cache", "unexpected export provenance")
    if canary:
        require(canary.encode() not in raw and all(canary not in json.dumps(row, ensure_ascii=False) for row in rows),
                "redaction canary present")
    if complete:
        footer = rows[-1]
        require(footer.get("type") == "summary" and footer.get("complete") is True
                and not footer.get("evidenceIncomplete"), "export incomplete")
        require(footer.get("records") == footer.get("snapshotRecords") == header.get("snapshotRecords")
                == len(rows) - 2 and all(row.get("type") == "record" for row in rows[1:-1]),
                "export records/count mismatch")
    else:
        require(len(rows) >= 2 and rows[1].get("type") == "record"
                and all(row.get("type") != "summary" for row in rows),
                "abort must follow at least one complete record and precede the summary")
    return hashlib.sha256(raw).hexdigest()


class ExportConnection(http.client.HTTPConnection):
    def __init__(self, target, receive_buffer, timeout):
        super().__init__(target.hostname, target.port, timeout=timeout)
        self.receive_buffer = receive_buffer

    def connect(self):
        # Set the buffer before connect so TCP negotiates the intended receive window.
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as probe:
            if self.receive_buffer:
                probe.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, self.receive_buffer)
            probe.settimeout(self.timeout)
            probe.connect((self.host, self.port))
            self.sock = probe.dup()


class ExportBusy(Exception):
    pass


def download(target, case, out, canary, timeout=12):
    paced = case in ("throttled", "aborted")
    connection = ExportConnection(target, 1024 if paced else None, timeout)
    body = bytearray()
    response = None
    try:
        connection.connect()
        meta = {"local": connection.sock.getsockname(), "remote": connection.sock.getpeername(),
                "receive_buffer": connection.sock.getsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF),
                "request_ns": time.time_ns()}
        requested = time.monotonic()
        connection.request("GET", "/diag/download", headers={"Connection": "close"})
        response = connection.getresponse()
        if response.status == 503 and case in ("preflight", "retry"):
            retry_after = response.getheader("Retry-After")
            raise ExportBusy(int(retry_after) if retry_after and retry_after.isdecimal() else 2)
        require(response.status == 200, f"{case} export HTTP {response.status}")
        with (out / f"{case}.ndjson").open("xb") as raw:
            while piece := response.read1(PACED_SAMPLE_BYTES if paced else 8192):
                received = time.monotonic()
                require(received < requested + 20, "client-side capture deadline exceeded")
                meta.setdefault("first_read_ns", time.time_ns())
                raw.write(piece)
                body.extend(piece)
                require(len(body) <= 2_000_000, "export exceeded capture bound")
                if case == "aborted" and received - requested >= MIN_ABORT_SECONDS and body.count(b"\n") >= 2:
                    break
                if paced:
                    time.sleep(max(0, requested + len(body) / PACED_BYTES_PER_SECOND - time.monotonic()))
    finally:
        if response is not None:
            response.close()
        connection.close()
    meta["closed_ns"] = time.time_ns()
    meta["bytes"] = len(body)
    meta["sha256"] = check_export(bytes(body), complete=case != "aborted", canary=canary)
    return meta


def wait_for_export(target, case, output, canary):
    deadline = time.monotonic() + READINESS_SECONDS
    while True:
        try:
            return download(target, case, output, canary, timeout=min(12, max(0.1, deadline - time.monotonic())))
        except ExportBusy as busy:
            delay = max(1, busy.args[0])
            if time.monotonic() + delay >= deadline:
                raise ValueError(f"{case}: diagnostic sender remained unavailable") from busy
            time.sleep(delay)


def stored_records(owner):
    history, records = bench.record_snapshot(owner)
    return {"history": history, "records": list(records), "racers": bench.get_json(owner, "/racers")}


def capture(args):
    target = urlsplit(args.url)
    require(args.approved_scratch and target.scheme == "http" and target.hostname
            and not (target.username or target.password or target.path.strip("/") or target.query or target.fragment),
            "provide an explicitly approved scratch Core HTTP origin")
    args.output.mkdir(parents=True, exist_ok=False)
    bench.BASE = args.url.rstrip("/")
    owner, _ = bench.client()
    spectator, _ = bench.client()
    require(bench.state(owner)["lifecycle"] == "READY", "scratch Core must be READY")
    # Pin provenance and validate an in-budget settled cache before any POST.
    preflight = wait_for_export(target, "preflight", args.output, args.canary)
    if args.case in ("throttled", "aborted"):
        require(preflight["bytes"] <= MAX_PACED_SNAPSHOT_BYTES,
                "pace budget exceeded: use a smaller settled snapshot")
    if args.case == "aborted":
        require(preflight["bytes"] > MIN_ABORT_SECONDS * PACED_BYTES_PER_SECOND + 2 * PACED_SAMPLE_BYTES,
                "snapshot too small for a paced mid-stream abort window")
    proposal = bench.get_json(owner, "/proposal")
    require(proposal["mode"] == "LAP_RACE" and proposal["lapTarget"] == 10
            and proposal["activeLanes"] == 2 and proposal["finishBehaviour"] == "COMPLETE_FULL_RACE_DISTANCE",
            "configure a two-lane, ten-lap scratch proposal with full race distance first")
    bench.acquire_owner(owner, spectator)
    pre = stored_records(owner)
    save_json(args.output / "before.json", pre)
    bench.arm_simulation(owner)
    race = bench.start_simulated(owner, 54001)
    events = []
    end_by_lane = {}
    start = time.monotonic()
    try:
        with ThreadPoolExecutor(max_workers=1) as executor:
            transfer = None
            for lap in range(1, 11):
                time.sleep(max(0, start + lap * PERIOD - time.monotonic()))
                for lane in (1, 2):
                    time.sleep(max(0, end_by_lane.get(lane, 0) + PERIOD - time.monotonic()))
                    submitted_ns = time.time_ns()
                    monotonic_ns = time.monotonic_ns()
                    outcome = bench.fixture(owner, f"lane{lane}")
                    end_by_lane[lane] = time.monotonic()
                    event = {"lap": lap, "lane": lane, "submitted_ns": submitted_ns,
                             "monotonic_ns": monotonic_ns, "ack_ns": time.time_ns(), "outcome": outcome}
                    events.append(event)
                    if lap == 2 and lane == 1 and args.case != "baseline":
                        transfer = executor.submit(download, target, args.case, args.output, args.canary)
                observed = bench.wait_until(lambda: bench.state(owner),
                    lambda state: len(state["entries"]) == 2 and all(row["laps"] == lap for row in state["entries"]),
                    timeout=4)
                confirmed_ns = time.time_ns()
                for event in events[-2:]:
                    event["confirmed_ns"] = confirmed_ns
                require(observed["resultValid"] and observed["raceIntegrity"] == "OK", "race integrity fault")
                require(bench.context(owner)["isMaster"], "Race Director authority lost")
            witness = transfer.result() if transfer else None
        bench.wait_until(lambda: bench.state(owner), lambda s: s["resultSealed"], timeout=15)
        results = bench.get_json(owner, "/results")
        details = bench.get_json(owner, "/details")
        require(results["sealed"] and results["valid"]
                and {e["lane"]: e["classifiedLaps"] for e in results["entries"]} == {1: 10, 2: 10},
                "sealed classification is not ten laps per lane")
        require({e["lane"]: e["rank"] for e in results["entries"]} == {1: 1, 2: 2},
                "unexpected race order")
        require(details["sealed"] and {e["lane"] for e in details["entries"]} == {1, 2},
                "expected two sealed Details entries")
        for entry in details["entries"]:
            require([lap["lapNumber"] for lap in entry["records"]] == list(range(1, 11))
                    and all(lap["valid"] and lap["lapTime"] > 0 for lap in entry["records"]),
                    "invalid authoritative lap details")
        result = bench.operation(owner, "/request/race-again", 54002)
        require(result["result"] == "ACCEPTED", "Race Again was rejected")
        bench.wait_state(owner, "READY", timeout=15)
        if args.case == "aborted":
            wait_for_export(target, "retry", args.output, args.canary)
        post = stored_records(owner)
        save_json(args.output / "after.json", post)
        require(pre == post, "official History, records or Racers changed")
        save_json(args.output / "race.json", {"case": args.case, "source": SOURCE, "go_us": race["scheduledGo"],
                  "transfer": witness, "details": details, "results": results})
    finally:
        save_json(args.output / "crossings.json", events)


def compare(args):
    baseline = json.loads((args.baseline / "race.json").read_text(encoding="utf-8"))
    observed = json.loads((args.observed / "race.json").read_text(encoding="utf-8"))
    events = json.loads((args.observed / "crossings.json").read_text(encoding="utf-8"))
    require(baseline["case"] == "baseline" and observed["case"] in CASES[1:] and
            baseline["source"] == observed["source"] == SOURCE, "expected matched exact-build captures")
    # Use peer-to-host TCP payload times from the actual diagnostic stream.
    # Client reads, connection teardown and retransmissions are excluded.
    require(len(args.packet_ns) >= 2 and args.packet_ns == sorted(set(args.packet_ns)),
            "supply at least two ordered distinct on-wire payload timestamps")
    transfer = observed["transfer"]
    require(transfer["request_ns"] <= args.packet_ns[0] < args.packet_ns[-1] <= transfer["closed_ns"],
            "wire times must be inside this request's timestamps")
    overlapped = [e for e in events if args.packet_ns[0] <= e["submitted_ns"]
                  and e["confirmed_ns"] <= args.packet_ns[-1]]
    complete_pairs = [lap for lap in range(1, 11)
                      if {e["lane"] for e in overlapped if e["lap"] == lap} == {1, 2}]
    report = {"overlapped_crossings": overlapped, "complete_pairs": complete_pairs,
              "overlap_qualified": len(complete_pairs) >= 2,
              "timing_release_verdict": "pending review of timing resolution, observed baseline and serial logs",
              "lanes": {}}
    baseline_lanes = {entry["lane"]: entry["records"] for entry in baseline["details"]["entries"]}
    for entry in observed["details"]["entries"]:
        lane = entry["lane"]
        base = baseline_lanes[lane]
        current = entry["records"]
        requests = [e["monotonic_ns"] for e in events if e["lane"] == lane]
        baseline_delta = [current[i]["lapTime"] - base[i]["lapTime"] for i in range(1, 10)]
        injection_delta = [current[i]["lapTime"] - (requests[i] - requests[i - 1]) / 1000
                           for i in range(1, 10)]
        report["lanes"][lane] = {"go_to_first_us": current[0]["lapTime"],
                                  "baseline_first_us": base[0]["lapTime"],
                                  "median_absolute_baseline_delta_us": statistics.median(map(abs, baseline_delta)),
                                  "max_absolute_baseline_delta_us": max(map(abs, baseline_delta)),
                                  "median_absolute_host_delta_us": statistics.median(map(abs, injection_delta)),
                                  "max_absolute_host_delta_us": max(map(abs, injection_delta))}
    print(json.dumps(report, indent=2))
    return 0 if report["overlap_qualified"] else 2


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    collect = commands.add_parser("capture")
    collect.add_argument("case", choices=CASES)
    collect.add_argument("url")
    collect.add_argument("output", type=Path)
    collect.add_argument("--approved-scratch", action="store_true")
    collect.add_argument("--canary")
    review = commands.add_parser("compare")
    review.add_argument("baseline", type=Path)
    review.add_argument("observed", type=Path)
    review.add_argument("packet_ns", metavar="TCP_PAYLOAD_EPOCH_NS", nargs="+", type=int)
    args = parser.parse_args()
    if args.command == "capture":
        capture(args)
        return 0
    return compare(args)


if __name__ == "__main__":
    raise SystemExit(main())
