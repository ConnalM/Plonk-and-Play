"""Exercise the PC utilities with synthetic data and a loopback HTTP server."""

from contextlib import redirect_stdout
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import io
import json
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory
from threading import Thread
from types import SimpleNamespace
import unittest
from unittest.mock import patch
from urllib.parse import urlsplit

import pr54_export_bench as export
import pr54_artifact_preflight as preflight
import pr54_scratch_fixtures as fixtures


def with_checksum(data):
    return data + struct.pack("<I", fixtures.checksum(data))


def stream(version, flags, sequences):
    header = struct.pack("<IHHQ", 0x44494147, version, flags, 0)
    return header + b"".join(with_checksum(struct.pack("<I28xQ36x", 72, sequence)) for sequence in sequences)


def boundary(generation, through):
    return with_checksum(struct.pack("<IHHQQ", 0x51534551, 1, 0, generation, through))


def jsonl(*rows):
    return b"".join((json.dumps(row) + "\n").encode() for row in rows)


HEADER = {"type": "header", "schema": "pp-diagnostics-v1", "sourceCommit": export.SOURCE,
          "appElfSha256": export.ELF, "snapshotSource": "settled-cache", "snapshotRecords": 5}
RECORDS = tuple({"type": "record", "sequence": index, "payload": "x" * 250} for index in range(5))
FOOTER = {"type": "summary", "complete": True, "records": 5, "snapshotRecords": 5, "evidenceIncomplete": False}
BODY = jsonl(HEADER, *RECORDS, FOOTER)


class MockExport(BaseHTTPRequestHandler):
    def log_message(self, *_args):
        pass

    def do_GET(self):
        if self.path != "/diag/download":
            self.send_error(404)
            return
        self.send_response(200)
        self.send_header("Content-Length", str(len(BODY)))
        self.end_headers()
        self.wfile.write(BODY)


