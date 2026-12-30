"""Reassemble bounded AUX trace rows from Dal's UART JSONL capture files."""

import argparse
import json
import re
import sys


PAYLOAD = 56
PART = re.compile(r"\[AUXPART\] row=(\d+) offset=(\d+) total=(\d+) (.*)$")


def decode(stream, source):
    rows = {}
    damaged = set()
    for line in stream:
        item = json.loads(line)
        role = item["role"]
        stamp = item["host_monotonic_ns"]
        for text in item["text"].splitlines():
            match = PART.search(text)
            if not match:
                if "[AUXMATCH]" in text:
                    print(f"{source}: {text}", file=sys.stderr)
                continue
            row, offset, total = map(int, match.groups()[:3])
            payload = match[4]
            key = (role, row)
            if (not 0 < total < 512 or not 0 <= offset < total or offset % PAYLOAD
                    or len(payload) != min(PAYLOAD, total - offset)):
                damaged.add(key)
                continue
            item_row = rows.setdefault(key, {"total": total, "parts": {}, "first": stamp, "last": stamp})
            if total != item_row["total"] or offset in item_row["parts"]:
                damaged.add(key)
                continue
            item_row["parts"][offset] = payload
            item_row["first"] = min(item_row["first"], stamp)
            item_row["last"] = max(item_row["last"], stamp)

    result = []
    for role, row in sorted(rows.keys() | damaged):
        key = (role, row)
        if key in damaged:
            print(f"{source}: damaged row {role}/{row}", file=sys.stderr)
            continue
        item_row = rows[key]
        offsets = range(0, item_row["total"], PAYLOAD)
        if any(offset not in item_row["parts"] for offset in offsets):
            print(f"{source}: incomplete row {role}/{row}", file=sys.stderr)
            continue
        text = "".join(item_row["parts"][offset] for offset in offsets)
        if not text.startswith("[AUXMATCH]"):
            print(f"{source}: invalid row {role}/{row}", file=sys.stderr)
            continue
        result.append({
            "role": role, "row": row, "first_host_monotonic_ns": item_row["first"],
            "last_host_monotonic_ns": item_row["last"], "text": text,
        })
    for role in {key[0] for key in rows.keys() | damaged}:
        observed = sorted(row for stream_role, row in rows.keys() | damaged if stream_role == role)
        previous = 0
        for row in observed:
            if row > previous + 1:
                print(f"{source}: missing rows {role}/{previous + 1}..{row - 1}", file=sys.stderr)
            previous = row
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("uart_jsonl", type=argparse.FileType("r", encoding="utf-8"), nargs="+")
    args = parser.parse_args()
    records = [record for stream in args.uart_jsonl for record in decode(stream, stream.name)]
    for record in sorted(records, key=lambda item: item["first_host_monotonic_ns"]):
        print(json.dumps(record))


if __name__ == "__main__":
    main()
