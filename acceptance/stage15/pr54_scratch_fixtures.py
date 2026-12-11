"""Generate disposable Core SD file trees from pre-staged synthetic fixture captures."""

import argparse
import hashlib
import json
from pathlib import Path
import stat
import struct


MARKER = b"PPMG\x01\x00\x00\x00"
SD = "pp-diag/"
PRIMARY = SD + "records.bin"
BACKUP = SD + "records.bak"
TEMP = SD + "records.tmp"
MANAGED = SD + "managed.bin"
A = SD + "seq-a.bin"
B = SD + "seq-b.bin"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def checksum(data):
    result = 2166136261
    for byte in data:
        result = ((result ^ byte) * 16777619) & 0xFFFFFFFF
    return result


def sequence_list(data, version, flags):
    require(len(data) >= 16 and struct.unpack_from("<IHH", data) == (0x44494147, version, flags),
            f"expected diagnostic stream v{version} flags={flags}")
    offset = 16
    sequences = []
    while offset < len(data):
        require(len(data) - offset >= 80, "truncated diagnostic frame")
        length, = struct.unpack_from("<I", data, offset)
        end = offset + 4 + length
        require(72 <= length <= 328 and end + 4 <= len(data), "invalid frame size")
        require(checksum(data[offset:end]) == struct.unpack_from("<I", data, end)[0], "invalid frame checksum")
        sequences.append(struct.unpack_from("<Q", data, offset + 32)[0])
        offset = end + 4
    require(len(sequences) <= 256, "diagnostic stream exceeds capacity")
    return sequences


def read_boundary(data):
    require(len(data) == 28, "invalid boundary size")
    magic, version, reserved, generation, through, stored = struct.unpack("<IHHQQI", data)
    require((magic, version, reserved) == (0x51534551, 1, 0) and stored == checksum(data[:24]),
            "invalid sequence boundary")
    return generation, through


def corrupt(data):
    return bytes([data[0] ^ 1]) + data[1:]


def definitions(legacy, managed):
    require(legacy.get(MANAGED) is None and A not in legacy and B not in legacy,
            "legacy seed must predate allocator metadata")
    require(managed[MANAGED] == MARKER, "managed marker differs from the firmware literal")
    history = sequence_list(legacy[PRIMARY], 1, 0)
    current = sequence_list(managed[PRIMARY], 2, 1)
    backup = sequence_list(managed[BACKUP], 2, 1)
    low, high = sorted(read_boundary(managed[path]) for path in (A, B))
    require(low[0] > 0 and high[0] == low[0] + 1 and high[1] == low[1] + 4096,
            "boundary copies must be consecutive reservations")
    retained_history = history[history.index(current[0]):] if current and current[0] in history else []
    require(retained_history and current[:len(retained_history)] == retained_history
            and backup and max(current + backup) <= high[1],
            "inconsistent legacy/managed seed sequences")
    official = {name: content for name, content in legacy.items() if name.startswith("pp-p1/")}
    require(official and official == {name: content for name, content in managed.items() if name.startswith("pp-p1/")},
            "the two seeds must contain identical synthetic official fixtures")
    good = {name: managed[name] for name in (PRIMARY, BACKUP, MANAGED, A, B)}
    anti_fallback = {MANAGED: MARKER, BACKUP: legacy[PRIMARY]}
    cases = {
        "virgin": {},
        "legacy-migration": {PRIMARY: legacy[PRIMARY]},
        "managed-restart": good,
        "corrupt-primary": {**good, PRIMARY: corrupt(good[PRIMARY])},
        "staged-partial": {**good, TEMP: good[PRIMARY][:19]},
        "staged-partial-and-corrupt-primary": {**good, PRIMARY: corrupt(good[PRIMARY]), TEMP: good[PRIMARY][:19]},
        "legacy-fallback-missing-primary": anti_fallback,
        "legacy-fallback-corrupt-primary": {**anti_fallback, PRIMARY: corrupt(good[PRIMARY])},
        "managed-missing-both-peers": {name: data for name, data in good.items() if name not in (A, B)},
        "missing-peer": {name: data for name, data in good.items() if name != A},
        "corrupt-peer": {**good, A: corrupt(good[A])},
    }
    if len(current) >= 255:
        cases["compaction-capacity"] = good
    return {name: {**official, **files} for name, files in cases.items()}


def read_tree(root):
    require((root / "pp-p1").is_dir() and (root / "pp-diag").is_dir(), "expected a staged fixture folder")
    files = {}
    for folder in ("pp-p1", "pp-diag"):
        pending = [root / folder]
        while pending:
            path = pending.pop()
            attributes = getattr(path.lstat(), "st_file_attributes", 0)
            require(not path.is_symlink() and not attributes & stat.FILE_ATTRIBUTE_REPARSE_POINT,
                    "links are invalid in fixture staging")
            if path.is_file():
                files[path.relative_to(root).as_posix()] = path.read_bytes()
            elif path.is_dir():
                pending.extend(path.iterdir())
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("legacy", type=Path)
    parser.add_argument("managed", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--synthetic-scratch", action="store_true",
                        help="confirm both inputs are PC-staged synthetic scratch fixtures")
    args = parser.parse_args()
    require(args.synthetic_scratch, "confirm synthetic scratch fixture inputs")
    for seed in (args.legacy.resolve(), args.managed.resolve()):
        require(not args.output.resolve().is_relative_to(seed), "keep generated output separate from inputs")
    cases = definitions(read_tree(args.legacy), read_tree(args.managed))
    args.output.mkdir(parents=True, exist_ok=False)
    manifest = {}
    for case, files in cases.items():
        manifest[case] = {}
        for name, data in files.items():
            path = args.output / case / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
            manifest[case][name] = {"bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()}
    (args.output / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