class PcAcceptanceTest(unittest.TestCase):
    def test_preflight_rejects_unpinned_archive(self):
        with TemporaryDirectory() as directory:
            wrong = Path(directory) / "wrong.zip"
            wrong.write_bytes(b"unreviewed archive")
            with self.assertRaisesRegex(ValueError, "archive digest mismatch"):
                preflight.verify_archive(wrong, preflight.PINNED["candidate"])

    def test_fixture_cli_writes_only_new_output(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            legacy, managed, output = (root / name for name in ("legacy", "managed", "output"))
            for seed in legacy, managed:
                (seed / "pp-p1").mkdir(parents=True)
                (seed / "pp-p1" / "seed.dat").write_bytes(b"synthetic")
                (seed / "pp-diag").mkdir()
            original = stream(1, 0, [8, 9])
            (legacy / fixtures.PRIMARY).write_bytes(original)
            (managed / fixtures.PRIMARY).write_bytes(stream(2, 1, range(9, 264)))
            (managed / fixtures.BACKUP).write_bytes(stream(2, 1, [8, 9]))
            (managed / fixtures.MANAGED).write_bytes(fixtures.MARKER)
            (managed / fixtures.A).write_bytes(boundary(1, 9))
            (managed / fixtures.B).write_bytes(boundary(2, 4105))
            subprocess.run([sys.executable, fixtures.__file__, str(legacy), str(managed), str(output),
                            "--synthetic-scratch"], check=True)
            manifest = json.loads((output / "manifest.json").read_text(encoding="utf-8"))
            self.assertIn("compaction-capacity", manifest)
            self.assertEqual((output / "legacy-migration" / fixtures.PRIMARY).read_bytes(), original)
            self.assertEqual((legacy / fixtures.PRIMARY).read_bytes(), original)

    def test_fixture_cut_points_and_official_isolation(self):
        official = {"pp-p1/fixture.dat": b"synthetic"}
        legacy = {**official, fixtures.PRIMARY: stream(1, 0, [8, 9])}
        managed = {**official, fixtures.PRIMARY: stream(2, 1, [8, 9, 10]),
                   fixtures.BACKUP: stream(2, 1, [8, 9]), fixtures.MANAGED: fixtures.MARKER,
                   fixtures.A: boundary(1, 9), fixtures.B: boundary(2, 4105)}
        cases = fixtures.definitions(legacy, managed)
        self.assertEqual(len(cases), 11)
        self.assertEqual(cases["virgin"], official)
        self.assertEqual(cases["legacy-fallback-missing-primary"],
                         {**official, fixtures.BACKUP: legacy[fixtures.PRIMARY], fixtures.MANAGED: fixtures.MARKER})
        self.assertEqual(cases["missing-peer"][fixtures.B], managed[fixtures.B])
        self.assertNotIn(fixtures.A, cases["missing-peer"])
        both_missing = cases["managed-missing-both-peers"]
        self.assertEqual(both_missing[fixtures.PRIMARY], managed[fixtures.PRIMARY])
        self.assertNotIn(fixtures.A, both_missing)
        self.assertNotIn(fixtures.B, both_missing)
        self.assertEqual(cases["staged-partial"][fixtures.TEMP], managed[fixtures.PRIMARY][:19])
        self.assertNotEqual(cases["corrupt-primary"][fixtures.PRIMARY], managed[fixtures.PRIMARY])
        for case in cases.values():
            self.assertEqual(case["pp-p1/fixture.dat"], official["pp-p1/fixture.dat"])
        with self.assertRaisesRegex(ValueError, "marker"):
            fixtures.definitions(legacy, {**managed, fixtures.MANAGED: b"bad"})
        with self.assertRaisesRegex(ValueError, "checksum"):
            fixtures.definitions(legacy, {**managed, fixtures.PRIMARY: managed[fixtures.PRIMARY][:-1] + b"\xff"})

    def test_export_contract_failures(self):
        export.check_export(BODY)
        with self.assertRaisesRegex(ValueError, "incomplete"):
            export.check_export(jsonl(HEADER, *RECORDS, {**FOOTER, "complete": False}))
        with self.assertRaisesRegex(ValueError, "abort"):
            export.check_export(BODY, complete=False)
        with self.assertRaisesRegex(ValueError, "provenance"):
            export.check_export(jsonl({**HEADER, "sourceCommit": "wrong"}, *RECORDS, FOOTER))
        with self.assertRaisesRegex(ValueError, "canary"):
            export.check_export(jsonl(HEADER, *RECORDS[:-1], {"type": "record", "payload": "scratch-canary"},
                                      FOOTER), canary="scratch-canary")

    def test_normal_throttled_and_aborted_loopback(self):
        with TemporaryDirectory() as directory, ThreadingHTTPServer(("127.0.0.1", 0), MockExport) as server:
            thread = Thread(target=server.serve_forever)
            thread.start()
            try:
                target = urlsplit(f"http://127.0.0.1:{server.server_port}")
                output = Path(directory)
                normal = export.download(target, "normal", output, None)
                throttled = export.download(target, "throttled", output, None)
                with patch.object(export, "MIN_ABORT_SECONDS", 0.04), patch.object(export, "PACED_SAMPLE_BYTES", 128):
                    aborted = export.download(target, "aborted", output, None)
                self.assertEqual(normal["sha256"], throttled["sha256"])
                self.assertNotEqual(normal["sha256"], aborted["sha256"])
                self.assertLessEqual(aborted["request_ns"], aborted["closed_ns"])
            finally:
                server.shutdown()
                thread.join()

    def test_comparison_requires_observed_overlap(self):
        details = {"entries": [{"lane": lane, "records": [{"lapTime": 1150000}] * 10} for lane in (1, 2)]}
        events = [{"lap": lap, "lane": lane, "submitted_ns": lap * 100,
                   "confirmed_ns": lap * 100 + 10, "monotonic_ns": lap * 1150000000}
                  for lap in range(1, 11) for lane in (1, 2)]
        for event in events:
            if event["lane"] == 2:
                event["submitted_ns"] += 4
        with TemporaryDirectory() as directory:
            base, observed = (Path(directory) / name for name in ("base", "observed"))
            base.mkdir()
            observed.mkdir()
            export.save_json(base / "race.json", {"case": "baseline", "source": export.SOURCE, "details": details})
            export.save_json(observed / "race.json", {"case": "normal", "source": export.SOURCE, "details": details,
                                                     "transfer": {"request_ns": 0, "closed_ns": 1200}})
            export.save_json(observed / "crossings.json", events)
            args = SimpleNamespace(baseline=base, observed=observed, packet_ns=[90, 220])
            with redirect_stdout(io.StringIO()) as report:
                self.assertEqual(export.compare(args), 0)
            self.assertTrue(json.loads(report.getvalue())["overlap_qualified"])
            args.packet_ns = [103, 220]
            with redirect_stdout(io.StringIO()) as report:
                self.assertEqual(export.compare(args), 2)
            self.assertEqual(json.loads(report.getvalue())["complete_pairs"], [2])
            args.packet_ns = [90, 120]
            with redirect_stdout(io.StringIO()):
                self.assertEqual(export.compare(args), 2)
            args.packet_ns = [-1, 220]
            with self.assertRaisesRegex(ValueError, "wire times"):
                export.compare(args)

    def test_busy_wait_honours_retry_and_stops(self):
        with patch.object(export, "download", side_effect=[export.ExportBusy(2), {"sha256": "ok"}]), patch.object(
            export.time, "sleep"
        ) as sleep:
            self.assertEqual(export.wait_for_export(None, "retry", None, None), {"sha256": "ok"})
            sleep.assert_called_once_with(2)
        with patch.object(export, "download", side_effect=export.ExportBusy(60)):
            with self.assertRaisesRegex(ValueError, "remained unavailable"):
                export.wait_for_export(None, "preflight", None, None)


if __name__ == "__main__":
    unittest.main()
