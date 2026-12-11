# PR #54 Core scratch acceptance preparation

Candidate source `33feb3b231081b6278e28256cde3a52209690b37` on draft PR #56. This package prepares evidence collection for the [S1–S11 procedure](../../docs/CORE_SD_HISTORY_TRACK_RECORDS_PLAN.md). Physical execution requires separate approval from Connal. Run the tools on ConnalLaptop. The PC preparation branch contains the app and ELF provenance pins in [pr54_bench_candidate.json](pr54_bench_candidate.json).

## Installation and rollback preflight

| Role | Source | Engineering archive | App0 image |
| --- | --- | --- | --- |
| Candidate | `33feb3b231081b6278e28256cde3a52209690b37` | [16559725345](https://github.com/ConnalM/Plonk-and-Play/actions/runs/48850989813/artifacts/16559725345) | 1,339,488 bytes, SHA-256 `b718ee27c264f03c8c400f192283962bfc2dae5b6431e9aea5415a32ab78be4a` |
| Rollback | `162eaf1aafca30b7d7a13f77336f2bb1f5f8e366` | [16179249891](https://github.com/ConnalM/Plonk-and-Play/actions/runs/48090670207/artifacts/16179249891) | 1,331,616 bytes, SHA-256 `72fe62a8a5528148e561f8757c8a41a31faa0b010fbafec9828b0ac88a9103c7` |

Both archives must be available locally before an approved install. Verify the manifest, source SHA and ESP image/ELF identity. The retained partition binary hash is `bd0f7954aca2ef7d925ee21aaa1f3dc8822d1d6ce5cbbd26a135e5886bfff6ce`; the app0 offset is `0x10000` and size is `0x640000`. Preserve the rollback archive past its GitHub expiry on 15 December. Use the installed rollback revision shown above unless Connal approves a different exact image.

### Laptop-only preflight

With both ZIPs in a laptop folder, stage and verify their exact app0 binaries:

```powershell
python acceptance/stage15/pr54_artifact_preflight.py CANDIDATE_ZIP ROLLBACK_ZIP NEW_PC_OUTPUT
```

Use a new output folder on the laptop's internal drive. The command validates both archive manifests, source and ELF pins, application descriptors and app0 layout, then creates `candidate-app0.bin`, `rollback-app0.bin` and `preflight.json`. The same candidate source and ELF pins govern the export collector. No device or SD access is needed for this step.

### Device and spare-card handover after approval

1. Connal approves the exact candidate, rollback and independent Core MAC `14:C1:9F:3A:91:50` with the bench powered and available. Before any write, verify current port, MAC, live partition and active app0, then read back the installed app bytes and confirm the rollback hash. Verify bootloader, partition, OTA data and NVS locations remain outside the planned write.
2. Under approval, record pre-change read-only History and readable linked Details, PBs, Track Record, Racers, saved proposal and authority/network state. Preserve the known unreadable rows as part of the baseline. Keep private evidence local.
3. Connal powers off and labels, removes and stores the owner SD offline. Prepare a separate expendable FAT32 card with a restorable, hashed fixture. Before first power-on of the candidate, confirm the owner card is absent. Al can capture hashes, export/serial logs and comparisons. Card swaps and power isolation are physical steps for Connal.
4. The approved installation writes app0 only. Verify full application byte-for-byte readback, READY and the exact source plus application descriptor from the export. Run each approved case from its named fixture. Stop on an unexplained failure and preserve the evidence before altering the scratch state.
5. After the campaign, restore the approved rollback with the owner card still offline. Confirm the rollback app readback and READY, then power off. With approval to return to service, Connal reinstalls the untouched owner card. Compare the original read-only baseline before returning it to service.

Use the installed ESP32-S3 tool only after device access is authorised. Confirm the port and MAC before the read-only commands below. Save the live readbacks to the same laptop evidence folder and compare their SHA-256 hashes with the matching retained evidence. The partition table occupies a full sector on flash, so compare the table binary prefix and erased padding with the retained readback. If the installed application hash or active slot differs, stop and have Connal identify the correct rollback.

```powershell
python -m esptool --chip esp32s3 --port BENCH_PORT read_mac
python -m esptool --chip esp32s3 --port BENCH_PORT read_flash 0x8000 0x1000 live-partition-sector.bin
python -m esptool --chip esp32s3 --port BENCH_PORT read_flash 0xe000 0x2000 live-ota-data.bin
python -m esptool --chip esp32s3 --port BENCH_PORT read_flash 0x10000 1331616 installed-app0.bin
Get-FileHash -Algorithm SHA256 .\installed-app0.bin
```

Connal has a designated 1 GB FAT32 spare card. Confirm its label and actual volume before copying any generated files, and keep the owner card offline once removed. First save a restorable image of the spare and record its SHA-256. The offline fixture generator expects approved synthetic official seed files, a v1 diagnostic capture and a managed post-compaction v2 capture. If those seeds are unavailable, run only the separately qualified virgin-card case and leave the dependent cases open until the seeds are staged and identified. Fabricated test results never qualify as official records.

## Offline fixture preparation

Use Python 3.11 or newer. Run `python acceptance/stage15/pr54_scratch_fixtures.py LEGACY_STAGE MANAGED_STAGE NEW_PC_OUTPUT --synthetic-scratch` against two PC-staged synthetic file trees. Both must contain the same pre-existing synthetic `pp-p1` records produced by an approved fixture. The legacy capture needs a verified v1 `pp-diag/records.bin`. Take the managed capture after compaction, with a migrated v2 primary, a verified v2 backup and both QSEQ files. The initial migration leaves a v1 backup. The input seeds must retain enough of the original history to satisfy the generator’s validated sequence prefix. Keep the input captures and hashes. The script validates file format, frame hashes, sequence bounds, the managed marker, and the unchanged official source files before generating new file trees and a SHA-256 manifest. It leaves both inputs untouched. A compaction case is produced only when the supplied managed stream holds 255 or 256 records.

The exact managed marker is eight bytes `50 50 4d 47 01 00 00 00` (`PPMG\x01\x00\x00\x00`). It is written and verified before v1 publication. The recovery cases include a corrupt primary with a valid v2 backup, partial staged files alone and with primary damage, managed legacy-backup fallback with missing or corrupt primary and both peers absent, and missing/corrupt individual QSEQ peers. A separate initialized v2 case preserves both record files and removes both QSEQ copies so it exercises the reservation gate after successful file selection. For each case, restore the fixture to scratch while disconnected from Core, verify the manifest, and record before/after file manifests, diagnostic visibility, sequence conditions and the unchanged official fixture. The legacy fallback and missing/corrupt reservation cases must fail closed for new durable sequences. A valid v2 fallback must preserve available history and continue above the recorded durable boundary. Do not credit an offline cut-point image as a live power-cut test.

Live insertion, instrumented mid-write interruption, and positive official physical storage writes stay open unless the prerequisites in S2/S5–S9 are separately established. Simulated races qualify only for isolation and preservation of existing official data.

## Concurrent race and download evidence

1. Use a separate restored virgin or managed healthy scratch timing fixture with identical, stable official records and enough diagnostic headroom for all 20 crossings and associated events without compaction. Keep enough prepared snapshot data for a meaningful transfer. Use a saved two-lane, ten-lap Lap Race proposal with Complete Full Race Distance on an idle engineering Core. Keep all other Browser controllers disconnected. Capture COM serial and a PC packet trace from before START through Race Again. Confirm READY and an in-budget settled snapshot before each race.
2. For each fresh scratch restore, run `python acceptance/stage15/pr54_export_bench.py capture MODE http://SCRATCH_CORE NEW_CAPTURE_DIR --approved-scratch --canary NONSECRET_CANARY`. Select `baseline`, `normal`, `throttled`, and `aborted`. Use the nonsecret canary only after introducing it through an approved field covered by redaction. A quiet omission cannot demonstrate redaction if the canary was never supplied. The baseline race has no concurrent transfer. The helper first validates settled export provenance in READY, then uses the existing correlated fixture and Race Director flows. It saves raw bodies, endpoint tuple, local times, paired accepted crossings, authoritative result/Details and before/after official projections. Both paced cases target 12,000 bytes/s and reject snapshots above 90,000 bytes to leave margin before the firmware’s 10-second worker deadline. The abort case requires room for at least 3.45 seconds of paced reads, closes mid-stream after a record and before the footer, then checks a fresh complete export after READY. Preflight and retry honour transient HTTP 503 Retry-After within the readiness window. Inspect COM serial and V21 display independently.
3. From the packet trace, select the matching `/diag/download` TCP stream using the recorded endpoint tuple and request time. Use the PC-clock epoch nanoseconds of server-to-client TCP payload packets, excluding retransmissions and connection teardown. Keep the packet trace and selection alongside the result. Run `python acceptance/stage15/pr54_export_bench.py compare BASELINE_DIR CAPTURE_DIR FIRST_PAYLOAD_NS LAST_PAYLOAD_NS`. Two complete lap pairs must overlap on the wire, with both lanes submitted and the pair confirmed within the payload interval. Client receive pacing by itself cannot prove overlap. For a fast normal or aborted response that ends early, adjust the prepared snapshot or approved trigger alignment and rerun from the same scratch baseline. Leave the case unexercised if the trace never meets the gate.
4. Require correct per-lane order and all ten accepted laps, valid sealed results and detail rows, intact official data, responsive Browser and uninterrupted authority, no watchdog/reset and truthful full/aborted/retry streams. Report median/max authoritative lap differences from the baseline and host injection separately. Keep GO to first lap separate. Use measured baseline variation and clock resolution for disposition with Archie. There is no approved fixed 100 ms tolerance. The worker deadline is checked between sends, so measure throttled/abort cleanup from actual trace and recovery. Concurrent busy handling and long send-stall measurements are separate optional witnesses under the approved bench procedure.

To check the PC helpers without a Core, run `python acceptance/stage15/pr54_pc_acceptance_test.py -v`. These checks use synthetic files, a loopback HTTP server and replayed timestamp evidence.
