# P&P Stages 1–3 — skeleton, Input Device and Message Bus delivery

**14 December owner supersession:** the historical S5 encrypted pp_pair, HMAC provisioning, TLS and dedicated cryptographic pairing proposals/build evidence below are not current delivery or acceptance instructions. See [governing design](../docs/PP_DESIGN_SPEC.md#core-and-optional-wireless-taster). Keep global NVS encryption off, preserve existing data and partitions, retain ordinary network and signed-update protections. The next connection witness is simple automatic selection/reconnect with fresh authoritative state, bounded validation, existing authority fences and physical coexistence. No physical activation or flash is authorised here.

Stage 1 is **ACCEPTED**. It passed the frozen acceptance campaign defined by
`docs/ACCEPTANCE_TESTS_STAGE_1.md` at
`ac6c73bce1fbfad374eee7409b974663647ce65a` on 30 September 2026. The campaign
also demonstrated that its own known-wrong expectation fails before the correct
expectation is restored. Retained evidence and its repeatable harness are under
`acceptance/stage1/`; generated firmware images remain local-only.

The implementation correction made during that campaign exposed System Time as
the shared `pp::systemTime()` service. It preserves the existing ESP32 monotonic
microsecond source and does not alter Stage 1 product behaviour.

This directory is the real firmware skeleton. `experiments/wokwi-plumbing`
remains a separate disposable transport experiment. Accepted specification files
are unchanged. Stage 2 adds one simulated detector only; no race logic, session
creation, role assignment, browser interface, networking or output operation is
implemented.

Stage 3 proves delivery of the genuine Stage 2 `INPUT_EVENT` through the common
P&P Message Bus to authorised Test/Diagnostics subscribers. It adds no race,
session, browser or role-assignment behaviour.

## What exists

- Controller System Time uses `esp_timer_get_time()`: 64-bit monotonic microseconds
  within a boot. It is independent of wall-clock, serial, network and Wokwi.
- Memory owns NVS access behind a replaceable Store interface. The versioned
  Stage 1 configuration record uses explicit byte encoding, a checksum and two
  alternating generations. A failed write preserves the previous valid record.
  Missing, unusable and unavailable storage are distinguished in diagnostics;
  safe defaults are available in working RAM without inventing device assignments.
- Lifecycle requests configuration through the common Message Bus; Memory replies
  through the same bus. The resulting configuration is copied into working RAM.
  Normal idle operation does not poll persistent storage. No configuration edit
  interface exists yet, so normal boots do not rewrite defaults into flash.
- Proposed defaults: two lanes, Lap Race, ten laps, optional race features off,
  sound and power if available. No equipment is claimed available, no physical
  roles are guessed, and skeleton IDLE does not mean a race can start.
- The Input Module contains one simulated Input Device with stable identity
  `50500001:1`. It filters source state changes, recognises a clean trigger after
  its local stable interval, and re-arms only after a local stable clear. The
  module publishes `INPUT_EVENT` containing only that identity and Relevant Time.
  ACTIVE/INACTIVE and all racing roles remain internal or unimplemented.
- The Input Module is the sole publisher of `INPUT_EVENT`. The Bus stamps its
  source, fans out to permitted subscribed consumers, and rejects attempts by
  Diagnostics/Test consumers to publish that event. Consumers may unsubscribe;
  the Input Module does not address or otherwise know them.
- Race Control, Race Engine, Output and Presentation retain separate dormant
  endpoints. Registry, Session Definition and configuration are not extra modules.
- Diagnostics are bounded (64 lines, 160 bytes each), UART writes use available
  space only, and idle status is limited to once per ten seconds. Saturation drops
  diagnostic lines with an observable counter rather than waiting for serial.
  Turning diagnostics off does not disable startup or the bus self-test.

## Bus implementation decisions

The in-process bus has twelve participant slots and eight copied messages per
participant mailbox. Trusted boot composition assigns roles; publishers cannot
override Source using a message field. Publication never invokes consumer code.
Subscribers poll their own mailboxes. A full required mailbox rejects the whole
publication explicitly; there is no partial fan-out or silent loss.

Stage 1 is single-threaded/cooperative; this API is not ISR/thread safe. Future
adapters must enqueue through the appropriate synchronised boundary. No timing-
critical race delivery contract is claimed before the input/race proving stages.
Mailbox capacities and policy implementation are changeable implementation choices,
not product limits. Slow future network/storage work must remain outside critical
processing, with per-message semantics defined when those messages are introduced.

The implemented internal contracts are deliberately narrow:

| Type | Publisher | Subscribers | Meaning |
|---|---|---|---|
| LoadConfiguration | Lifecycle | Memory | Boot-time request; nonzero correlation required |
| ConfigurationLoaded | Memory | Lifecycle | Correlated configuration snapshot and load status |
| INPUT_EVENT | Input Module | Race Engine; authorised Diagnostics/Test | Clean stable input capability and Relevant Time |
| DiagnosticProbe | Diagnostics | Diagnostics | Development-only test token, time and ID; no product/race meaning |

These are in-process encodings, not new public wire protocols. Permission checks
do not decide race validity or grant external-client authority. Endpoints are
trusted internal handles, not a security boundary against hostile C++ code.
The bus self-test uses the **running common bus**, two authorised diagnostic
subscribers and an unauthorised Input endpoint; it emits no fake INPUT_EVENT,
GO or LAP_COMPLETED. The Stage 2 fixture stimulates the Input Device's source
side and never constructs an INPUT_EVENT itself.

## Build and automated Wokwi tests

From this directory in PowerShell:

```powershell
./build.ps1 -Environment esp32dev
./build.ps1 -Environment verification
./build.ps1 -Environment quiet
./test.ps1 -Environment verification
./test.ps1 -Environment esp32dev -Scenario tests/serial.yaml
./test.ps1 -Environment quiet -Scenario tests/quiet.yaml
./tests/assert-logs.ps1
```

Uses existing PlatformIO 6.1.18 / Espressif32 6.9.0 / Arduino ESP32 2.0.17 and
official Wokwi CLI 0.27.1. No additional libraries or installs are required.
The test launcher consumes an existing process token or the previously configured
user-encrypted `.wokwi/cli-token.clixml`; no credential belongs in Git. Run it as
the Windows user who encrypted that file. All generated firmware/logs are ignored
under `.pio/`. CLI/cloud simulation is sufficient for Stage 1; there is no network
product interface to exercise through the Private Gateway yet.

The verification image uses separate `pp-selftest` and `pp-test-phase` NVS
namespaces and intentionally resets once. It tests the actual Memory adapter and
codec across that reset. The normal `pp-stage1` namespace is not changed by tests.
Fake-storage failure/corruption tests supplement this: simulation cannot establish
physical flash/power-loss reliability. There is no live race to persist or resume.

## Results — 30 September 2026

All three PlatformIO builds and all three Wokwi runs passed. The user also
manually verified startup diagnostics, the Message Bus self-test, `STAGE1_PASS`
and the ten-second IDLE heartbeat in the Wokwi browser before accepting Stage 1.

- Bus: publication/subscription permission, source stamping, identical fan-out,
  64-bit relevant-time and ID preservation, FIFO delivery, no extra delivery,
  atomic queue-full rejection and recovery.
- Memory: missing/default configuration, save/restore, RAM snapshot isolation,
  failed and torn writes, last-good recovery, newest generation selection,
  corrupt-newest fallback, both-invalid defaults, invalid config rejection,
  unavailable storage, and actual NVS configuration surviving an ESP32 reset.
- Normal firmware: boot PASS; status command; repeat self-test; quiet mode;
  suppressed self-test output while quiet; resume; self-test again.
- Quiet-start firmware: reached IDLE with startup diagnostics disabled, then
  exposed status and passed the same self-test after diagnostics were enabled.
- Log assertions verify suppressed output, test counts and increasing System Time.

Evidence: `.pio/verification-serial.log`, `.pio/esp32dev-serial.log`,
`.pio/quiet-serial.log`. No unresolved Stage 1 architecture ambiguity was found.
Finish-rule selection, session/input role semantics and future feature payloads
were not guessed; they are outside this skeleton's implemented data/behaviour.

### Frozen acceptance result

Tests 1.1 through 1.13 and acceptance-harness sanity test 1.T all passed.
`acceptance/stage1/evidence/results.json` records each frozen criterion, exact
stimulus, expected result, captured actual result, pass/fail outcome, source/spec
commit and build hashes. Raw serial/CLI logs, the deliberate-failure mismatch,
structural review and hashes/source snapshots are retained alongside it.

Repeat the acceptance campaign with:

```powershell
./acceptance/stage1/run.ps1
```

It checks that the frozen acceptance specification has not changed before it
builds and runs the normal and instrumented images. The simulated test fixture
intentionally writes only Wokwi NVS; it never writes credentials or hardware.

## Stage 2 acceptance run — awaiting approval

Frozen acceptance tests 2.1–2.10 and harness sanity test 2.T passed on the
uncommitted Stage 2 implementation against
`docs/ACCEPTANCE_TESTS_STAGE_2.md` at
`bc6693061f2ed4ad99b51d7109c20f271c7aa1e0`. This is a completed test run, not
an acceptance declaration. The repeatable harness and retained evidence are in
`acceptance/stage2/`; repeat it with:

```powershell
./acceptance/stage2/run.ps1
```

The normal firmware accepts `1` and `0` on its development serial interface to
set the simulated detector source ACTIVE or INACTIVE. They are source-side
development controls only; the Input Device performs its normal conditioning
before the Input Module can publish an event. Serial diagnostics show only
`device`, `capability` and `relevant_us` for a resulting INPUT_EVENT.

## Stage 3 frozen acceptance — ACCEPTED

Stage 3 is **ACCEPTED**. Frozen acceptance tests 3.1–3.11 and harness sanity
test 3.T passed against
`docs/ACCEPTANCE_TESTS_STAGE_3.md` at
`a715c2653a08b6112565f8f1b83d1218b059827b`. The repeatable harness, raw Wokwi
output, source and build manifests, structural review, and deliberate-failure evidence are in
`acceptance/stage3/`; repeat it with:

```powershell
./acceptance/stage3/run.ps1
```

## Stage 4 frozen acceptance — ACCEPTED

Stage 4 is **ACCEPTED**. Frozen acceptance tests 4.1–4.10 and harness sanity
test 4.T passed against `docs/ACCEPTANCE_TESTS_STAGE_4.md` at
`eb6a1b8a4e7912c1d3b471ede96578c978f0a909`. The minimal fixed working-data
implementation is in `include/pp/session_definition.h`: it maps a stable input
identity to a session role and remains neither a module nor a Message Bus
participant. Test/session-preparation scaffolding is separate from future Race
Control ownership. The repeatable harness and retained evidence are in
`acceptance/stage4/`; repeat it with:

```powershell
./acceptance/stage4/run.ps1
```

## See Stages 1–2 in the Wokwi browser

In the existing ESP32 custom-firmware project, stop the old plumbing simulation.
Click the editor, press F1, choose **Upload Firmware and Start Simulation…**, and
select `.pio/build/esp32dev/firmware.merged.bin` from this directory. Use the merged
image, not the application-only binary. Automatic browser attachment is still an
unproven tooling step; the automated tests above load firmware through Wokwi CLI.

Watch the **Serial Monitor at 115200 baud** for System Time, Memory, Message Bus
and working configuration READY lines, individual `[TEST] PASS` lines,
`[BUS SELF-TEST] PASS`, `STAGE1_PASS`, and `STAGE2_PASS`. Send `1`, wait at
least 20 milliseconds, then send `0` and watch for one `[INPUT EVENT]` line.
Every ten seconds an IDLE line shows advancing `system_us` and diagnostic drops.

Send `?` for status, `t` to repeat the Message Bus self-test, `q` to silence
diagnostics, or `v` to resume them. These are development controls, not P&P product
Requests or authoritative State. No browser race screen or race behaviour is
implemented. For the restartable local development workflow, see
`../docs/WOKWI_DEVELOPMENT_WORKFLOW.md`.

## Stage 7 frozen acceptance — ACCEPTED

Stage 7 is **ACCEPTED**. Frozen acceptance tests 7.1–7.16 and deliberate
harness test 7.T passed against `docs/ACCEPTANCE_TESTS_STAGE_7.md` at
`4b6722a663bd1365c49a7dd279dcc721d3d14806`. The real Browser checkpoint also
passed: it synchronised and displayed authoritative State and LAP_COMPLETED
Facts through a complete two-lap race to FINISHED, then reconstructed current
FINISHED State after a Ctrl+F5 reload. Retained automated, human-checkpoint and
historical gateway evidence are in `acceptance/stage7/`.

### Timed Stage engineering test (V1 §5.1a)

From the repository root run
`g++ -std=c++17 -Wall -Wextra -Werror -I firmware/include acceptance/stage15/timed_stage_loop_test.cpp -o /tmp/pp-loop && /tmp/pp-loop`.
Only the host test opts into PP_TIMED_STAGE_ENGINEERING. It runs the shared controller with simulated input and an authorised Director. One MUG, one Loop attempt, one timed lap. GO arms at zero. The next two mapped triggers bound the measured interval. A premature trigger requires repositioning and a Director-confirmed RestartRace for a fresh countdown. EndRace retires the session. The in-memory attempt seals only after input settlement. It cannot create official History, PB or track records.

Outstanding V1 work includes additional geometries, splits, scoring, event management, Browser and auxiliary views, eligible storage and physical qualification. No customer mode is enabled.

#### Geometry checkpoint

The same test now covers Loop inter-crossing splits (1–16 laps in this bounded host fixture) and point-to-point with zero laps. Map the actual start identity to entry 0 and the distinct finish to stageFinish. Swap identities to reverse direction. Both must be healthy. Point-to-point emits no lap splits. No track schema changes.

#### Attempt sanctions

StageSlot freezes the stage and attempt numbers and one sanction at start. Warning is the default. A configured penalty accumulates across confirmed countdown restarts within the same attempt. A DNF stops immediately and settles without fabricating a finish crossing. The host test checks 72.34 s raw plus two 5 s penalties and a premature DNF.

#### Event scoring checkpoint

The host witness uses TimedStageEvent with a single controller across sessions. It requests the next MUG/stage/attempt, starts the engineering proposal and submits the settled engine before EndRace. A Director may replace only a DNF under a retry-enabled card. The scorer rejects duplicate sessions and requires a fallback. It compares complete tables only, uses competition ranks, and keeps excluded MUGs eligible for subsequent starts. The host bounds of four MUGs, four stages and four attempts per card are engineering limits only.

Best Run uses the slowest of the valid **selected** adjusted best runs for that stage. Discarded runs never set the DNF time. With runs of 30 and 50 seconds and a 10-second DNF penalty, an all-DNF rival scores 40 seconds. All Runs replaces each failed attempt using the slowest valid adjusted attempt plus that penalty. With no valid completion use the configured fixed fallback. A completed event has no durable storage. The host harness supplies route and sanction settings for each session. Director UI, cross-session configuration locking, full result details, independent review and physical acceptance remain open.

### Basic Drag engineering witness (V1 §5.1a)

Run from the repository root with
`g++ -std=c++17 -Wall -Wextra -Werror -I firmware/include acceptance/stage15/drag_test.cpp -o /tmp/pp-drag && /tmp/pp-drag`.
Only this single-translation-unit host witness enables PP_DRAG_ENGINEERING. The shared controller samples the simulated provider through InputModule. Sensor 1 must register a stable block and rollback to stable clear before Director START. A pending edge inhibits START. A stable reblock before the tree requires rollback again. Sensor 2 is the finish for the same MUG.

Sportsman sequences three amber indications. Pro shows them together. The test supplies a 500 ms interval for deterministic simulation only. RaceEngineModule uses recognised event times for signed reaction (start minus GO) and ET (finish minus start), including red-light finishes. Input settlement precedes sealing. EndRace retires the run and requires a fresh staging cycle. No lap result or official record is created.

This checkpoint excludes customer controls, physical sensors, configurable product intervals, speed, replay/setup UI, persistent results and auxiliary presentation.

### Combined controller checkpoint

Run `g++ -std=c++17 -Wall -Wextra -Werror -I firmware/include acceptance/stage15/combined_racing_test.cpp -o /tmp/combined && /tmp/combined` at the repository root. The test opts into both flags, runs circuit, Loop, Drag and circuit again without recreating the controller, and checks retirement, settlement, no simulated records and fresh staging. Neither flag is enabled by default. This incorporates the Drag revision e6bf21a0926949a4af5cd308d75bfbf9445d1496 on corrected Timed Stage 9ea9d9fbaff8262555e6ea6aa21a8ed86c4fd80f. Independent integration review pending.

### Browser engineering checkpoint

With both flags in an engineering simulation build, arm the fixture (Core key **a**) before choosing the mode in Race Setup. Choose Timed Stage for a 1–16 lap Loop on input 1. Start as Director, wait for GO, then use **1** to start timing and **1** for each split. For Sportsman Drag use **1** before START to stage and allow the pulse to clear, then **1** to launch and **2** to finish. Early launches retain ET. Confirm End run / New setup and arm again for another simulated race. Ordinary two-lane setup is restored on switching back. These are proposed bench steps, not physical acceptance.

Run `acceptance/stage15/engineering_browser_test.cpp` as for the combined controller test, and `node acceptance/stage15/engineering_browser_view_test.js` from the repository root. The controller test covers SetupRequest, readiness, pulse admission, elapsed time, red light and returning to circuit setup. The Node test exercises embedded view helpers without HTTP. No multi-stage editor, Pro selector, physical records or full Browser acceptance yet.

### Read-only auxiliary engineering checkpoint

The integrated WP7 renderer consumes the local Taster snapshot only. The
Sportsman tree has seven rows with PRE-STAGE dormant. STAGE reflects a
blocked beam. ET and signed reaction appear only after launch. Loop uses
Core’s split hold and lap count, shows live minutes and seconds and adds
hundredths for splits and finish. DNF, false start and faults suppress
scored time. The 800 × 480 panel has no local race controls in these modes.
The separate wireless text card and transport schema are unchanged.


The paired PP_TIMED_STAGE_ENGINEERING and PP_DRAG_ENGINEERING flags opt both peers into a 362-byte display payload. Its 40-byte extension starts with schema byte 2 followed by staging, light, run flags, split count, reaction magnitude (negative on red), last split, penalty and adjusted microseconds. Unflagged builds keep the 322-byte contract. Never mix the two profiles. No command capability is granted by either new mode. The integrated WP7 display uses the same Noticeboard facts for its read-only view. No on-device display or paired network run has been performed.

*(V21 extension note:)* The later reviewed `PPD3` direct-display extension adds 88 auxiliary-configuration/racer-name bytes (`450` bytes with both specialist flags, `410` without) with peer-version compatibility against `PPD2` (`362`/`322` bytes) on port `42754`; see [direct display checkpoint](../acceptance/stage15/direct_display.md).

Run `acceptance/stage15/engineering_aux_test.cpp` like the combined test. The host witness checks a red-light finish, a settled Loop, disabled Taster actions, schema rejection and a display payload round trip. The default `acceptance/stage14c/taster_link_display_test.cpp` also needs `-lcrypto`. Full layout, physical touch and reconnect qualification remain outstanding.

The engineering Browser refreshes controller snapshots on compact presentation events during Rally, Drag and staging. The Taster fixture and serial triggers share simulated passage admission, including Ready staging and early launch.

### Engineering History boundary

The current History codec rejects unsupported modes before writing a payload. Wire IDs 4 and 5 require dedicated scoring fields and remain outside the readable v3/v4 contract. No stored format or eligibility changes. Run acceptance/persistent_storage/foundation_test.cpp with both engineering flags and again without either. The MODE case checks that a rejected append leaves the previous Endurance result readable. The combined controller test seeds writable History and track record slots and requires zero additional writes through four simulated finishes and retirements.

### Engineering Browser journey

From the repository root run `node acceptance/stage15/engineering_browser_journey.cjs` with Playwright and Chromium. It loads the generated firmware page, intercepts HTTP and checks the Director path through Rally Loop and Sportsman Drag. It verifies the simulated result, the two-step retirement request, return to setup, disabled START after retirement and external re-arm before Drag. The fixture supplies detector readiness. Use engineering_browser_test.cpp for actual controller passage admission and combined_racing_test.cpp for writable storage isolation. Hardware, network timing and official records remain outside this Browser witness.

### Standalone Taster engineering display

With both engineering flags, the standalone role exposes `TasterRuntime::racingCard` for a read-only text display. Call it each refresh. A false return clears the card and leaves ordinary views to their existing owner. A stale link replaces timing with link status. Drag GO requires a sampled green tree and an unexpired Core presentation window. Display times use whole milliseconds with no local interpolation. No touch command, protocol change or startup path is added.

Run `g++ -std=c++17 -Wall -Wextra -Werror -I firmware/include acceptance/stage15/engineering_aux_test.cpp -o /tmp/pp-aux && /tmp/pp-aux` from the repository root. This covers controller projection, schema 2 transport encoding, client freshness and text output. The standalone entry point remains compile-only. Physical panel drawing and live wireless behaviour require separate qualification.

### Pinned Core racing demonstration

The same-repository draft from `codex/core-racing-demo` into `codex/racing-remote-view` invokes the existing pinned Core build with `racing_demo: true`. The dedicated profile requires simulation and rejects OTA. Both engineering modes are private to the Core component. Existing callers retain their three profiles. The job checks both translation units, the source revision and Browser run fields in the linked image, and both OTA slots. Inspect the exact-head run for the binary SHA-256, sections and compile commands. A successful build grants no flash or release approval. Simulation remains ineligible for official records.

### WP2 / WP8-05 — single-run History codec

Run from the repository root with `g++ -std=c++17 -Wall -Wextra -Werror -Ifirmware/include acceptance/stage15/run_history_test.cpp -o /tmp/pp-run-history && /tmp/pp-run-history`.

`pp/run_history.h` is opt-in under both engineering flags. RUN1 version 1 uses the circuit codec's little-endian primitives and integrity checksum with a distinct magic. One sealed attempt includes frozen session, entry, lane, MUG ID and name. Loop stores the stage and attempt, lap target, splits, raw, penalty and adjusted times and DNF status. A DNF carries no invented replacement score. Sportsman stores tree start, GO, launch, finish, elapsed time and signed reaction as magnitude with the red-light bit. Times are microseconds. No lap PB or track record is derived. Circuit v3/v4 bytes and readers are unchanged.

The host test constructs eligible definitions directly, appends through SlotHistoryStore in RAM, reconstructs the store and reads mixed payloads by index. This demonstrates the format only. Real START currently requires simulation for these modes and Race Control freezes official eligibility off. The engine settles StageAttempt and DragRun separately from the circuit result. DragRun has no intrinsic session ID, so future publication must bind it to the matching active definition at settlement. No runtime writer, event classification, physical storage qualification or production profile change is included.

### WP2 / WP8-05 — read-only mixed History

Run `node acceptance/stage15/mixed_history_browser.cjs` with g++, Playwright and Chromium from the repository root. The Browser V21 Chromium job runs this fixture on Ubuntu 24.04. It compiles the Browser serializers with explicit `-Wformat-security -Werror`, reconstructs RAM-backed History and serves the resulting JSON through intercepted HTTP to the embedded page. With both engineering flags on host or Core, RUN1 reads use the stable sequence from the index and a 512-byte payload bound. The circuit decoder and its linked lap details remain separate. Unsupported or corrupt rows increment unreadableEntries without hiding subsequent results.

DOC-01 filter reconciliation for this read-only checkpoint keeps All, Lap and Endurance and adds Rally · Loop and Drag · Sportsman when present. Only available categories appear. Opening a sequence shows its sealed facts, including Loop splits or signed Drag reaction and ET. A DNF has no substitute score. No synthetic lap or PB fields are added. The combined engineering ESP build includes the reader. Builds without both flags retain the circuit-only reader. The fixture does not qualify live HTTP, SD recovery or official publication.

The existing /history stream uses a single heap workspace with a 2048-byte
JSON buffer for RUN1. /results?sequence=N and /details?sequence=N use the
same decoder and release that workspace before circuit fallback. Unselected
live requests retain their existing paths. Payloads over 512 bytes skip the
RUN1 read in the slot backend. Small circuit records may require a second
read. HTTP memory margins and SD latency require separate measurement.

Loop review shows stored raw, penalty and adjusted values separately. Details
lists each split with no invented best. Sportsman shows signed reaction, ET
and red status. Unavailable speed remains blank. No device fixture or write
path is provided. An empty archive after simulation is expected.


### Browser and standalone scope, 13 December 2026

With both racing engineering flags and simulator arming, the Browser uses Gina’s
Loop and Sportsman diagrams, panels, countdown and tree from the frozen
[designs and manuals](../docs/MASTER_PROJECT_PLAN.md#51a-owner-promoted-v1-race-modes--21-november-2026).
The controller supplies a single simulated entry. Geometry and tree are fixed.
The controller supplies elapsed time, reaction, penalties and all completed
Loop splits (up to 16 microsecond values in the current snapshot). Reconnect
restores the table. The controller marks the latest intermediate split for
display for three seconds from the crossing. The Browser shows hundredths
during this interval. Timing continues and the finish takes precedence.
Reconnecting cannot restart the interval. BEST and speed stay blank until authoritative comparisons
and course data exist. Run Review shows the current attempt only. The Drag
tree follows staging before Start. Race Again ends the run with confirmation
and returns to retained setup pending external simulator ARM and staging.
The Browser cannot arm the simulator. Browser fixtures
supply no production scoring or record writes.

Standalone setup and start accept Laps and Endurance only. A Director must
return a Practice, Rally or Drag proposal to circuit racing before handing
the standalone screen back. The auxiliary screen has no new commands.

### Core diagnostic rollover investigation (#72)

Both [witness-1 watchdog reports](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7676946017)
sampled the same HTTP path on frozen #69. Xtensa addr2line with the verified
ELF from [run 49029878942](https://github.com/ConnalM/Plonk-and-Play/actions/runs/49029878942)
mapped 0x420263d3 to browserObservationRoute, 0x4201e379 to observeBrowserState,
0x4201e266 to trace append and 0x420151d6 to recorder tryAppend. The eviction
samples were 0x4202fe11 (diagnostic_sd.h line 336, available/ftell) and
0x4202fdf5 (line 338, write through FAT and SPI). The capture cannot establish
whether these were the same request. No retirement response was captured.

The candidate retains the oldest-frame check, copies the header and remaining
bytes in at most 21 writes using a transient 4096-byte heap block, then
validates both files before publication and validates the published file.
Validation uses one file length bound instead of per-frame available calls.
A failed block allocation, copy or size check leaves the primary untouched.
The observation is dropped with degraded storage status. Further full-store
attempts skip copying for 30 seconds. The 500 ms copy budget is checked between
calls. Individual driver calls, flush, validation and publication remain
synchronous and outside any hard response guarantee. No watchdog changes.

Host regression: compile acceptance/persistent_storage/diagnostic_roll_copy_test.cpp
with C++17 and -Ifirmware/include. It exercises boundaries through 255 maximum
frames, short I/O, missing buffer and expiry across clock wrap.

After owner clearance only, repeat the simulated Loop witness on isolated scratch
storage at 256 retained records with no concurrent download. Capture confirmation
and request-result timing, Browser observation responses, /state latency against
the original 3005 ms probe, epoch, READY/disarm, diagnostic loss, heap low-water
mark, HTTP stack margin and serial warnings. Stop on timeout or starvation.
Verify retained evidence remains readable. No timing or hardware pass is implied.

### Browser selection and start after the #72 witness

The normal Browser reads supportedModes from /proposal. For Loop and Sportsman,
gate identifies UNSUPPORTED, ARM_REQUIRED, RACER_REQUIRED, MAPPING_REQUIRED
or AVAILABLE. Loop needs a mapped simulator S/F input. Sportsman needs Sensor 1
then Sensor 2. Selecting Drag before staging is valid. The controller separately
checks racer identity, authority, detector health, lifecycle and staging on Start.
The Browser neither arms simulation nor enables real-hardware profiles.

### Retained diagnostic evidence and proposed next witness

The [#69 capture](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7676946017)
reported ProductionSd (4), Degraded (2), StorageFull (3), 256 retained.
The [#72 report](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7679775747)
reported LIMITED/volatile, 256 retained and 460 drops at export, increasing
to 573. No equivalent raw backend and failure tuple was supplied for #72.
In diagnostic_sd.h a full append sets Degraded before eviction. A successful
retry does not itself clear degradation. LegacyMigration (13) also retains
degraded health. The recorder can mark evidence volatile on a degraded SD
backend. A readable cache and these flags cannot prove durable writes or
identify which failure occurred on #72.

First compare the existing #72 status and export headers for backend, failure,
epoch, retained sequences and drop counts. Preserve the original evidence.
If an isolated fresh baseline is needed, propose an owner-approved clean
expendable scratch card with normal controller initialization. Avoid clearing
metadata, resetting reservations or forcing healthy status. Require DurableSd
and a successful append before testing rollover.

For a separately authorised witness, capture one transition from 255 through
256 to the next accepted observation at rest. Verify the oldest sequence leaves,
the newest survives durable readback and the reservation advances monotonically.
Record failure/drop changes, HTTP latency and watchdog log alongside minimum
free heap and HTTP task stack high-water mark before and after. If unavailable,
leave margins unproved pending narrowly scoped engineering instrumentation.
Stop on timeout, degradation or unexpected loss. A cached export alone cannot
establish persistence. This plan does not authorise card or controller actions.

### Paired demonstration preflight (14 December 2026, blocked)

At #75 source `6b75e5ccc2ccbc8d0335b33963e87101edc5b76f`, the separate
Core racing demo builds the Browser and simulated input with both
PP_TIMED_STAGE_ENGINEERING and PP_DRAG_ENGINEERING. Its runtime does
not start the Core display link. The WP7 physical build in src/main.cpp
constructs LocalTasterAuthority against its own race control. Loading it
on a second board would create a second controller. Schema 2 round trips
alone cannot connect the two.

The TASTER profile in wp7_idf_arduino_dbuf/cmake/pp_s4_role_profiles.cmake
sets linkable FALSE. The top-level CMakeLists.txt rejects it before SDK
configuration. role_boundaries/s4_taster_entrypoint_boundary.cpp has no
application entry point. The role manifest and composition source host
tests pass with this boundary intact. No paired binaries, digests, verified
partition fit or static memory figures are available for this revision.
An approved standalone display target and active Core/Taster link are required.

Recovery evidence (SHA-256)

- Dal retained the Core app0 rollback at offset 0x10000, image
  `72fe62a8a5528148e561f8757c8a41a31faa0b010fbafec9828b0ac88a9103c7`.
  Keep frozen #72 in place.
- WP8-02 accepted integrated application
  `F6A415CF20AE943095491D8AD7DDCB460E228B05CD74B52505C1744F35C1040A`
  covers local operation only. No verified recovery binary for the separate
  auxiliary device has been established. Stop before installation.

Future witness only after separate authorisation and verification of both
boards, partition maps, active slots and retained recovery images. Isolate
owner media and use expendable scratch SD. Compare Core Browser and panel
through simulated Circuit, Loop split/finish and Sportsman staging/launch.
Check loss clears stale timing, reconnect follows Core, no auxiliary control
or official simulated results, and standalone remains Laps/Endurance only.
On mismatch stop, preserve logs and isolate scratch media. Under recovery
approval restore each board's verified prior application to its recorded
slot, check full readback digest and confirm its previous boot behaviour.

### S5 activation boundary (14 December 2026)

*(Historical — protected-store `pp_pair` / `nvs_flash_secure_init_partition` / `keyProtectionApproved` prerequisites below are superseded by [owner decision 7696173209](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7696173209); retain S4 role separation, Browser/SSE capacity, signed updates, and ordinary NVS preservation.)*

Source `0deb9f40011c207e70c56ba8fc75ff4989260c7c`. The [design](../docs/PP_DESIGN_SPEC.md#core-and-optional-wireless-taster)
specifies one wireless ESP32-8048S070 (800 × 480). No supported linkable
TASTER application exists yet. The minimum separate target needs its own
boot and poll loop, board display driver, S3 startup and protected store,
with both racing engineering flags for schema 2. Keep the S4 forced guard.
Exclude the integrated main, local race authority, Browser and detector
drivers. Input Module and timing remain on Core.

- Core in core/core_runtime_esp32.cpp would construct
  `startup::CoreRuntime::bootInstance(raceControl_, noticeboard_, presentationPreferences_, entropy, port, budget)`
  before browser_.begin starts Wi-Fi. Service poll(approval) from tick
  outside HTTP callbacks. Keep the existing Browser and SSE capacity.
- Taster would construct `startup::TasterRuntime::bootInstance(entropy, port)`
  with radio off. Poll before drawing. Use gated view() and racingCard()
  for remote presentation, clearing stale data on loss. Bridge the remote
  view to the display without LocalTasterAuthority or racing command calls.
  The existing role probes exercise signatures only.
- Both roles require begin(cfg, keyProtectionApproved) before networking,
  trusted live entropy, matching port, local commissioning, qualification
  and exclusive ownership. Bootstrap additionally requires idle approval.
  Neither a simulated race profile nor a successful build grants approval.

**Decision required before wiring (historical — superseded 14 December 2026).** pairing::EspStore::begin calls
nvs_flash_secure_init_partition for pp_pair. The pinned partitions_16mb.csv
(SHA-256 `8675080f7869cd8c3555a7ee77b3911d422a12e341e74a7a065c813275acbf7e`
with workflow line endings) has no such partition. Establish approved
per-board protected storage, provisioning and recovery arrangements before
activation. Do not substitute default NVS or infer protection from a flag.

**Socket evidence.** pp-core-shared-build.yml pins core-cloud-sdkconfig
at 5cb66bbf9c4078c75bab742ebb29618c9bf97c5e (LF SHA-256
`91025e5ec4f6b0f036dd893f2a67ddc1077bd93f8b10649bf0bdb4d6333a0d06`).
It allows 13 sockets. The integrated sdkconfig allows 10. S3g2a host
tests reject 10 and 12 with 10 reserved and accept 13 for that reservation.
Listener, peer and transient rejection consume the remaining three. Other
services, live HTTP coexistence, PCB and heap margins remain unqualified.
No socket, security, protocol or partition change and no linked pair.

### S5 isolated link evidence and provisioning proposal

[14 December assignment](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7685422870).
This supersedes the earlier preflight for software linking and rollback identity.
Both apps linked at source `2d10be84da9f17f8186f1928a4db55f3abb09f23`.
From firmware run `pio run -c s5.ini -e s5-core -e s5-taster`.
ESP32-8048S070, espressif32 8.0.0, Arduino 3.3.12, GFX 1.6.5 on Taster.
Both use schema 2 with Timed Stage and Drag. This PlatformIO comparison
uses the Arduino SDK's 16 socket limit. Separate pinned IDF Core CI has 13.
No change to existing profiles or HTTP capacity. No Wi-Fi coexistence claim.

| Role | App bytes / 6,553,600 | Static RAM / 327,680 | App SHA-256 |
|---|---:|---:|---|
| Core | 1,412,016 | 116,132 | ea3fced986e131fe5f31a8739047bd02384f6234981cb8a75916189c5317bbc9 |
| Taster | 983,584 | 50,436 | 3ce49a8c3715880e45e7f7d3b583cae4f27b02cb0474da997a5857a38a396aa2 |

ELF SHA-256 for Core `5f6b640e19b11ac47d1c24e9cf9ff6718471147039710af03e6b1a2a4aa993b5`
and Taster `ac430d9a4de396afa53a8d4d0493782ad2d16cbb942e1450cd7bc23b64681677`.
Hashes identify these Cloud outputs. Builds can include timestamps.
Both binaries use the same build-time table digest
`bd0f7954aca2ef7d925ee21aaa1f3dc8822d1d6ce5cbbd26a135e5886bfff6ce`.
Do not install this table. The auxiliary readback differs.

Both roles construct the existing startup owner and poll with no approval.
Port zero rejects startup before event registration or storage access.
Entropy and key approval are also denied. The Core retains its normal
engineering Browser and Input Module. The Taster displays Pairing unavailable.
It consumes gated snapshots only, clears stale timing and issues no commands.
The S4 production CMake scaffold remains closed. The isolated Taster uses
its compile guard without production activation. No local controller, Browser,
Input Module or Core startup symbols appeared in the Taster ELF (Xtensa nm).
Host s5_remote_test.cpp, S4 manifest and composition tests passed under
C++17 with -Wall -Wextra -Werror. Target builds have warnings including
existing indentation and unused variables. Radio, actual secure-store errors,
display, memory margins under load and customer commissioning remain untested.

#### Proposal only, no device changes authorised

1. Both recorded 16 MiB maps have no spare gap. Preserve NVS, OTA data,
   both app slots and coredump. Subject to separate approval, reserve the
   last 24 KiB of SPIFFS as data/nvs pp_pair at 0xFEA000, size 0x6000,
   ending before 0xFF0000. SPIFFS would start at 0xC90000 with size
   0x35A000. A filesystem cannot safely be shortened in place. Require
   verified per-device backups, a tested smaller-volume migration and
   content verification, or stop. Preserve owner media in isolation.
2. Prefer ESP-IDF's S3 HMAC NVS scheme with a distinct protected hardware
   root per device and derived XTS keys. This avoids a second flash key
   partition. Qualify SDK support and device eligibility first. New eFuse
   programming, purpose assignment and protections are irreversible owner
   decisions. No implicit generation, plaintext fallback or global NVS
   conversion. Feed only an approved transient config to S3g2b, wipe it
   immediately, and require verified protected storage before commissioning.
3. Engineering commissioning requires exclusive idle local approval,
   verified device identity, live entropy and measured transport capacity.
   Test interrupted writes, reboot, revocation and recovery before enabling
   service. Keep existing S3 first-use and authentication. Customer discovery
   connects automatically to one eligible Core, offers a choice for several
   and remembers selection. No customer code or factory-shared credential.
4. [Rollback records](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7685192095)
   confirm the full Core 72fe62a8 and auxiliary F6A415CF app hashes above.
   Before any separately approved installation verify local binaries, live
   board identity, table, active app0 at 0x10000 and full readback. Auxiliary
   table SHA-256 is 9AF3AF2B74E944337BA85F2B0027EE80DF160579A1AB746BA0F95853F618CD60.
   App-only recovery covers unchanged layouts. After migration it cannot
   undo table or filesystem changes. Require a separately tested restoration
   of each original map and data, plus credential revocation to prevent
   stale pairing restoration. Hardware key commitments cannot be undone.

### S5 DIO and default NVS compatibility review

[14 December follow-up](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7688567274).
Both isolated roles linked at `4339ff1dd8f0e9acbe8c12ad05f2b23f7e2f1bb4`
with the preceding PlatformIO commands. Core now polls the disabled owner
only after initialization, Browser work, diagnostics and snapshot servicing.
The Taster explicitly selects DIO. Both generated Taster bootloader and app
headers contain mode byte 0x02. PlatformIO 8.0.0 already normalizes QIO to
DIO for this image header, so the Taster hashes remained identical after
recompilation and relinking. The board memory setting remains qio_opi.
This does not establish physical boot behaviour.

| Role | App bytes | Static RAM | SHA-256 of app and ELF respectively |
|---|---:|---:|---|
| Core | 1,412,016 | 116,132 | `e8e24e3a60cd31c983124f7017b174dc9380de1cd47b83487e4327db5cd9217b` / `2c16b4f4c7f4d0aa24c5e0844497484e37632f6a7bb97c518575c439f4b14699` |
| Taster | 983,584 | 50,436 | `3ce49a8c3715880e45e7f7d3b583cae4f27b02cb0474da997a5857a38a396aa2` / `ac430d9a4de396afa53a8d4d0493782ad2d16cbb942e1450cd7bc23b64681677` |

Both generated tables retain the preceding bd0f7954 digest and both
0x640000 slots. Host S5 remote, S4 Core runtime, S3g2a socket and source
poll-order checks passed. The same role symbol exclusions hold.

**Keep global NVS encryption off.** Arduino-ESP32 3.3.12
[initArduino](https://github.com/espressif/arduino-esp32/blob/3.3.12/cores/esp32/esp32-hal-misc.c#L336-L349)
calls nvs_flash_init before setup. On no free pages or new-version errors
it can erase the first data/NVS partition and retry. The bundled IDF 5.5.5
[nvs_flash_init](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/nvs_flash/src/nvs_api.cpp#L136-L180)
with CONFIG_NVS_ENCRYPTION selects secure initialization for default nvs
and attempts key generation after a failed configuration read. The
[HMAC provider](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/nvs_sec_provider/nvs_sec_provider.c#L164-L277)
generation path can program eFuse. Global enablement is incompatible with
preserving the existing plaintext default at 0x9000. Application guards in
setup would be too late. Even with encryption off, Arduino's existing
recovery erase path requires resolution before a preservation guarantee.

**Software feasibility only.** Both linked ELFs call nvs_flash_init_partition
from nvs_flash_init (Xtensa objdump), matching the SDK's disabled global
setting. Xtensa nm on the bundled SDK archives confirms the HMAC provider,
nvs_flash_read_security_cfg_v2 and nvs_flash_secure_init_partition symbols.
For a future qualified build keep default initialization unchanged. Register
the IDF HMAC provider once under exclusive local ownership, using only an
independently approved existing protected root. Registration also updates
the default scheme descriptor, so exclude competing registrants. Use only
the returned handle's read path. Deny missing roots or errors without
generation. Pass non-null approved config to the existing exclusive pp_pair
adapter and wipe it immediately. The [partition manager](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/nvs_flash/src/nvs_partition_manager.cpp)
returns success for an already open partition, so prevent any prior mount.
No protected partition exists on either recorded layout. The preceding
migration proposal, physical eligibility and rollback checks remain open.
No HMAC provisioning, storage migration, authentication or radio trial
was performed. Keep pairing disabled and retain multi-Core choice for release.

### S5 dedicated storage integration

[14 December assignment](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7695312543).
Source `ec360861316a7c230b4036e9afabbdf71f84d32b` supersedes the earlier
port-only startup check. Both roles link the existing S3g2i owner and S3g2b
store. The local boot source supplies no approval, root or port. The gate
returns before SDK access and the owner stays cold. Live entropy and poll
approval remain denied. Core continues independently. These are link-only
images and cannot establish a customer connection.

For an approved boot the gate requires trusted commissioning, exclusive
ownership, qualification, idle state, dedicated port and a verified device
root. It checks default NVS readiness, a separate pp_pair NVS partition
and absence of a prior mount or registered scheme. One boot-lifetime
provider registers the SDK HMAC scheme and calls only its configuration
reader. A missing root or read error stops startup. Temporary configuration
is wiped even on failure. The store rechecks for a prior mount immediately
before secure initialization. This requires exclusive ownership throughout,
since checking mount state cannot prevent a concurrent opener. No retry,
generation, erase or default-store fallback is provided by this adapter.
SDK registration retains a generation callback in the binary. The S5 path
never invokes it. Never enable global NVS encryption.

| Role | App bytes | Static RAM | App SHA-256 / ELF SHA-256 |
|---|---:|---:|---|
| Core | 1,422,368 | 116,756 | `e8a7650b2fcbdd4d1eca063a5c4216fa67bc1b57f34ae98a5309a3cd6986afbc` / `76511fcfb490c1b5d5fe4078c0df2cd40ba0f72811829646b23d123bebc1b128` |
| Taster | 993,936 | 51,068 | `e40b960052ce165999a6458c78f725b5614de950cda98c949179371baafbf67f` / `aa1d22313f1af149f7bf9d0e4dafa01a998174179085e8f8f3287e2c2acbeb23` |

Rebuild from firmware with `pio run -c s5.ini -e s5-core -e s5-taster`.
Both ELFs contain the HMAC registration, read and secure mount functions.
Disassembly shows ordinary nvs_flash_init_partition on default startup.
The generated table remains `bd0f7954aca2ef7d925ee21aaa1f3dc8822d1d6ce5cbbd26a135e5886bfff6ce`,
default nvs first at 0x9000, both 0x640000 app slots unchanged, no pp_pair.
S5 remote gate, S3g2b pairing, S3g2i preference and S4 composition tests
passed. Cloud SDK doubles exercised successful dedicated mount, missing
default/partition/root, existing provider, prior and late mounts, failed
secure initialization and denied retries. They establish call behaviour only.

Before activation address Arduino's pre-setup recovery erase risk described
above, verify existing settings and per-board backups, qualify migration
and rollback, hardware root protection, resource margins, entropy and
exclusive ownership. Retain the previous Core 72fe62a8 and auxiliary
F6A415CF recovery identities pending local file and live checks. App-only
rollback cannot restore a changed layout. No physical preservation, root
provisioning, authenticated pairing, automatic discovery or radio acceptance
is claimed. Multi-Core choice remains required for release.
