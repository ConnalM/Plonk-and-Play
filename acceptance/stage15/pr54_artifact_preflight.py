"""Verify the two reviewed engineering archives and stage app0 files on the laptop."""

import argparse
import hashlib
import io
import json
from pathlib import Path
import struct
import zipfile


MANIFEST = Path(__file__).with_name("pr54_bench_candidate.json")
PINNED = json.loads(MANIFEST.read_text(encoding="utf-8"))


def require(condition, message):
    if not condition:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def verify_archive(path, pin):
    archive = path.read_bytes()
    require(digest(archive) == pin["archive_sha256"], f"{path.name}: archive digest mismatch")
    with zipfile.ZipFile(io.BytesIO(archive)) as source:
        members = source.namelist()
        manifest = dict(line.split(maxsplit=1)[::-1] for line in
                        source.read("SHA256SUMS.txt").decode("ascii").splitlines())
        require(len(members) == len(set(members)) and set(manifest) == set(members) - {"SHA256SUMS.txt"},
                "archive manifest entries do not match")
        for name, expected in manifest.items():
            require(digest(source.read(name)) == expected, f"archive entry hash mismatch: {name}")
        require(source.read("core-source-sha.txt").decode("ascii").strip() == pin["source_sha"],
                "archive source SHA mismatch")
        app = source.read("pp_core_config.bin")
        elf = source.read("pp_core_config.elf")
        partition = source.read("partition-table.bin")
        flash = json.loads(source.read("flasher_args.json"))
    require(len(app) == pin["app_bytes"] and digest(app) == pin["app_sha256"], "application pin mismatch")
    require(digest(elf) == pin["elf_sha256"] and app[176:208] == hashlib.sha256(elf).digest(),
            "ELF pin or embedded app descriptor mismatch")
    require(app[0] == 0xE9 and struct.unpack_from("<H", app, 12)[0] == 9
            and struct.unpack_from("<I", app, 32)[0] == 0xABCD5432, "expected ESP32-S3 application")
    require(app[23] == 1 and hashlib.sha256(app[:-32]).digest() == app[-32:], "invalid ESP image hash")
    require(digest(partition) == PINNED["partition_sha256"], "unexpected partition table")
    app0 = [(row[1], row[2], row[3], row[4]) for row in struct.iter_unpack("<HBBII16sI", partition)
            if row[0] == 0x50AA and row[5].rstrip(b"\0") == b"app0"]
    offset, capacity = int(PINNED["app0_offset"], 0), int(PINNED["app0_capacity"], 0)
    require(app0 == [(0, 16, offset, capacity)] and int(flash["app"]["offset"], 0) == offset
            and len(app) <= capacity, "app0 offset, slot or capacity mismatch")
    return app


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("candidate_zip", type=Path)
    parser.add_argument("rollback_zip", type=Path)
    parser.add_argument("new_pc_output", type=Path)
    args = parser.parse_args()
    roles = {"candidate": args.candidate_zip, "rollback": args.rollback_zip}
    staged = {role: verify_archive(path, PINNED[role]) for role, path in roles.items()}
    args.new_pc_output.mkdir(parents=True, exist_ok=False)
    for role, image in staged.items():
        (args.new_pc_output / f"{role}-app0.bin").write_bytes(image)
    report = {**PINNED, "verification": "offline archive, descriptor and app0 fit passed",
              "device_checks": "pending separate owner approval"}
    (args.new_pc_output / "preflight.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"Archive preflight PASS. Local evidence: {args.new_pc_output / 'preflight.json'}")


if __name__ == "__main__":
    main()
