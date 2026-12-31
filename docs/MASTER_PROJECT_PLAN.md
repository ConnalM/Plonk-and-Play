# P&P Consolidated Completion Plan

**Status:** Authoritative project-control plan — documentation and V1 scope reconciled 21 November 2026
**Purpose:** One roadmap and backlog for P&P: current v1 work, later v1 work and post-v1/v2 candidates. Current release delivery remains the priority.

This file supersedes the old Stage plan, the earlier WP0–WP12 execution plan and ad-hoc gap lists **as project roadmaps**. Their requirements are now governed by the [single P&P Design Specification](PP_DESIGN_SPEC.md); earlier revisions and dated evidence remain historical references. Nothing already proved is to be rerun merely because this plan is newer.

The detailed reconciliation that feeds this plan is `docs/P_AND_P_COMPLETION_RECONCILIATION_2026-10-23.md`.

## 1. Project-control rules

### One-plan rule
Every known requirement or unresolved obligation must have exactly one disposition:

- **DONE** — sufficient evidence exists;
- **CURRENT/LATER WP** — required for v1 and assigned here;
- **DEFERRED POST-v1** — deliberately outside v1;
- **SUPERSEDED** — historical path/wording no longer applicable.

No separate Stage/WP/gap list may become a competing execution plan. The owner-approved documentation structure (19 November 2026) requires all outstanding work, including later-v1 obligations and v2 candidates, to have a single home in this plan. Record release disposition, WP/dependency, priority, owner and status for each item as applicable; reference the governing design and acceptance criteria rather than restating them. The deferred post-v1 register below is not a commitment to ship any particular v2 feature.

### Mandatory Definition of Done — documentation and design gate

Applies to every PR, including fixes, documentation-only work and intermediate increments. Before closure, Al records and Archie independently checks:

1. Governing Constitution, System Requirements and Design Specification clauses affected; no silent design change. Owner approval and canonical design amendment are required for changed product behaviour or architecture.
2. Master Project Plan disposition and evidence links updated in the same increment, or an explicit reviewed explanation why no delivery status changed. Distinguish source/host/build evidence from physical acceptance; do not close a wider gate on narrow evidence.
3. Check existing documents before adding one. Classify each added or changed document as governing, supporting, evidence or superseded. Supporting documents reference canonical requirements and the sole backlog; they must not create competing requirements or roadmaps.
4. Reconcile affected contradictory/stale statements, retire superseded material with canonical links, and preserve historical evidence. Record unresolved conflicts under DOC-01, with owner, scope and next action.
5. Record exact candidate, test results, outstanding obligations and relevant rollback evidence. Archie verifies documentation and software before approving closure. A CI pass is necessary where applicable, not proof of semantic compliance.

Use the repository PR template and documentation gate. A missing declaration or failed check blocks closure; an honest N/A with rationale is allowed when genuinely inapplicable. Do not ask Connal to perform routine documentation reconciliation. Archie owns continuing enforcement; the residual repository-wide audit remains DOC-01, not a separate backlog. Apply this rule to the active Core development branch and carry it into the final integration baseline.

### Development rhythm

**Frozen behaviour/product decision → implementation + automated tests → PC/Wokwi integration → semantic review → software gate → one hardware candidate → concentrated hardware validation.**

Connal is not routine firmware test labour. Hardware testing is grouped at deliberate gates.

### Evidence rule
Existing valid host, Wokwi and physical evidence is credited. Physical requirements still require physical evidence, but an already passed physical test is not repeated merely for paperwork.

### Project-owner information rule
Connal is Project Owner, not the technical message bus. He is involved when a product/scope/cost decision, physical action or acceptance observation is required.

Archie and Al resolve routine technical detail between themselves through the repository wherever possible. Al records concise reconciliation/implementation outcomes in GitHub; Archie reads them directly. Connal is not expected to interpret source code, logs or detailed acceptance reports.

## 2. Roles

- **Connal — Project Owner:** scope, priorities, customer behaviour, cost decisions, deliberate physical acceptance and final approval.
- **Archie — Project Manager / Senior Architect:** roadmap, dependencies, scope control, architecture, gates, reconciliation and readiness decisions.
- **Al — Chief Programmer / Troubleshooter:** repository reality, implementation, builds, automated tests, Wokwi, diagnostics and technical investigation.
- **Gina — UX/UI Lead:** Browser/local-display interaction, wording and presentation once underlying behaviour is settled.
- **Bob — Independent Test & Verification:** later release-candidate evidence review; not another designer/coder.

## 3. v1 boundary

P&P v1 includes:

- Lap Race with all three finish policies;
- Open Practice;
- Endurance: Stop at Zero and Finish Current Lap;
- 1–8 lane software/product architecture, initially provable with two physical lanes;
- Normal Browser, one Race Director/controller lease and spectator Browsers;
- local 7-inch standalone Taster operation and one configurable SMUG-controlled auxiliary display, including named configurations, adaptive layouts and optional cycling;
- complete Race Entry reassignment and manual/automatic lane rotation, including optional Car identity;
- real optical lap detection and Track Setup;
- Results, Finish Display, History/Details, PB, Track Record and Record Era where applicable;
- SD persistence, transactional behaviour and recovery;
- always-available factory AP plus optional AP+STA external networking;
- `plonk-and-play.local` on LAN with IP fallback;
- diagnostics, support download, health/status/version;
- restart/reset/factory recovery and customer firmware update;
- WP8 race audio with an internal speaker, firmware tones and P&P-supplied SD
  speech and effects, as specified in the [shared audio design](PP_DESIGN_SPEC.md#product-facilities-spec--3-audio-and-removable-storage);
- production PSU, connectors/cabling, enclosure, instructions, production test and support process.

Product promise:

> Take P&P out of the box, connect the sensors, switch it on and race — without a PC, router, account or technical setup.

Post-v1 candidates are recorded in the single backlog under §7; none enter v1 unless explicitly promoted by the Project Owner through scope control.

## 4. Work packages and closure gates

### WP0 — Baseline, reconciliation and scope
**Status: CLOSED.**

The repository, Stage/WP documents, implementation, tests, evidence, hardware inventory and known gaps have been reconciled. The v1 boundary above is frozen. Historical overlaps/superseded paths are recorded in the reconciliation report.

**Closure gate G0 — PASSED:** every known item is classified DONE, assigned below, deferred or superseded. No new implementation is required merely to close WP0.

---

### WP1 — Racing core
**Status: CLOSED / PASS (G1 accepted).**

**Scope:** Lap, Open Practice, Endurance, lifecycle, start/pause/resume/restart/abandon, all three Lap finish policies, authoritative race state and sporting semantics.

**Already credited:** core architecture/timing/input abstraction; Stage 14A variable entries; Open Practice real-ESP32 acceptance; extensive Lap/Endurance automated coverage.

**Historical closure notes (credited or transferred; not an open WP1 register):**
- reconcile/fix only genuine software defects found by review;
- close production-path semantics for P16/P17/P18: All Stop, Finish Current Lap, Complete Full Race Distance;
- ensure Endurance software acceptance is complete; the related physical
  Browser/Taster proof is credited or deferred to WP5/WP8 as recorded.

**G1 closure:** all racing-core automated/Wokwi/spec acceptance passes; no known racing-core software defect remains. Physical proof is explicitly deferred to WP5 rather than blocking software closure.

### WP2 — Results, records and persistence
**Status: CLOSED / PASS (G2 accepted).**

**Scope:** Results/Details/History, PB, Track Record, Record Era, rolling retention, reconstruction, transactional/failure semantics and authoritative SD ownership.

**Already credited:** WP2A–F software acceptance, versioning, reconstruction, rolling retention, active-detail streaming and failure-injection work.

**Historical closure notes (credited or transferred; not an open WP2 register):**
- classify the historical Lane 2 `1 lap`/missing-time anomaly as legacy or reproduce/fix it;
- verify no unresolved software-only persistence/records obligation remains.

Real-card removal/remount, reboot reconstruction, interruption, coexistence and recovery belong to WP5.

**G2 closure:** software records/persistence matrix is clean; anomaly resolved/classified; no known software-only WP2 defect remains.

### WP3 — Browser, authority and networking
**Status: CLOSED / PASS (G3 accepted).**

**Scope:** normal Browser lifecycle/reconstruction, Race Director lease, spectators, multi-client SSE, KEEP/ALLOW, reconnect/reacquisition, AP+STA and LAN access.

**Already credited:** Scan/CONNECT/AP+STA/LAN/DISCONNECT/reboot reconnect/FORGET/Forget+reboot hardware passes; `plonk-and-play.local` was physically resolved successfully on 23 October and is accepted evidence; no repeat mDNS test is required merely to create an artifact.

**Historical closure notes (credited or transferred; not an open WP3 register):**
- software/automated closure for live multi-client authority semantics;
- retained Race Director identity/restoration path after controller/P&P restart must be software-correct before hardware proof.

**G3 closure:** Browser/authority/network software suite and semantic review pass; networking behaviour remains frozen; no known software defect remains. Live multi-client/reboot authority proof belongs to WP5.

### WP4 — Diagnostics and support
**Status: CLOSED / PASS (G4 accepted).**

**Scope:** production recorder, privacy/redaction boundary, health/status/version, bounded/degraded storage behaviour and P&P → SD artifact → Browser DOWNLOAD support path.

**Already credited:** recorder/export implementation and tests, successful real export, diagnostics Browser route and NDJSON support artifact.

**Historical closure notes (credited or transferred; not an open WP4 register):** software-only privacy/redaction/capacity/recovery/storage-health obligations and support-artifact semantics were covered by the accepted G4 evidence; later physical/qualification obligations remain assigned below.

**G4 closure:** end-to-end simulated/automated support path passes and diagnostic failure cannot affect racing or product authority. Physical SD/degraded-storage proof belongs to WP5.

### GATE A — BASE SOFTWARE FREEZE
WP1–WP4 must all be closed. Archie performs a cross-WP semantic review. Al produces one identified firmware candidate. No known base-software defect may be carried silently into hardware acceptance.

---

### WP5 — Base-system hardware acceptance
**Status: CLOSED / PASS (30 October 2026).** The applicable WP5 base-system
hardware campaign, including the final PSF.28 power-interruption obligation,
has been accepted against the recorded candidate evidence. The display/Taster
items explicitly deferred by dependency remain assigned to WP8 and do not
reopen this WP5 closure. The bounded Diagnostics-backend rollover observation
is a separate follow-up, not a WP5 storage-acceptance blocker.

**Closure disposition:** The applicable base-system campaign is closed against the
recorded accepted evidence. The former checklist is retained by the underlying
acceptance documents, but is not an outstanding WP5 register. The only related
work still visible in the roadmap is explicitly transferred: the deferred
Browser/Taster and Endurance checkpoint belongs to WP8, and recurring resource
and long-run qualification belongs to WP10. The bounded Diagnostics-backend
rollover observation remains a separate follow-up.

**GATE B — BASE PROVEN:** all applicable base hardware acceptance passes on a controlled candidate; failures are fixed and only affected tests plus necessary cumulative checks are rerun; evidence is recorded. The base is then frozen against casual redesign.

---

### WP6 — Recovery, Reset and customer firmware update
**Status: OPEN.** The approved contract, state machine, platform/API slices and
Browser UX correction (`ca70b1232a11476b509ba751e534d09e6c459795`) were accepted
offline. The physical signed firmware validation rejection test is **PARKED**.
Automatic rollback acceptance is **PARKED / NOT PASSED**. These items do not
reopen WP5 and remain the reason G6 is not closed.

Define and implement restart/reset/factory-reset/recovery semantics; customer firmware upload, validation, SD staging, installation, versioning, interrupted/bad-update recovery and customer-data retention.

**G6 closure:** the accepted software slices are ready for integrated hardware
proof, but overall G6 remains OPEN until the parked physical validation and
rollback obligations are resolved.

### WP7 — Track hardware system
**Status: OPEN.** WP7.1 — the detector-provider boundary and deterministic
two-lane health seam — is implemented as a software-only slice in
`fce2b8a`/`7affe55` (including mandatory explicit provider injection and the
Stage 2/3 boundary-oracle updates; no physical detector driver or physical
acceptance claimed).

The slice adds an injectable `DetectorProvider` boundary behind `InputModule`,
retains the deterministic simulated provider, publishes stable role-neutral
timestamped events for two independent sources, and exposes authoritative
missing/fault/replacement status without silently changing detector identity.
Focused evidence is `acceptance/stage7/detector_provider_test.cpp` and its
structural review; the existing Stage 2–9/14A structural/regression guards
remain passing.

WP7.2 — detector readiness integration — is now implemented as a bounded
software-only slice. Race Control readiness is refreshed from the current
normalized Session Definition assignments and the injected provider's
authoritative status: missing, faulted or unreconciled replacement required
detectors block START with the existing `CapabilityUnavailable` reason;
unassigned/optional provider entries do not. Detector identities remain fixed
and no lane is silently reassigned. Focused evidence is
`acceptance/stage7/detector_readiness_test.cpp` and
`acceptance/stage7/run_detector_readiness_test.ps1`. No physical detector
driver or physical acceptance is claimed.

WP7.3 — two-lane Track Setup — is implemented as a bounded software-only
slice. The normal Browser reads `/track/setup` from the injected detector
provider, presents identities and health, and lets the controlling Race
Director request two-lane assignments through the existing `/request/setup`
and Message Bus boundary. Race Control validates duplicate, missing, faulted
and unreconciled assignments before publishing the authoritative proposal;
accepted installation assignments are synchronously written and read-verified
through the existing Store boundary in an A/B Track Configuration record
before the proposal is published; persistence failure returns the existing
`StorageUnavailable` rejection and leaves the prior proposal unchanged.
Focused evidence is
`acceptance/stage7/track_setup_test.cpp`,
`acceptance/stage7/run_track_setup_test.ps1`, and
`acceptance/stage7/track_setup_structural.py`. This remains software-only:
simulated detectors and keyboard-triggered racing are covered, while physical
detector discovery/drivers and physical acceptance remain open.

WP7.3 racer/MUG selection is now implemented as a bounded software-only
extension (4 November 2026). The normal Browser exposes two lane selectors
through the authoritative `/racers` and existing `/request/setup` boundaries;
Race Control rejects duplicate/invalid identities, persists accepted lane
selection through the existing `Memory`/`Store` configuration record, and
reconstructs the latest accepted identities on restart. START freezes those
identities into the existing Session Definition. Focused evidence is
`acceptance/stage7/racer_selection_test.cpp`,
`acceptance/stage7/run_racer_selection_test.ps1`,
`acceptance/stage7/racer_browser_contract.py`, and
`acceptance/stage7/run_racer_browser_contract.ps1`.

The racer-selection persistence boundary was tightened on 4 November 2026.
Race Control now rejects a request that combines detector and racer assignment
masks before either namespace is written. `Memory` stages racer configuration
outside its remembered A/B slots, verifies it, publishes through the existing
metadata boundary, and treats cleanup as non-authoritative housekeeping. A
failed racer change therefore preserves the prior proposal and reconstruction
state even when staging cleanup fails. Focused evidence now also covers staging
write/read-back, publication and cleanup failures, restart after each rejected
change, successful recovery, ordinary settings preservation and explicit
reconstruction of a valid old-format record with MUG 1/MUG 2 defaults.
Evidence remains in `acceptance/stage7/racer_selection_test.cpp` and
`acceptance/stage7/run_racer_selection_test.ps1`; this does not implement the
deferred saved-MUG catalog or profile management.

The first saved-MUG catalog foundation is now implemented as a bounded,
software-only storage slice (4 November 2026). `pp::MugCatalog` is a
controller-owned SD/Store consumer with a dedicated slot namespace (210/211
plus staging 212), versioned/checksummed A/B records, staged read-back
verification, monotonic saved IDs beginning at 3, a 100-entry limit, strict
1–40-character UTF-8 names, rename-without-ID-change and archive-without-ID-
reuse. MUG 1 and MUG 2 remain built-in defaults. Failed staging, publication or
cleanup paths preserve the prior authoritative catalog, and restart
reconstructs the newest committed copy. A failure reading either authoritative
slot now fails closed rather than commissioning the other snapshot; an
explicit recovery reload reconstructs the committed catalog once both reads
recover.

Saved-MUG catalog integration is now implemented as a bounded software-only
Browser/controller slice (4 November 2026). The controlling Race Director can
create a named MUG from Race Setup through the controller-authoritative
`/request/mug/create` boundary; `/racers` lists built-in and active saved
profiles with their actual names and permanent IDs; remembered unknown or
archived identities remain visible only as an explicit reconciliation state,
never as ordinary selectable choices. Lane selection continues through
`/request/setup`, with Race Control validating catalog membership,
archived/unknown IDs and duplicate assignments before persistence and proposal
publication. At START the current permanent ID and display name are copied into
the authoritative Session Definition, then into the sealed result. Versioned
History records persist that frozen identity; the new wire version remains
backward-readable for older ID-only records without consulting the current
catalog. Results, Details and History therefore retain the name that was
actually raced even after a later rename or archive. The catalog is reloaded
after an authorised storage recovery, and restart continues to use the existing
proposal, Memory, Session Definition and History boundaries. Evidence is
`acceptance/stage7/mug_catalog_integration_test.cpp`,
`acceptance/stage7/frozen_mug_history_test.cpp`,
`acceptance/stage7/racer_browser_contract.py`, and the catalog/selection tests.
Rename/archive Browser controls, Guest handling and historical name freezing
outside this transaction remain deferred; no Race Engine or Message Bus
architecture was changed.

The complete keyboard/simulated two-lane racing journey is now implemented as
a bounded development-only software slice (4 November 2026). A controller-owned
simulated-session arm flag is frozen into the Session Definition; Race Engine
continues to run the normal countdown, timing, live-gap, sealed-result and
Race Again paths, while the authoritative eligibility boundary suppresses
History, Personal Best and Track Record writes for the simulated session. The
dedicated `stage8bp1s3sd-simulated-racing` environment exposes clearly labelled
TEST ONLY keyboard/Lane 1/Lane 2 controls; the normal `stage8bp1s3sd` Browser
payload contains none of those controls. Focused evidence is
`acceptance/stage8/simulated_racing_journey_test.cpp`,
`acceptance/stage8/run_simulated_racing_journey.ps1`, and
`acceptance/stage8/simulated_racing_browser_contract.py`. This is software
evidence only: it is not physical detector acceptance, Demo, Taster or WP8
work.

Productise real detection: sensor addressing, lane assignment, health, Track Setup, minimum-lap/detection behaviour, connections/cabling, gantry and 4/8-lane expansion architecture. Final MCP23017/alternative choice is made here, not assumed by WP0.

**G7 closure:** two-lane product-intent detection works reliably; setup/fault/replacement behaviour is defined and tested; expansion architecture is sufficiently proven for the v1 promise.

### WP8 — Local appliance: display, Taster and audio
**Status: IN PROGRESS.**  WP8 physical Taster work is active; it is not a
project-wide closure claim.  WP7 real detector hardware/system acceptance also
remains OPEN.

Complete local 7-inch presentation, Taster/local controls, start lights, pause/resume/recovery/AP information, authoritative audio, volume/mute and coexistence with Browser authority.

#### Approved Core / optional wireless Taster delivery sequence (24 November 2026; revised 14 December)

**Controlling owner decision — 14 December:** [proportionate connection](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7696173209). NOW: simple automatic direct TCP connection, remembered identity in ordinary NVS (`pp-display/core` temporary engineering locator), selection if multiple, reconnect, fresh snapshots, bounded message validation, freshness/deadline stale clearing, command authority and lifecycle fences, and physical coexistence. STOP: bespoke cryptographic handshake (`PPTH`/`PPBS`/TLS), encrypted `pp_pair` / `ProtectedPairingStore` / `core_hint` protected-store provisioning (`nvs_flash_secure_init_partition`, device `nvs_sec_cfg_t`, `idle/borrower` credential-vault quiescence), HMAC provisioning and eFuse/security programming for this link. Keep global NVS encryption off and preserve existing partitions/settings. Historical implementation and test evidence is retained, not a delivery gate. Do not weaken unrelated Wi-Fi, Browser authority, signed `PPU1` firmware update or official data integrity requirements. Preserve existing rollback; no physical action authorised. S5 acceptance is functional connection and safety evidence, not cryptographic qualification.

Owner-approved architecture and TCP direction: [architecture decision](https://github.com/ConnalM/Plonk-and-Play/issues/14#issuecomment-7137741329), [transport decision and socket audit](https://github.com/ConnalM/Plonk-and-Play/issues/14#issuecomment-7138679955), [governing architecture](PP_DESIGN_SPEC.md#core-and-optional-wireless-taster). Required screenless Core owns all race/detector/storage/SMUGLAND authority; optional paired 7-inch Taster is a restricted client. One codebase, two production firmware builds; integrated development hardware retained. This split is within WP8, not a new product or competing backlog.

| Increment | Status at 24 November 2026 | Exit evidence / remaining work |
|---|---|---|
| S1 — source/architecture audit | COMPLETE | Existing boundaries and approved responsibilities identified; [decision](https://github.com/ConnalM/Plonk-and-Play/issues/14#issuecomment-7137741329). |
| S2 — local software separation | MERGED, source/host only | [PR #16](https://github.com/ConnalM/Plonk-and-Play/pull/16), merge `f4f453f6822f575bb6ef21a837c2273aab769ab6`; [host CI](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45438416154), independent review. Local adapter separates presentation from authority; physical build and acceptance outstanding. |
| S3a — command gate | MERGED, host prototype only | [PR #17](https://github.com/ConnalM/Plonk-and-Play/pull/17), merge `18daf7a865abab5163c8f2925c8fe2aa4d0ae9ee`; [host CI](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45444909719) and independent review. No live transport. |
| S3b — message exchange | MERGED, host protocol only (HMAC/PPTH superseded; bounded framing retained) | [PR #18](https://github.com/ConnalM/Plonk-and-Play/pull/18), merge `a2a4afb59f8282416d81841d043a0021b705e68a`; [host CI](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45446111640) and [independent review PASS](https://github.com/ConnalM/Plonk-and-Play/pull/18#issuecomment-7138979171). Command, result, command context and ping/pong only; [wire specification](WP8_S3B_TASTER_WIRE_PROTOCOL.md) (partial supersession: HMAC/PPTH tags superseded; current engineering read-only direct display uses unauthenticated `PPD2`/`PPD3` on port `42754` per [direct display checkpoint](../acceptance/stage15/direct_display.md)). No live connection or hardware acceptance. |
| S3c — fixed display snapshot | MERGED, host protocol only | [PR #20](https://github.com/ConnalM/Plonk-and-Play/pull/20), merge `861d847515925421107630336bc90ebdcd8f06bb`; [host CI](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45451002605), [independent review PASS](https://github.com/ConnalM/Plonk-and-Play/pull/20#issuecomment-7139554855). Atomic two-lane display snapshot, including Practice display-only validation. Actual producer/consumer, full graphical 800×480 auxiliary presentation (`PPD3` V21 extension reviewed `#8098506028`) and physical acceptance remain open. |
| S3d — authenticated session handshake | SUPERSEDED as V1 link requirement; historical evidence | [PR #21](https://github.com/ConnalM/Plonk-and-Play/pull/21), merge `65b58f03db17dcf7cb581c21ade85f71e8f2303e`; [host CI](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45452128571), [independent review PASS](https://github.com/ConnalM/Plonk-and-Play/pull/21#issuecomment-7139744222). [Handshake specification](WP8_S3D_TASTER_HANDSHAKE.md). Production provisioning, ESP provider, actual network handshake and recovery not certified. |
| S3e — link health and recovery | MERGED, host prototype only (auth-socket assumptions superseded; freshness/deadline/post-result barriers retained) | [PR #22](https://github.com/ConnalM/Plonk-and-Play/pull/22), merge `bc393fd856f63e6d645bb0223774069d4a29f9fe`; [host CI](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45454916780), [independent review PASS](https://github.com/ConnalM/Plonk-and-Play/pull/22#issuecomment-7140110156). [Health policy](WP8_S3E_TASTER_LINK_HEALTH.md), including conservative upper-clock-bound / stale-`GO` clearing and post-result control barrier. Actual clock/touch/renderer integration and physical acceptance open. |
| S3f — command execution safeguards | MERGED, source/host only | [PR #23](https://github.com/ConnalM/Plonk-and-Play/pull/23), merge `7f09dfc9d884d6dd74cf831b08dd87efc2b870f0`; [host CI](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45457938514), [independent review PASS](https://github.com/ConnalM/Plonk-and-Play/pull/23#issuecomment-7140491663). [Execution fence](WP8_S3F_TASTER_EXECUTION_FENCE.md), including Browser-authority linearisation and remote-only LAPS START maximum. No network activation. |
| S3g1 — bounded TCP peer and live host integration | MERGED, source/host only (PPTH/PSK/HMAC superseded; bounded nonblocking TCP and authority fences retained) | [PR #24](https://github.com/ConnalM/Plonk-and-Play/pull/24), merge `ee3ce5ce40f7b08559d12abda377de7505ba8685`; [host CI](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45461478777), [independent review PASS](https://github.com/ConnalM/Plonk-and-Play/pull/24#issuecomment-7141127842). [TCP host integration](WP8_S3G1_TASTER_TCP_HOST.md). No ESP listener or firmware activation. |
| S3g2a — opt-in ESP socket and crypto adapter | MERGED, source/host only (HKDF/HMAC/PSK crypto superseded; bounded socket/epoch/backoff/capacity retained) | [PR #25](https://github.com/ConnalM/Plonk-and-Play/pull/25), merge `b7e655663a817cdb6e67893cea08b367175e631c`; [host CI](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45476233720), [independent review PASS](https://github.com/ConnalM/Plonk-and-Play/pull/25#issuecomment-7143021953). [Socket/crypto source](WP8_S3G2A_ESP_SOCKET_CRYPTO.md). No ESP compile or activation. |
| S3g2b — credential lifecycle and protected storage | SUPERSEDED as V1 link requirement; historical evidence | [PR #26](https://github.com/ConnalM/Plonk-and-Play/pull/26), merge `d52161e0912097b4c7f1e6dbcfd125b16a2e6ed0`; [host CI](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45477968276), [independent review PASS](https://github.com/ConnalM/Plonk-and-Play/pull/26#issuecomment-7143227902). [Pairing vault](WP8_S3G2B_PAIRING_VAULT.md). No actual credential transfer or ESP compile. |
| S3g2c — automatic connection UX | OWNER APPROVED; technical design open | [Decision](https://github.com/ConnalM/Plonk-and-Play/issues/14#issuecomment-7143384071): one available eligible Core connects automatically; multiple Cores offered for selection; remember selection. No codes, dedicated pairing hardware, router or computer. Simple identity, admission/replacement and physical connection remain open; bespoke security and protected storage superseded. |
| S3g2d — automatic discovery and remembered selection | MERGED, source/host only (protected `core_hint`/`PPDH`/PPTH check superseded; selector/pinned BSSID retained) | [PR #28](https://github.com/ConnalM/Plonk-and-Play/pull/28), merge `05f952f0184ca56c912a0bca0ee01b162a53c6ba`; [host CI](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45480644186), [independent review PASS](https://github.com/ConnalM/Plonk-and-Play/pull/28#issuecomment-7143616912). [Discovery policy and adapter](WP8_S3G2D_DISCOVERY.md). Ordinary Preferences NVS (`pp-display/core` in current engineering) replaces protected-store `core_hint` without silent substitution. No ESP compile or active renderer. |
| S3g2e — first-use credential exchange over TLS | SUPERSEDED as V1 link requirement; historical evidence | [PR #29](https://github.com/ConnalM/Plonk-and-Play/pull/29), merge `b6de6e43a1161424a1b7e5996c925d6325214a02`; [host CI](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45482342240), [independent review PASS](https://github.com/ConnalM/Plonk-and-Play/pull/29#issuecomment-7143839533). [First-use TLS exchange](WP8_S3G2E_FIRST_USE.md). Initial identity unverified; no automatic interruption recovery. |
| S3g2f — Mbed TLS first-use channel | SUPERSEDED as V1 link requirement; historical evidence | [PR #30](https://github.com/ConnalM/Plonk-and-Play/pull/30), merge `42936ccf04d76063ae72140605f4b237a2075e5a`; [host CI](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45484230200), [independent review PASS](https://github.com/ConnalM/Plonk-and-Play/pull/30#issuecomment-7144096351). [Mbed TLS adapter](WP8_S3G2F_MBED_TLS.md). No ESP compile, activation or SDK changes. |
| S3g2g — coordinated connection lifecycle | MERGED, source/host only (TLS/PPBS/vault superseded; selector/session/no-displacement lifecycle retained) | [PR #31](https://github.com/ConnalM/Plonk-and-Play/pull/31), merge `ad20d48da7c7060d751d4daaff8e0c78eb314997`; [host CI](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45486009213), [independent review PASS](https://github.com/ConnalM/Plonk-and-Play/pull/31#issuecomment-7144350924). [Lifecycle owners](WP8_S3G2G_LIFECYCLE.md). No active firmware or automatic interruption recovery. |
| S3g2h — ESP platform adapters | MERGED, source/host only (protected-store/borrower-quiescence/PPTH superseded; netif/BSSID/event isolation retained) | [PR #32](https://github.com/ConnalM/Plonk-and-Play/pull/32), merge `32c1397a9c0221e607a1ac27ee6e882154e72c3c`; [host CI](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45487623072), [independent review PASS](https://github.com/ConnalM/Plonk-and-Play/pull/32#issuecomment-7144559527). [Platform adapters](WP8_S3G2H_PLATFORM.md). No ESP target compilation or activation. |
| S3g2i — role startup composition | SOURCE/HOST INCREMENT; protected-store/PPTH path historical | [Startup and isolated SDK compile boundary](WP8_S3G2I_STARTUP.md): boot-lifetime role objects, event hook, committed preference publication, opt-in compile probe (protected `pp_pair` / `nvs_sec_cfg_t` / borrower-quiescence path superseded). Existing integrated entry point unchanged; engineering non-protected build targets tracked separately without production acceptance. |
| S3g2 remaining — production remote integration | OPEN | Actual isolated ESP SDK compile and qualified radio/interface/event order, explicit `WIFI_PS_NONE` on applicable STA roles (31 December owner direction; normal-build integration/verification pending), reliable remembered selection and customer replacement/interruption recovery, real role entry points with Core resource/socket-coexistence facts and Browser-authority/readiness/freshness fences (protected-store `idle/borrower` quiescence superseded), standalone command execution fences (when enabled beyond read-only direct display), renderer selection/status/graphical 800×480/physical touch bridge, generated Core socket/heap/PCB config and coexistence evidence. Current Core AP BSSID (`pp-display/core`) is a temporary radio locator only, not a transport-independent logical device identity ([System Requirements §10](SYSTEM_REQUIREMENTS.md#10-wired-and-wireless-communication)); customer replacement path remains open, with no new cryptography or implementation implied. No physical acceptance inferred from host work. |
| S4 — separate production builds | OPEN | Select Core board/pinout/storage and build both roles from shared source (listener, explicit `WIFI_PS_NONE` on applicable STA roles with checked set/get, and ordinary locator in their respective roles without protected `pp_pair` storage); retain integrated test build, protect accepted artifacts, retain signed `PPU1` update boundaries on Core, demonstrate role isolation and build validation. |
| S5 — dual-device acceptance | OPEN | Real Core/Taster link, power-cycle/reconnect/replacement, verified STA `WIFI_PS_NONE` stability and link recovery, command loss/duplicates/ownership, freshness/stale-`GO` clearing, SD/records, actual detectors and presentation; no degradation of SMUGLAND under saturation, Taster off or reconnecting. Verify agreed timing tolerances, signed update/rollback gates and cumulative physical acceptance. |

WP8 V21 A and B/B2 are source-complete; C1 native per-lane preferences/graphics are merged ([PR #15](https://github.com/ConnalM/Plonk-and-Play/pull/15)) with physical acceptance outstanding. C2 shared audio deferred until the split; D Practice, E auxiliary configuration/renderer and F cumulative acceptance remain open. Timed Stage and basic Drag remain required V1 with separately frozen design and outstanding implementation. Preserve all earlier credited integrated checkpoints; they do not certify the new two-device product. No authorisation for new source work, build, flash or merge follows from updating this plan.

#### Independent Core SD bench checkpoint (7 December 2026)

**Physical bench acceptance: PASS for SD detection and saved Racer creation and persistence.** [PR #46](https://github.com/ConnalM/Plonk-and-Play/pull/46) was merged first as `ccfc2c75eea42855bc20c64d63fb76cb78fa9b3f`. The physically accepted [PR #48](https://github.com/ConnalM/Plonk-and-Play/pull/48) followed as `f40e0d5dc22b3881ab87380b0d0c9d67d5200a63` on `codex/core-runtime-bench`. The combined merge tree matches the physically accepted PR #48 source tree.

The historically accepted PR #48 recovery application was `8896d0afc01957e80cfd134c122fbe2a87067a37`, SHA-256 `3cd401c9bdf73ad271cc75bcfa7d60421dcfac299a6a9c4299500a01c63b865a`. The bench uses an ESP32-S3-N16R8, the verified external SD breakout on GPIO 10–13 at 3.3 V and 4 MHz, and the direct Browser AP. COM12 recorded Race Control accepting **Test / MUG 3** and SD reconstruction after a power cycle. Both built-in Racers and the remembered Race Director were retained. [SD detection evidence](https://github.com/ConnalM/Plonk-and-Play/pull/46#issuecomment-7462126908) · [Saved Racer evidence](https://github.com/ConnalM/Plonk-and-Play/pull/48#issuecomment-7488661730) · [Hardware configuration and rollback](CORE_SD_MUG_CATALOG_INTEGRATION.md#physical-acceptance-and-recovery).

**[Core SD-backed Race History and Track Records](CORE_SD_HISTORY_TRACK_RECORDS_PLAN.md), IN PROGRESS.** The implementation uses the existing shared SD owner, linked History details and Track Record storage. Software verification and independent review precede the physical acceptance gate. History and Track Records were unavailable in that historical PR #48 image; later physical read-only reconstruction and engineering racing evidence are recorded below. WP8 S4 and S5, WP7 real detectors and production hardware qualification remain open.

#### WP8 S4 — Controller parity register and review gate

**OPEN.** Core is the existing P&P controller with the local screen and touch adapter removed. The reconciled PR #51 baseline was the starting reference. Current evidence compares the integrated [entry point](../firmware/src/main.cpp) and accepted test profiles with the independent [Core entry point](../firmware/core/core_runtime_esp32.cpp), including dependent PRs #52–54. A shared class or registered route is source evidence. It does not establish that the independent role wires the facility or has passed its acceptance tests. The installed Core and integrated WP8-02 acceptance images remain the respective recovery references.

| Controller facility and source reference | Independent Core disposition and cumulative acceptance |
| --- | --- |
| Startup, build identity, Message Bus subscriptions, Memory, timing and settlement (integrated setup, loop and [Core wiring contract](../firmware/include/pp/core_runtime_contract.h)) | Both roles use the existing Bus, Race Control, Input, Race Engine and Noticeboard. The Core startup and subscription set is narrower. Compare event routes and tick order, deferred configuration, READY gate, pause/finish settlement, health and startup self-test. Retain startup/role contract, Stage 1–7 foundations and exact builds of both roles. |
| Shared configuration, track and racer assignments, limits, schema migration and restart persistence | Core loads NVS and Track Configuration and seeds a proposal. Compare integrated load/store subscribers, saved setup/entry identities, record ownership and proposal restoration. Reuse Stage 7, storage migration and immutable proposal regressions. The local 999 restriction stays at the integrated touch START boundary. |
| Input detection, configured gates, lane mapping, Practice/Lap/Endurance and future modes | Production Core remains fail-closed with unavailable physical detectors. Engineering Core uses the protected simulated provider; physical keyboard Practice, Laps and both Endurance policies passed PR #53. Production physical detector qualification, Timed Stage and basic Drag remain original open V1 work. Retain cumulative applicable Stage 8/13/15 assertions. |
| Keyboard, PC fixture and Browser engineering controls | Both adapters use the shared simulated-passage admission and timed release for opted-in serial and Browser inputs. A new START after Race Again, confirmed Restart Race, End Race or End Session needs fresh simulation admission. Both lanes and stale queued work retire at exit. Resume and Honour/Grid Restart preserve the frozen definition. Earlier PR #53 bench evidence covers keyboard passages, pause, expiry, spectator rejection and official-record isolation. The 11 December corrections have independent host/source review. Cumulative software verification and the new physical witness are separate. Customer Manual and Automatic Demo remain deferred to the WP9 owner decision, with Attract deferred as recorded. |
| Race lifecycle, Browser state, results and details | Shared handlers cover proposal, START, Practice/Practice Again, PAUSE/RESUME and honour/grid restart, restart/end confirmation, Race Again, finish display/skip, Results/Details, state/fact/noticeboard and SSE. PR #53 physically passed Practice, Laps, both Endurance finish policies, pause/resume, normal V21 Results/Details/Race Again, reconnect and baseline restoration. Remaining applicable Stage 8/13/15 cases, including destructive/authority failure cases, remain open. Preserve existing countdown and presentation facts. |
| Browser authority, navigation and socket capacity | V21, bootstrap, Race Director take/allow/keep, persisted ownership and HTTP/SSE are wired. Retain PR45 navigation, Racer/Wi-Fi fixes and required socket regression. Test spectators, reconnect and multi-client saturation, including transitions between direct AP and LAN. Local touch handover is screen/touch-specific in integrated hardware. Browser authority and equivalent optional remote control remain applicable. |
| Racers and storage ownership | PR46 verified SD wiring, 3.3 V on GPIO 10–13 and 4 MHz. PR48 verified built-in Racers, Race Director creation of Test / MUG 3 and power-cycle recovery. One PhysicalSdOwner serves the catalogue and PR52 stores. Retain catalogue load/create/frozen identity, on-card formats, deny-on-unavailable and restart tests. |
| History, linked lap detail, PB, Track Records, maintenance and SD recovery | PR52 wires the stores and Browser reads. Existing record eligibility, A/B namespaces, 100-session retention, clear request confirmations and failure diagnostics remain governing. Stable History sequences and bounded staging names address review. Confirmed media/write faults remain fail-closed until a settled, controlled restart. PR #54 shares the settled mount gate, retries failed mounts and reconstructs consumers; scratch-media qualification and mounted-media race-record logical recovery remain open. Demonstrate recovery with existing owner policy, real I/O contention, queue/seal latency, old/damaged records, cut points and no data loss before claiming parity. Keep simulation and standalone exclusions frozen at session start. |
| Firmware update, restart, reset and erase | Integrated passes Esp32FirmwareUpdateService to Browser, with update status, online check, staged upload/validation/install, reboot health gate and CustomerMaintenanceService. Core shares customer maintenance and the signed update adapter accepts the isolated engineering target identity. PR #54 signed OTA artifact passed signature, target and tamper host checks; the Core partition table matches the retained readback. Physical OTA activation, bootloader rollback and health-gate qualification remain separately gated and unflashed. Production signing identity and trust policy remain unchanged. |
| Diagnostics and support | Shared routes expose status and basic snapshots. Integrated initializes ProductionDiagnosticRecorder, sets provenance, drains controller trace and has SD-backed export/session lifecycle. Core now shares the recorder and observation path in source, with a FAT short-name SD diagnostic directory. Target persistence, scratch-media recovery, export and diagnostic load tests remain open. Preserve redaction, bounded storage/export, observer and timing isolation and Stage 14C/15 diagnostics; keep engineering diagnostics gated. |
| Output and audio | Integrated attaches OutputModule and publishes/observes existing racing facts. Both roles now attach the existing Output role from the shared controller. Audit and retain all implemented output behaviour and timing; a local rendered panel is screen-dependent. Approved internal speaker, SD speech, Browser destinations and audio preferences are open WP8 audio work, not credited to either build. |
| Taster presentation preferences and local adapter | Integrated loads saved lane labels, graphics and factory defaults and exposes preferences through Browser and the local adapter. Core supplies the shared preferences controller through the Browser routes. Persistence and factory-default acceptance remain applicable. Retain persistence/authority and revision/redraw tests. Screen/touch rendering and gesture witness stay with the integrated reference; controller persistence and applicable outputs stay in Core. |
| Wireless Taster | Shared S3 protocol, security, pairing, transport, lifecycle and startup foundations and S4 build probes exist. The integrated local adapter and independent Core bench do not establish production wireless service activation. Reuse suitable S3/S4 framing, discovery, health and execution code under the 14 December connection decision; bespoke security is superseded. Under the 31 December owner direction, Taster STA must explicitly disable Wi-Fi modem power saving (`WIFI_PS_NONE`) in normal builds (integration/verification pending). Close S5 dual-device tests separately. |
| AP, house Wi-Fi and mDNS | Owner observed AP provisioning, LAN access at 192.168.68.102 and remembered reconnect after reboot. PR45 retained AP and scan/authority checks. PR #53 corrected CONNECT/Change Network styling and redraw-safe request locking; host duplicate-request checks and physical connected control/scan passed. The pinned mDNS responder is linked and AP/LAN/reboot reconnection plus hostname HTTP passed physically. Under the 31 December owner direction, Core house-Wi-Fi STA must also set `WIFI_PS_NONE` explicitly in normal builds (SoftAP unchanged; integration/verification pending). Live saturation and broader router-loss/credential failure qualification remain open. |

**Approved migration (historical design decision; PR #52 comment 7491631475).** Keep both entry points and the accepted integrated build as regression reference. First characterize existing controller subscriptions, startup stages, loop ordering and guarded service registration through one table of role fixtures. Extract those common parts from the existing integrated controller into a shared composition reused by both entry points. Inject board providers, persistent storage, firmware identity, network profile and output endpoints through their current interfaces. Keep display initialization, local touch and local rendering in the integrated adapter. The Core chooses no local screen/touch adapter. Preserve S3/S4 isolation, existing Core Wi-Fi/SD/Racers and reviewed PR52 storage, with no replacement engine, new sporting states or maintenance policy shortcuts.

**Shared-controller implementation in progress.** The integrated and Core entry points now use one controller composition for the authoritative session, Race Control, Race Engine and Noticeboard. Their timing cycle is shared. The isolated opt-in Core engineering profile provides the existing queued Browser fixture requests and serial controls at 115200 baud. Press A (lowercase) to arm, start through the Race Director Browser, then use 1 or 2 to inject a passage through the Input Module. The production build retains unavailable-detector behaviour. Network request locking now lives outside the redrawable form. Connected state presents Change Network as a secondary action. Core selects the ESP-IDF mDNS responder and publishes the existing host and HTTP service name. Firmware execution and network discovery subsequently passed PR #53; service parity remains open.

**Independent Core bench evidence (7 December 2026).** On the Core only, app0 readback matched the authorised engineering image from PR #53 at 9099750 (SHA-256 ae608787fa38f660c7738ccda89d4cea2d98fb304e3391584799c42af85998b5). The prior app0 image was verified and retained. AP startup, LAN reconnect, mDNS HTTP, connected Change Network and one scan passed. Test / MUG 3, Race Director and the original proposal were verified. The image reconstructed 12 readable and two previously unreadable History rows and the known PBs and Track Record. These were unchanged during the test. Serial arm failed before any race. The bench mirrors console output on native USB Serial/JTAG while the Arduino Serial input remains on UART0. The engineering correction installs the native USB Serial/JTAG driver and reads its RX buffer without blocking. The corrected image was subsequently authorised and its live tests passed as recorded below. Timed Stage remains disabled pending its own implementation.

**Independent Core keyboard racing evidence (8 December 2026).** Authorised engineering image f74caa73fc9a49a0922954505d3461917369f2c8, SHA-256 30220e68304e1b89e138899ea654d9841a0abfea25c4e7781adc01f070f48b86, passed app0-only installation and full readback. COM12 arm and both lane keys passed. Lap Race sealed valid at 10/10 on both lanes, crossing inputs while paused were ignored, and the Browser resumed the race. Practice established timing origins and counted one timed lap per lane. Endurance expired after one minute, accepted each final crossing and sealed with two laps per lane. A connected Race Director passed the protected PC fixture Practice check, and a spectator fixture request returned HTTP 403. With the normal Browser keeping the Race Director lease, Race Again through the diagnostic Browser cleared the completed race. Official History, PBs and Track Record, Race Director, the Racer catalogue and the original proposal matched the boot baseline after the test and a controlled reboot. AP startup, remembered LAN connection and mDNS HTTP passed again. COM12 was released.

V21 exposed two defects during that run. Its Results page waited for a History sequence that simulated races intentionally never receive. Its mode selector could send the Lap Race-only full-distance finish policy when switching to Endurance. The software corrections wait only on the authoritative persistence-pending flag and select Finish Current Lap when the previous policy cannot apply in Endurance. Focused Browser tests cover both cases. Live verification subsequently passed on d61436d as recorded below; f74caa7 is historical evidence. Timed Stage is a separate unavailable V1 mode. Full controller parity remains open.

**Normal V21 live acceptance (8 December 2026).** On the new Core, the app0 readback of d61436d7039f54a28c74c4768bae8fb3c7603b67 matched the authorised SHA-256 474fa365ac87b134368b59e4fd8636b870c93374a00d3f8178f658465c7db497. Normal V21 switched directly from a full-distance Lap Race proposal to Endurance, displayed simulated Results and per-lane Details, and used Race Again to reach READY. The one-minute Finish Current Lap run sealed after the final passages at two laps per lane. Stop at Zero sealed with one lap per lane. Both had no official History sequence. The restored proposal, official records, Racers and Race Director matched after restart. AP, LAN and mDNS reconnection passed. COM12 was released. [Physical evidence and exact candidate](https://github.com/ConnalM/Plonk-and-Play/pull/53#issuecomment-7519276377).

**Controller service parity, IN PROGRESS.** Both roles reuse the controller diagnostics subscription, recorder and trace service, Output role and settled physical SD mount recovery gate. Core diagnostics use an 8.3-compatible directory separate from racing records and include source/ELF build identity. The shared mount recovery defers while racing and while the physical SD lease is busy. Core reconstructs History, Track Records and the Racer catalogue after a previously unavailable card mounts. Al's paced snapshot/export correction is now integrated with Archie's PS15.22a sequence reservations on PR #54: settled one-frame snapshot preparation, forward SD cursor, immutable RAM snapshot and separate bounded sender. Host snapshot/recorder/blocked-sender tests passed, and candidate c8e919f passed exact Core production, engineering and engineering-OTA builds plus cumulative host regressions; integrated XIP compiled and linked. Chromium was cancelled on that candidate, and subsequent guard/anomaly-test changes require a fresh exact-head CI result. Live paired-crossing timing/redaction acceptance remains open. Mounted-media recovery, scratch-card fault tests and signed OTA rollback remain open. Core OTA target/signature/tamper software checks passed; physical bootloader/slot rollback remains separately gated. The accepted Taster is the regression reference and remains untouched.

**Controller service software verification.** At 0cdd0daae1718f5e16fb099160f5d7c4a2d5e4ff, the independent Core production and engineering images compiled and linked. Storage, settled recovery, WP6 update and diagnostic regressions passed. The complete integrated XIP application also recompiled the changed controller, linked, passed image validation and retained Octal PSRAM, XIP and the accepted framebuffer and animation flags. Integrated application SHA-256 e990421995729bc5e3946c91efa785db2f1ec224009d9251c7be7809cb9685ce. These are software-only results. [Controller service review and verification](https://github.com/ConnalM/Plonk-and-Play/pull/54).

**Independent Core service bench evidence, 8 December 2026.** PR #54 engineering application 0cdd0daae1718f5e16fb099160f5d7c4a2d5e4ff was installed only to app0 on Core MAC 14:C1:9F:3A:91:50. Full readback SHA-256 matched d6e42e3b26a8dffe137e3deef6fb53e11e604dbcb4a570cf9f7cac9f826f971f. Boot restored the remembered network and Race Director, three Racers, 12 readable History entries with two previously unreadable entries, both PBs and the Track Record. The live export matched the full ELF digest and source/backend identity. A baseline simulated race passed 10/10 on both lanes; Results, Details and Race Again worked, with official records unchanged. Concurrent export failed the timing acceptance: neither lane registered its next lap, and the exact ELF watchdog trace entered the synchronous diagnostic SD read path. Export completed as incomplete; the nonsecret marker was absent from raw and decoded payloads. Core was left PAUSED after the abandon UI timed out; COM12 was released. The marker redaction check passed, but live timing/redaction acceptance remains open until the shared bounded export correction is installed and retested. The racing rollback image, owner SD and accepted integrated Taster are retained.

**SD fault corrections, software verification only.** Failed mounts retry every ten seconds in READY or FINISHED when the owner lease is available. Diagnostic compaction verifies the replacement, keeps the previous committed file and preserves a damaged primary during backup recovery. Focused host tests cover mount retry timing and interrupted publication. Exact candidate builds and scratch-card qualification remain open, as do mounted-media fault recovery, late-start diagnostic recorder reconstruction, physical output consumers and signed OTA activation and rollback.

**Diagnostic recorder recovery.** Both controller roles reopen diagnostics through the recorder after a late mount. The recorder uses the higher of its in-memory sequence and the verified storage sequence, retains evidence gaps, and keeps backup-recovery degradation visible after a subsequent append. A failed or short SD append closes the write path. The host test covers absent media, a higher recovered sequence, older-backup recovery within the same boot and degradation after append. Cold-boot high-water recovery from damaged media and physical timing/redaction remain open. Core has an Output bus endpoint but no demonstrated physical consumer. Signed Core OTA and rollback remain open.

**Core service qualification boundary.** The existing controller and independent Core expose the logical Output endpoint. Neither has a physical consumer to regress. Physical outputs remain original WP7/WP8 hardware work. Signed OTA for the explicitly isolated Core engineering profile uses target core-esp32s3-devkitc-1-n16r8, an ephemeral CI P-256 signing key and the existing PPU1 verifier. The engineering profile requires bootloader rollback and does not enable eFuse anti-rollback. The normal engineering and production profiles retain their current trust and update boundaries. Physical OTA slot testing requires separate approval after exact package and partition layout review. The integrated esp32-8048s070 identity is retained.

**Diagnostic live acceptance — status.** Baseline racing and official-record preservation passed on installed 162eaf1a; concurrent export failed because the synchronous SD read path starved the HTTP task and lost both lane crossings. The nonsecret marker was absent from raw and decoded export, but the test ended LIMITED/incomplete and is not a timing pass. Retest only after the shared paced snapshot/sender correction is installed: verify lap event ordering and timing under concurrent export, slow client, contention and abort, plus export digest/redaction and unchanged official data. Stop before compaction on owner media. Use a spare card for interrupted FAT publication and cold-boot recovery.

**Diagnostic download timing correction.** On installed Core 162eaf1a, the baseline simulated race finished 10/10 in both lanes; neither lane registered a lap in the concurrent sample. The exact ELF traced the CPU1 HTTP watchdog through diagnostic download, recorder read and SD SPI. The log had been rescanned from its start for every record. Marker-specific redaction passed and official data matched its pre-test baseline. The corrected common controller prepares a bounded RAM snapshot only while READY or FINISHED, at most one verified SD frame per paced pass using a forward cursor. A separate low-priority HTTP sender pins the snapshot and holds no SD lease. Busy, incomplete and failed transfers are explicit. Host coverage checks preparation bounds, immutable export during recorder changes, contention, and client abort. Exact candidate live retest remains required, including baseline and concurrent acceptance of crossings, timing, slow transfer and disconnect. The diagnostic sequence reservation remains a distinct change and requires its own scratch-card physical acceptance.

**11 December cumulative software review.** The qualified PR #54 software baseline is `576c1760488e49755bae902e2c723ef74e187db4`. The separate cumulative review line adds the independently reviewed integrated serial gate, session-exit retirement and engineering P1 queue-drain fixes. The [integration authorisation](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7630273673) keeps PR #54 and its rollback reference intact. [Exact software evidence and physical handover status](https://github.com/ConnalM/Plonk-and-Play/pull/54) are tracked on the review conversation. The scratch-card procedures and PC tooling live separately from the firmware candidate. Scratch recovery and racing during normal, throttled and aborted export require separate owner approval and physical evidence. Simulated records demonstrate preservation and exclusion. Positive official writes require the eligible physical path. S4 and DOC-01 remain open.





**Current installed Core and candidate status (8 December 2026).** Installed app0 remains PR #54 source 162eaf1aafca30b7d7a13f77336f2bb1f5f8e366 (SHA-256 72fe62a8a5528148e561f8757c8a41a31faa0b010fbafec9828b0ac88a9103c7). Full app0 readback, boot, READY/V21 LAN and mDNS, full ELF export provenance, baseline simulated racing and official-data preservation passed. Concurrent export failed timing as recorded above. The PR #53 racing rollback, owner SD and original Taster remain protected. Candidate 5d2841f5f277bf30b1091c2b27f7a75feb20b052 passed all three GitHub checks ([Core build](https://github.com/ConnalM/Plonk-and-Play/actions/runs/48087664843)); integrated XIP link and ELF provenance match reported in [PR #54 evidence](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7520965323). This candidate is not installed or authorised for flash. Modelled cold-boot diagnostic identity distinguishes controller epochs; physical FAT interruption remains open. Archie approved distinct engineering OTA target identity `core-esp32s3-devkitc-1-n16r8` and isolated ephemeral test signing, not a final production identity or production key change ([decision](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7521013113)). No previously implemented physical output consumer was identified; original WP7/WP8 hardware/output obligations remain open. Spare card blocks destructive SD tests only; nondestructive timing/redaction and software OTA work can proceed.

**Archie design disposition — PS15.22a durable diagnostic sequence reservation (8 December).** The governing Design Specification, Stage 15 §4, and acceptance PS15.22a require monotonic unique durable sequence numbers across controller epochs. A boot/sequence pair is provenance, not an exemption. At 162eaf1a, `ProductionDiagnosticRecorder::beginNormal` initializes from the largest surviving frame, while `Esp32SpiSdDiagnosticStorage::scanExisting` obtains that value from the chosen primary/backup. A failed append reserves only in RAM, and restoring an older backup after reboot can reuse a previously issued number. This is a pre-existing durable-stream defect, not a new sporting feature. Do not weaken PS15.22a.

Use the existing shared recorder/storage boundary, not another logger. Reserve a finite range of durable sequence numbers **before** exposing any number in that range to an append. Persist a monotonically increasing exclusive allocation boundary in the diagnostic SD namespace, independently of rolling records and their backup. Use two small checksummed, versioned FAT-short-name metadata copies (e.g. `seq-a.bin`, `seq-b.bin`) through the existing PhysicalSdOwner, with generation/overflow validation and verified publication to the inactive copy; never overwrite the only verified boundary. Reserve at boot/late mount or a settled READY/FINISHED service boundary; no additional metadata writes or unbounded waits on the timing-critical append path. A range size of 4096 is an initial engineering choice, not a frozen capacity. The recorder retains its RAM cursor within the range, consumes a number even on ambiguous failure, and drops/marks incomplete evidence when exhausted until a safe reservation is available. On reboot skip the entire previously reserved range, including unused numbers; intentional gaps are permitted and reported separately from known dropped records. Same-boot reopen cannot move the cursor backwards. The durable watermark belongs to the card/stream, not a boot epoch or the rolling primary file; do not use NVS alone because a card can move between controllers.

For clean legacy data with no allocation metadata, inspect all surviving committed copies and validated frame prefixes, preserve existing sequence numbers, initialize above the greatest observable sequence and explicitly report the legacy migration limitation (unobservable historical reservations cannot be reconstructed). If loss/corruption makes the legacy maximum uncertain, or an initialized namespace has unreadable/missing reservation metadata such that the latest allocation cannot be established, keep durable appends fail-closed and existing readable evidence exportable. Never silently treat uncertain metadata as virgin media. Use an explicit support-controlled new stream/generation only if the existing product contract and owner approval allow it; no automatic reset. For normal alternating publication after the first valid allocation, a missing/corrupt peer may conceal a later consumed allocation; do not blindly choose the older copy. Distinguish provably uncommitted staging debris from an uncertain committed boundary; fail closed where ambiguous. Preserve rollback compatibility explicitly: an older image that ignores the reservation metadata is not allowed to append to an upgraded diagnostic stream; use the existing version gate or a reviewed isolated legacy read-only namespace, and demonstrate safe rollback without touching official records.

Acceptance additions under existing PS15.22a/PS15.24/PS15.85/PSF.35: host fault injection at every reservation publication boundary, reboot after success and ambiguous append, older-backup recovery after losing newer primary, exhausted range while racing, same-boot remount, late media, corrupt/absent metadata, legacy migration, sequence/metadata overflow and rollback. Assert no durable number reused, no renumbering of retained evidence, no extra allocation I/O during active racing, correct degradation/drop reporting, and no effect on official data/authority/timing. Scratch-card physical interruption tests still required. Keep this as an open acceptance obligation in PR #54; Archie owns the sequence-reservation design and implementation; Al owns the independent diagnostic-export timing correction. Reconcile both changes before the next exact combined build.

**Implementation status — Archie sequence reservation work (8 December, unqualified).** The policy, fixed 28-byte QSEQ codec, SD metadata adapter, v1-to-v2 legacy migration and recorder fail-closed handling are implemented on PR #54. Metadata uses `seq-a.bin`/`seq-b.bin` and matching FAT 8.3 staging names under each role's existing diagnostic directory. Each boot reserves a 4096-number range; append checks are RAM-only, and exhaustion drops diagnostic observations as degraded rather than doing allocation I/O during racing. The SD append boundary also rejects duplicate/regressing new sequences. Existing duplicate/regressing historical records remain untouched and the export flags them as incomplete/anomalous; a dedicated host regression now covers `10, 11, 11, 9`. A version-2 diagnostic file header distinguishes allocator-managed streams. Validated version-1 legacy streams are migrated only after initial reservation and marked `LegacyMigration`; version-2 streams with missing metadata fail closed. Recovery validates/reserves before reopening writes, and range renewal is settled-only. Host policy tests cover codec checksum/length, reboot skipping unused ranges, restored older backup, ambiguous publication, missing/corrupt peers, interrupted replacement, invalid generation steps and overflow. Candidate `c8e919f9305daf47ace8124b14409268e6147c58` passed exact Core production, engineering and engineering-OTA builds and the cumulative host suite; integrated XIP compiled and linked. Its Chromium job was cancelled. The monotonic append guard and export anomaly regression were added afterwards. The current PR head is `4d4616c318a7179161fb37455c306f4fdbc1ea31`. It adds explicit export reasons (`LegacyMigration` 13 and `SequenceReservationUnavailable` 14), the Browser metadata mapping, snapshot assertion, expanded recorder regression and fail-closed handling when diagnostic stream files are missing but reservation metadata remains. The earlier candidate `c8e919f9305daf47ace8124b14409268e6147c58` passed exact Core production, engineering and engineering-OTA builds and cumulative host tests, but the later monotonic guard, export reason, recorder regression and missing-stream guard are not covered by that result. Exact-head Actions are queued and must pass before the latest code is build-qualified. The work is not accepted or physically qualified. No firmware flashed and no physical SD migration attempted.

**Acceptance order (current).** Shared sporting composition, protected simulation, normal V21 and integrated link have passed the recorded checkpoints. Complete remaining applicable controller service regression and physical qualification, then S5 wireless integration and original outstanding V1 facilities in the work packages below. Do not treat never-implemented outputs, audio, Timed Stage, Drag or real detector hardware as separation regressions. Run cumulative applicable acceptance across Browser V21, Stage 8/13/14C/15, persistence, OTA, maintenance, diagnostics, preferences, network and S3/S4. Record exact revision, profiles, outcomes and run evidence per facility. All applicable previously passed tests must pass independently on Core. Screen and touch dependencies and any other requested exception must be identified by its test, justified and agreed with Archie. Missing hardware coverage leaves that item open. Close S4 only after demonstrated parity and independent review under the documentation Definition of Done. This documentation reconciliation does not change hardware or flash firmware; physical evidence is separately identified above.


#### Outstanding display and audio implementation

Implement and accept the [Integrated Display configuration/restoration](PP_DESIGN_SPEC.md#pp-taster-spec--smug-configurable-taster) and [shared audio contract](PP_DESIGN_SPEC.md#product-facilities-spec--3-audio-and-removable-storage). Acceptance includes factory settings, independent warning cues, priority/stale-queue handling, silent PAUSED lamps, restart/reset retention, offline fallback, diagnostics and responsive racing under media failure. Personalised spoken names remain in §7.

WP8 is an entry dependency for the deferred physical Taster obligations recorded
under WP5: once the physical display/Taster candidate exists, the mandatory
Stage 14C Browser/Taster checkpoint and Stage 15 Phase 8B Browser/Taster
coexistence acceptance must be executed without changing or weakening those
acceptance criteria.

#### Browser visual design and acceptance

**Historical V18 review — superseded by frozen V21 on 20 November 2026.** Gina's design handover and Archie source review are complete. [V18 approved design baseline](https://github.com/ConnalM/Plonk-and-Play/blob/ec46ff5b8df07d1477fa40543423509c778a22d1/design/smugland/PP_Browser_v18_navigation.html); [Archie review](https://github.com/ConnalM/Plonk-and-Play/issues/2#issuecomment-7012907261). All three V16 corrections present in V17; V18 script exactly matches V17 with cosmetic navigation icons. Gina reports 42 focused V17 assertions and V18 responsive checks passing, not independently rerun by Archie. Representative fixtures only; production implementation, authority/timing/persistence and acceptance remain open. No new design expansion; implementation and testing may identify defects or necessary refinements for review.

#### Physical display milestone and deferrals

Accepted static header/control milestone (18 November), not WP8 closure. Preserved application SHA-256 `3649CEE0EE12EF4630EFD5A0825B57EB37B7C3603543E7A9093AA540691D1A08`; recovery copy `C:\Users\conna\Documents\P&P Backups\2026-11-18-WP8-centred-lamps\plonk-and-play-3649CEE0.bin`. [Design constraints](PP_DESIGN_SPEC.md#physical-integrated-display-constraints); [complete earlier evidence, artifact hashes, investigation, source locations and animation procedure](https://github.com/ConnalM/Plonk-and-Play/blob/13662fbc5e42fbc83204b7662643a2c43fe8fefb/docs/MASTER_PROJECT_PLAN.md#superseded-animation-handover--static-taster-presentation). No physical animation, audio, coexistence or real detector acceptance inferred.

Moving cars/flags, physical double buffering and animation polish are deferred until core completion; WP9 decides scope. No new animation experiment now.

Use [XIP build reference](WP7_XIP_APPLICATION_BUILD_REFERENCE.md) and current PR evidence. The original proven tree/image remain protected; separate isolated XIP configuration and full app build passed on 19 November (see §5). Physical and real Browser acceptance remain open.

**G8 closure:** Core-only racing through SMUGLAND and Core + optional Taster racing without phone/PC both work; Browser and local operation converge correctly; display/audio/control failure behaviour is defined and dual-device coexistence is proven.

### GATE C — COMPLETE APPLIANCE PROVEN
Concentrated hardware integration of WP6–WP8 plus cumulative base behaviour: reset/update failures, real sensors/multiple lanes, SD/power failures, display/Taster, Browser/multiple clients, audio, Wi-Fi, diagnostics and long-running races. Gate closes only when the appliance works as one system.

---

### WP9 — v1 optional expansion decision
This is a **scope gate**, not an invitation to add features. Connal and Archie decide whether any currently deferred display/MUG/race-mode facility is essential to v1.

Default answer is **none**. Anything not explicitly promoted remains post-v1.

**GATE D — FEATURE FREEZE:** final v1 feature list is controlled by explicit owner decisions. **Owner scope exception, 21 November 2026:** basic Timed Stage (Rally/Hill Climb/Sprint) and single-lane two-sensor Drag are REQUIRED V1 modes. Owner accepts additional implementation/testing effort and has no fixed launch date; quality and completion, not an artificial deadline, control release. This is an explicit exception to the former Drag/Rally deferral, not permission to add Rex/REU, dual-beam competitive Drag or other optional features. All other promotions still require owner approval and documented scope/dependency review.

---

### WP10 — Qualification and release-candidate acceptance
Run the deliberate abuse/soak campaign: repeated races, reboots, AP+STA cycles, router loss/restore, wrong credentials, DHCP changes, SD removal/recovery, power interruption, storage load/wear/throughput, heap/stack/resources, long-duration races, sensor faults, update/reset/recovery and first-use abuse.

Complete a release-readiness security and privacy review: unauthorised AP/Browser/API access, controller recovery/takeover, home-network boundary, credential/diagnostic redaction, and proportionate device and signed-update production hardening. This is acceptance evidence, not a change to the account-less V1 control model.

Bob may independently review evidence here.

**G10 closure:** qualification and security/privacy matrices pass with no release-blocking defect and no unexplained resource/stability trend.

### WP11 — Production hardware
Finalise PCB/electronics as applicable, components/substitutions, PSU, connectors, cables, SD, enclosure, gantry/mounting and labels. Review connector and power misuse/fault protection, thermal behaviour, practical EMC/ESD/tolerance needs and applicable compliance/marking implications. Build production-intent unit(s).

**G11 closure:** production-intent unit passes all relevant cumulative acceptance and can be built/tested reproducibly, with production hardware and compliance decisions recorded.

### WP12 — Release
Complete instructions, first-start/access experience, firmware/release process, unit identity and known-good release-image control, production programming/provisioning and end-of-line test, support/fault workflow, diagnostic support workflow, applicable customer/legal/safety information, and novice-user Plonk & Play trial. Record the release support, warranty/returns and update/recovery route appropriate to the product.

**GATE E — P&P v1 RELEASED:** a novice can unpack, connect, power on and race; release package/support/provisioning path is complete; no open release blocker remains.

## 5. Current project position and active work

**WP8 local appliance in progress; WP7 real hardware OPEN.** **WP8-02 is CLOSED / PASS (21 November 2026).** The accepted physical candidate is `F6A415CF20AE943095491D8AD7DDCB460E228B05CD74B52505C1744F35C1040A`. Stage 15 Browser authority/record isolation, Stage 13 Results lifecycle and Stage 8 automated racing all passed; the independent guided Stage 8 Taster screen witness also passed. The immutable proposal baseline, original settings and records were verified. The temporary SD-card incident was a physically absent card; powered-off reinsertion restored access without data repair or writes. History remains 12 readable with 2 pre-existing unreadable entries. The source-reviewed external harness pacing correction `8669011d` did not alter firmware or require reflash. This closes only the bounded WP8-02 acceptance; WP0–WP5 completion evidence remains credited, while WP6 physical signed validation/rollback, WP7 real detectors, WP8 production work and WP10 qualification remain open.

### 5.1 Current v1 tasks

| ID / WP | Task / owner | Status and next evidence |
|---|---|---|
| WP8-01 / WP8 | Physical UI/Noticeboard mismatch and isolated XIP build — Archie/Al | PASSED source correction, focused timing regression and candidate build at `9f78657`; exact tree matches Archie's prepared correction. Reported image validation passed; SHA-256 `4A01F0EBE45569719E3282BC63292FACA76C453894E0E7405635F659D5A38812`, image size 0x23fa00, 64% app partition free. XIP/80 MHz Octal PSRAM/single framebuffer/animations disabled confirmed. [Evidence](https://github.com/ConnalM/Plonk-and-Play/pull/3#issuecomment-7012016540). Candidate and accepted recovery image preserved separately and rehashed; [local artifact and proposed checkpoint](https://github.com/ConnalM/Plonk-and-Play/pull/3#issuecomment-7012216516). Cloud copy unverified; physical acceptance remains WP8/Gate C. |
| WP8-02 / WP8+WP3 | Record eligibility and Browser authority — Archie/Al | **CLOSED / PASS (21 November 2026).** Accepted app-only image `F6A415CF20AE943095491D8AD7DDCB460E228B05CD74B52505C1744F35C1040A`. Stage 15 Browser authority/record isolation, Stage 13 Results lifecycle and Stage 8 automated Lap/Endurance, pause/resume and Browser-handover assertions passed. Independent guided Stage 8 human display witness passed with no observed glitches. Immutable baseline/restoration evidence: `acceptance/evidence/wp8-02-final-20261120-232321/`; guided evidence: `acceptance/evidence/wp8-02-guided-stage8-20261121-170852/`. The owner confirmed `ENDURANCE / 943` was manual +/- testing, not configuration corruption. Original settings and records were preserved; SD absence was corrected by powered-off reinsertion without writes/repair. History remains 12 readable / 2 pre-existing unreadable entries. Harness-only pacing correction `8669011d` is approved and does not change firmware. This closure does not credit live detectors, general physical record-eligibility positive/negative and power-cycle tests, production storage/NVS, concurrent HTTP/SSE lifecycle, Stage 14C/15 production gates, Browser V21, audio or hardware qualification. |
| WP8-03 / WP8 | Display setup and shared audio — Archie/Al | C1 source merged (PR #15); native persistence and physical acceptance OPEN. C2 shared sound deferred until Core/Taster split; restoration isolation and cumulative acceptance OPEN. |
| WP8-04 / WP8 | Browser design / implementation — Gina (design complete), Archie/Al | V18 owner-approved subject to testing; superseded by V21 consolidated Browser + auxiliary design, owner-approved and frozen subject to physical testing ([Owner approval, 20 November 2026](https://github.com/ConnalM/Plonk-and-Play/issues/2#issuecomment-7039376953); WP8-08). WP8-02 is now closed; production implementation and acceptance remain OPEN pending Archie review and separate owner authorisation. Correct issues identified by testing through review; no new scope. [V21 implementation brief](WP8_V21_IMPLEMENTATION_BRIEF.md) prepared. |
| WP8-07 / WP1+WP8 | Optional Practice start — Archie/Gina/Al | Owner approved 19 November 2026: SMUG selects Immediate start (default) or five-light Practice start within Open Practice; shared countdown, normal Practice timing and no competitive records. Included in reviewed V21 prototype; effective five reds confirmed in reported targeted regression. Firmware implementation and acceptance after current automated simulation checkpoint. Agree false-start and repeat-start details before implementation. Existing approved standalone display/racing checkpoint unaffected. |
| WP8-08 / WP8 | Auxiliary Integrated Display — Gina (approved design), Archie (architecture/acceptance), Cal (implementation), AntyG (independent review), Dal (bench evidence) | **V1 mandatory; OPEN.** V21 design/prototype is frozen and approved; no new design work. The installed graphical scaffold `92998790` has a physical photo witness but Archie explicitly rejected it as auxiliary acceptance ([#8093240116](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8093240116)). Current owner-authorized correction is the V21 factory/default display plus event overrides, retaining the verified installed image as the reference until its reviewed replacement. The exact first candidate must address Lights Out/Green, finish position/time coexistence, dynamic row width, pause-only overlay redraw and link recovery; don't claim winner, active racer identity or predecessor gap absent authoritative projection. The separate production SMUGLAND → Settings → Integrated Display configurator is also mandatory in this same WP: trace to Gina's exact frozen V21 prototype at commit `b794e9e78642d586b107e6982d0372d7dc356b53`, path `design/smugland/PP_Browser_v21_auxiliary_review.html`, and implement its product configurator/data shape, including protected factory defaults, Clock only/Lap counts/Standings/All presets, field selection, 1–8 lanes/page, 2–60 s dwell, ordered multi-screen cycle, named Save/Save As/Rename/Delete/Restore, live draft/applied 800×480 previews, independent Apply and Save, race-type association and non-disruptive application. Treat prototype-only simulation/mock review controls as design evidence, not product requirements. Keep the accepted engineering sidebar and fixture controls behind their existing engineering build gates. Schedule storage/fallback/recovery and the Core-to-Taster applied-config path as explicit WP8-08 follow-ons; clock-only, standings, cycling and factory-default physical evidence are required before V1 acceptance. Preserve standalone MINIMUG contract and keep personal Browser Screen Designer post-v1. Exact rendering snapshot gaps and any compatible Core projection change require separate review. |
| WP8-05 / WP1+WP8 | Shared configuration/Race Engine — Archie/Al | Legacy 1200-lap and >999 local adjustment host evidence passes. Physical NVS and coexistence remain open. Fix/regress lapTarget + penalties overflow; UINT32_MAX is currently storage/Browser boundary evidence only, not safe Race Engine target. |
| WP8-06 / WP3+WP6 | HTTP socket and WP6 regressions — Archie/Al | Prior source/config and WP6 adapter host tests pass; live saturation/reconnect/coexistence and physical signed update/rollback remain open. Dedicated Taster TCP must preserve existing SMUGLAND capacity; integrated sdkconfig has 10 total sockets versus at least 12 for full HTTP capacity plus Taster listener and peer; S3g2a requires at least 13 including a transient accept/reject descriptor. Final Core allowance, other services, heap and load require measurement; no configuration change authorised. |
| DOC-01 / Support | Documentation — Archie | **Historical consolidation baseline, 21 November 2026.** The 22 original governing documents were consolidated/retired into [Design Specification](PP_DESIGN_SPEC.md), with the [Master Project Plan](MASTER_PROJECT_PLAN.md) as the sole backlog. PR #3 (standalone record-eligibility reference) and PR #4 (design consolidation) both merged on 21 November into `codex/sd-check-storage-latch`; they were not main-branch or current-PR merges. Owner-promoted Timed Stage and basic Drag are required V1. The [manual draft](PP_USER_MANUAL_DRAFT.md), [index](PRODUCT_SPEC_INDEX.md) and [standalone record-eligibility acceptance reference](STANDALONE_TASTER_RECORD_ELIGIBILITY_PLAN.md) retain the accepted scope. V21 frozen design and Timed Stage frozen design remain governing. **DOC-01 remains OPEN:** reconcile the consolidated baseline with the active `codex/shared-controller-core` / PR #54 line, verify no retired document remains an active competing source, resolve semantic contradictions, update the manual only after feature acceptance, and add an enforceable documentation Definition of Done. The 7 December inventory check was a notice-level check, not an exhaustive full-document audit. Release manual still needs customer-facing Rally/Drag detail only after implementation/physical testing, actual screenshots/hardware/support and novice testing. |

Evidence: [PR #3](https://github.com/ConnalM/Plonk-and-Play/pull/3), [issue #2](https://github.com/ConnalM/Plonk-and-Play/issues/2), [18 November checkpoint](ARCHIE_CHECKPOINT_REVIEW_2026-11-18.md) and [compliance reconciliation](ARCHIE_COMPLIANCE_RECONCILIATION_2026-11-18.md). Do not rerun credited tests without relevant change; no flash without separately authorised candidate.

### WP8-08 checkpoints — 27–28 December 2026

**27 December baseline.** The following entries record the earlier boot failure. The 28 December paired installation below supersedes the earlier hardware holds.

- On 26 December, one owner-observed 10-lap two-lane simulated race completed with both Browsers agreeing at finish and the Taster following through FINISHED. This is a bounded connectivity witness, not an extended soak or V21 configurator/display acceptance. [Owner witness](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8091440307); supporting observations [#8091364872](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8091364872) and [#8091387989](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8091387989).
- Optional per-client Browser SYNC is a separate owner-requested presentation refinement, distinct from timing, authority or pixel mirroring. Reconcile its default and navigation boundaries with Design §12.2/12.3 before implementation. It is not a prerequisite for the current Taster correction. [Owner request](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8091561231).
- The accepted working pair after rollback is Core `f4a0d2d17c14f800f55aeb90eec7c899b0c60690` and Taster `92998790`. Candidate Core `9a02b6d0c0cc53082fd7e06e1ea5836a263ce4a8` was fully read back with the approved image SHA, then failed its first boot at the loopTask stack-canary gate after SD mount. Dal restored and read back the Core rollback; health returned HTTP 200. The Taster was not flashed. No NVS or SD data, settings, bootloader, partition table or sensors were changed. [Install and rollback evidence](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8099555168).
- AntyG traced the likely overflow to large auxiliary-config `State` and record buffers on the 8 KB Core loopTask and HTTPD stacks: `load()`, boot logging, display polling, commit/mutation and the two Browser configuration routes. The target stack/high-water measurements remain unverified. [Independent source diagnosis](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8099699076).
- Cal's authorized bounded stack-safety correction is on `cal/v21-aux-configurator`, exact code head `0f0d7553a76eba13c53d87e4cb5e52c0bf7cbcb1`. It moves large State/record/body temporaries to checked heap allocations, removes whole-State copies from boot logging and mode polling, and preserves the existing format, locking, factory fallback and configurator operations. It also applies AntyG's GCC 13 workaround for resetting all saved profiles. The focused store test covers save/reload at all 32 profiles and rejecting profile 33.
- **Independent review PASS for target build/stack verification:** AntyG approved exact code `0f0d7553` ([review](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8119837960)). GCC 13.3.0 `-std=c++17 -Wall -Wextra -Werror`: store regression passes at `-O0` and `-Os`; at `-Os`, engineering_aux, taster_graphical_presentation, direct_display, s5_remote, taster_link_display, taster_link_wire and taster_local_authority tests pass. At `-O2 -Werror`, the store regression is blocked only by the pre-existing `strncpy` truncation warning; it passes with that warning downgraded.
- Dal's exact ESP32-S3 target build, Xtensa stack/frame evidence and retained failed-image trace decode remain pending. Host frames are not target measurements. No target image is cleared for installation.
- AntyG also identified a pre-existing late-SD recovery issue: `sdRecovery_.tick()` does not reload `auxiliaryConfigs_` after a no-card boot. This was outside the authorized stack correction and remains unchanged. Archie must disposition that separate persistence risk before stored configurator profiles pass physical acceptance.
- Keep WP8-08 open through target verification and the separately authorized physical acceptance gate. Preserve the standalone MINIMUG contract. Remaining V1 obligations include logical Core identity and recovery, authoritative specialist-mode/result presentation, audio, physical acceptance, and a documented scope decision on optional SYNC before any implementation. PRs #80 and #81 remain unmerged. This entry does not authorize a merge, flash, data change or new scope.


#### 28 December 2026 — V21 Browser/renderer correction checkpoint

WP8-08 remains OPEN. Archie authorized a deterministic production Browser payload, isolated engineering-mode verification, and correction of the documented V21 Taster rendering deviations (PR #54 comment #8146684094).

- Production payload and engineering fixture split: checked-in `normal_browser_page.inc` is production mode; `browser_engineering_fixture.py` generates the engineering-only drawer in a temporary directory. Commits `e9a082b8584693ca46ca759f98398268c0d639fa`, `708fd5d1176d85cce4389b1eddfaaa527079dff2`, `446b267fb7173134412018f61821edd4c62ba09c`, `98b22d6f41df5da73d0849e9468131a23e9c4db7`, and `83727a706b6f9f8a6d8d767300edeb41f172797a`.
- Locally verified on the production fixture: `python acceptance/stage14c/browser_embedding_contract.py` passed with byte-identical regeneration; `python acceptance/stage14c/browser_engineering_fixture.py --check` passed and confirmed tracked production files were untouched. Earlier Chromium suites passed at their reviewed head; they have not been rerun against this changed mode fixture.
- Taster presentation corrections on the branch: full-screen start clear; scaled near-full-area Clock-only rendering; All-preset Last/Best font reduction; footer fit; singular lap-gap grammar; Practice summary; finished Clock-only result fields; unique sealed winner callout; and documented live Endurance overtime. The Clock-only incremental path now clears only the central clock area, preserving the persistent header/footer on ticks. Renderer commits include `92158ed10c117d353b9625bc578928b9b55e375c`, `6840ca9bd28dda3d30d52f02c4cdf8cfaf11b082`, `2622da25fb20803f07280159d303eb9dc221ad55`, `2c29ad94df20727f5fa9d919316ac2bbc887c55a`, `127ef9e955e4b4981c49356f62f53121f555caeb`, and `86a37ff54e6ef8c5e9355014d59c84bc73620f08`.
- READY proposal projection leaves unnamed proposals as canonical empty slots and publishes only a nonempty proposed name with zero race metrics. Named records follow physical lane identity, including one active racer assigned to lane 2. Validation only accepts named, metric-empty READY records. Legacy payload encoding strips READY name-slot lane markers so old readers still decode empty slots, while the auxiliary payload retains names. No wire version or payload size change. Relevant commits: `b345a58bc6fd9b189cadfa4ffcb519967a141a94`, `6ece6fa24c3458a560b6dce5cb979f913f9e8342`, and `5d83da941a288970cec1e967239e143cf2f35508`.
- Host verification run: production Browser embedding regenerated byte-identically; isolated engineering fixture passed and left production files untouched. The focused Taster presentation test and 800×480 fake-framebuffer regression test both passed with GCC 15.1.0, `-std=c++17 -Wall -Wextra -Werror`. The framebuffer test covers consecutive Clock-only ticks, retained header/footer and status band, countdown clearing, and redraw after transition. Renderer host seam/test commits: `6c919080f8a9168882e44fdbf9474e301093eb8f`, `95ea4f62d3dd9fbc65453c739fced9185cf174bb`, `cf93e958342004c892ee3bd3cc70758943c18251`, and `612de45a21a3960f47c5fa4fa6ed62a51597a38d`. The framebuffer regression also asserts that the status and simulated footer text remain present across consecutive clock ticks.
- The Core-to-Taster projection contract test now covers empty, named two-lane, one-lane on physical lane 2, lane-order, auxiliary payload roundtrip, and legacy payload compatibility (`5d83da941a288970cec1e967239e143cf2f35508`). This test has not run in this local Windows environment because the needed OpenSSL headers are unavailable; it is assigned for AntyG’s Linux verification.
- AntyG review `#8147918583` found the two defects fixed here. Review of the current exact head and supported-runner verification remain pending. Earlier Chromium suites passed on `fc3c0a30`, before the production/engineering fixture change; current-head Chromium configurator, mixed-History and non-official suites still need rerunning. Actual 800×480 product screenshot/Browser-preview parity remains pending. No firmware build, installation, board change, or physical acceptance is authorized. Late-SD profile reload remains a separate unaccepted persistence issue.

**Exact-head follow-up — 28 December 2026, PR #84 `c18176ff41b6c5759154447eb743ebab9f447b94`.** Cal corrected AntyG's projection-test literal, the two-lane READY row mapping for an unnamed Lane 1 and named Lane 2, and expanded the renderer framebuffer regression to exercise Racing partial updates, Paused, Finished, Fault, and maximum-width fields using the actual Barlow/art assets. The presentation host test was rerun locally against the current branch source with GCC 15.1.0 and `-std=c++17 -Wall -Wextra -Werror`: PASS. The exact framebuffer test could not be rebuilt in this Windows mirror because the newly referenced font/art headers are absent from the mirror; the older stub-based run does not qualify the expanded test. The Core-to-Taster projection test also remains unavailable locally because OpenSSL headers are absent. Both exact-head tests need AntyG's Linux run. The two-lane mapping case is included in the current presentation test. The separate Browser `#auxDelete` → `#auxRestore` asynchronous null-state race identified in AntyG #8148193244 is outside the current authorization for the two named Taster defects; it remains unmodified and needs Archie disposition.

**28 December Browser follow-up — exact head `f9789cfae2b0c6195fba2f257d30834398a8ef4b`.** Archie authorized fixing the engineering fixture stdout/base64 contract and the configurator delete/reload/restore race in #8151886515. The runner now accepts exactly one explicitly prefixed payload line and verifies canonical base64 decoding and the generated C++ HTML boundary. The fixture emits that marked line. Configurator reload immediately switches to a loading view; mutation controls are unavailable while loading, and the shared POST path rejects stale actions if data/loading/saving state is invalid. Rejected Delete retains the selection and lets the user retry. A delayed-response Chromium regression covers immediate Delete→Restore, blocked mutations during reload, rejected Delete, and failed Retry. The production embedded Browser payload was regenerated from the updated source.

Local checks on this source: production embedding contract PASS (byte-identical regeneration); isolated engineering fixture check PASS without tracked production mutation; direct fixture stdout/decode PASS (one marked payload, canonical base64 roundtrip, engineering drawer present); CJS runner syntax and both inline Browser script syntax PASS. The full Node/Chromium runner could not start in this Windows executor because the `playwright` module is unavailable. The complete production-gating contract is blocked in this partial mirror by missing `firmware/src/main.cpp`. AntyG exact-head review is pending. No build or board work. No build, flash, or hardware work.


**28 December 2026 — WP8-08 Browser build isolation.** AntyG [passed the software checks](https://github.com/ConnalM/Plonk-and-Play/pull/84#issuecomment-8152461989) on `fa30f91f57e319d7263bf26ad0c16e9fb7e310e5`. [Dal's paired build](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8153072170) linked both targets but exposed an engineering build overwriting the tracked production embed. [Archie's build hold](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8153097282) applied until the isolation checks below passed.

- Code `9bd5cb3b8373029eee3789815b1c4a7df1351f30` generates the interface, wrapper and payload together in `$BUILD_DIR/generated_normal_browser/pp`. Only explicit `python acceptance/stage14c/browser_embedding_contract.py --regenerate` publishes the canonical production file. The default contract compares bytes without updating it.
- Cal ran `acceptance/stage14c/browser_build_isolation.py` with host GCC 15.1 and Xtensa ESP32-S3 GCC 14.2. Both traced the generated include chain and matched the full preprocessed payload across s5-core → esp32dev → s5-core → esp32dev. Engineering was 163,892 bytes, production 156,265 bytes. The tracked production SHA-256 stayed `13af740550caa89fbe2b9039409eee9ffed7bd95294fb916b31fd4191d5ba749`. Stage 8 production gating, production regeneration, isolated engineering check and Node fixture decode passed.
- This pre-script integration test uses profile flags and the actual Browser headers with unrelated dependencies stubbed. The following checkpoint records the subsequent review and target evidence.

**28 December 2026 — paired installation and first physical configurator check PASS. WP8-08 remains OPEN.** [Authorisation](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8153905894) · [Installation, first failures and race evidence](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8154565451) · [Immediate rollback archive](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8153883216).

- [AntyG's review](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8153490481) and [Dal's clean build](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8153696204) passed. The engineering HTML matched the Core ELF, binary and served page. Production bytes stayed unchanged. The Taster build inputs were equivalent. Both live app0 images at `0x10000` matched their approved files byte for byte.
- Core `f5a5b89fe2fed4fd4825c8da0e36d1bac5cc680a`, 1,661,168 bytes, SHA-256 `5bb4e138b73a13b06fae5c2353bad1312137b87507ae284e2df3dba5bbdd647b`. Taster `fa30f91f57e319d7263bf26ad0c16e9fb7e310e5`, 1,146,128 bytes, SHA-256 `bc92aa6134188be6582a4c61828ef28a9eb312b1916cf15fddf7ac91de6dbc9c`. Immediate rollback images `0f0d7553` and `9a02b6d0` remain verified outside the build tree. Preserve immediate rollback files and hashes before reusing any build directory.
- The previous Taster initially cycled after Core boot. One Taster reboot restored a steady display for the two-minute check. The new Taster's first readback stalled. A read-only block transfer verified the entire image without another write. With both new images, 13 samples over one minute reported healthy Core and one AP client. Extended stability and the original cycling cause remain open.
- In SMUGLAND, Clock only → Apply matched the Browser preview and the owner's physical observation of ELAPSED 00:00 without racer rows. The visible engineering controls completed a simulated 10-lap race on both lanes in 61.72 s and 62.76 s. Results were sealed and valid, persistence suppressed and History empty before and after. No separate PB or Track Record comparison was made.
- Cal to review Settings navigation after leaving the configurator and the blank Results gap despite a 1.04 s developer reading. Physical standings, cycling, race-type association, named configuration persistence and recovery on isolated media, late-SD reload and full parity with the frozen V21 reference remain open. This evidence update changes no governing requirements or design.

**31 December 2026 — DOC-01 reconciliation and Wi-Fi no-power-saving STA policy (normal-build verification pending; no A/B causal PASS).** [Owner Wi-Fi direction](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8251978848) · [DOC-01 / A/B freeze disposition](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8253048287) · [Normal-build integration direction](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8253362857).

- **DOC-01 reconciliation on `#84` (`a75baa31`):** ported already-reviewed `#83` (`1c8ab404`) 14 December security-supersession, standalone `LAPS`/`ENDURANCE`, non-official simulation-guard and History-filter reconciliations without overwriting later December WP8-08 evidence; updated [direct display checkpoint](../acceptance/stage15/direct_display.md) and related clauses for the reviewed V21 `PPD3` extension (`450`/`410` payload bytes) alongside `PPD2` compatibility (`362`/`322` bytes) on port `42754`.
- **Wi-Fi STA power-save policy:** Connal directed that Wi-Fi modem power saving is not part of the agreed design; externally powered Core and Taster require low-latency Wi-Fi (`WIFI_PS_NONE`) rather than an accidental SDK default (`WIFI_PS_MIN_MODEM`) on both applicable station roles (Taster Core-AP STA and Core house-Wi-Fi STA; SoftAP unchanged).
- **A/B diagnostic status (`7d5e2b35`, NOT a causal PASS):** diagnostic-only Taster candidate `7d5e2b35` (`PP_S5_DIRECT_DIAGNOSTICS`, Core unchanged) showed a positive lead during a 120.203 s capture (2 initial connect timeouts and 1 initial response timeout, then zero timeouts/stale recoveries; verified `917fdef5` A restored), but missed startup `[AUXPS]` output so actual B power-save mode was not directly witnessed and long-term stability/root cause remain unproven. Normal-build `WIFI_PS_NONE` implementation (checked `esp_wifi_set_ps`/`esp_wifi_get_ps` at init and reinitialization/rejoin, with truthful errors without disabling unrelated Core/AP/race authority), target builds and physical stability/recovery acceptance remain pending.

### 5.1a Owner-promoted V1 race modes — 21 November 2026

**13 December 2026 — first combined on-device simulated functional pass.** [Archie accepted](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7679833638) Dal’s [Circuit and Rally](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7679440295) and [retirement and Drag](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7679775747) observations on frozen #72 `8dc631b78027fc9a9154484eda0021c1a8f50e4a`. Circuit finished 10/10 on each lane and Race Again disarmed. Rally Loop sealed 1.325395 s with zero penalty and retired READY/disarmed in the same epoch. Sportsman staged, showed tree and GO, and sealed +231414 µs reaction and 1329067 µs ET. Official History remained byte-identical. Top-level PB and Track Record stayed zero. The active lane projection changed.

No watchdog appeared in the retained retest. A later 116 ms state probe does not measure confirmation latency. Diagnostics were already LIMITED/volatile at 256 records. The 328 ms cached export overlapped a host trigger only. Durable rollover, device-side overlap, heap and stack margins, missed pulse, real detector timing and release acceptance remain open. Hardware work is paused. Keep #72 frozen and the owner card isolated.

**Browser admission checkpoint (#73, host accepted).** Use the normal Browser with Gina’s frozen Loop and Sportsman views. Report mode availability from controller arming, racer and detector mapping. Live readiness and staging remain separate START checks. No customer hardware enablement. Auxiliary and official History integration remain separate checkpoints.

**13 December — [auxiliary checkpoint](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7680656145).** The integrated 800 × 480 WP7 engineering display follows Core staging, tree, signed reaction and ET for Sportsman. Loop shows stage, attempt, racer, lights, lap progress, Core split hold and finish. No standalone mode, command or wire change. Host rendering and compiler checks do not establish physical readability, paired operation or full device timing. Frozen #72 remains unchanged.
**14 December — [paired build preflight](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7683398588), BLOCKED.** At #75 `6b75e5c` the integrated WP7 uses local authority. The separate TASTER profile cannot link and the Core demo has no active display transport. S4 target composition and S5 link activation require separate scope. [Recovery evidence and future scratch-card checks](../firmware/README.md#paired-demonstration-preflight-14-december-2026-blocked) leave auxiliary rollback and all paired acceptance open. Preserve #72.
**14 December — [S5 preparation](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7684470401).** [Role interfaces and pinned inputs](../firmware/README.md#s5-activation-boundary-14-december-2026) verified at `0deb9f4`. The Core demo has 13 sockets, exactly the S3g2a minimum with ten reserved. Live coexistence remains open. The pinned map lacks protected pp_pair storage. Historical protected-storage blocker superseded by 14 December owner decision; use existing settings without dedicated security provisioning. ESP32-8048S070 is the specified display board. Separate TASTER entry point, paired images, recovery and S5 acceptance remain open.
**Historical evidence (security prerequisites superseded 14 December) — [S5 role wiring](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7685422870).** [Build evidence and protected NVS proposal](../firmware/README.md#s5-isolated-link-evidence-and-provisioning-proposal) supersede preflight for isolated linking and recovery identity. Source `2d10be84da9f17f8186f1928a4db55f3abb09f23` links separate PlatformIO Core and read-only ESP32-8048S070 Taster apps. Startup deliberately denies pairing. Core 72fe62a8 and auxiliary F6A415CF recovery identities credited pending local files and live readback. Socket coexistence, simple automatic connection, physical acceptance and rollback rehearsal remain open; bespoke provisioning superseded. No partition or eFuse approval.
**Historical evidence (security prerequisites superseded 14 December) — [S5 reversible corrections](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7688567274).** [Source and build evidence](../firmware/README.md#s5-dio-and-default-nvs-compatibility-review) at `4339ff1dd8f0e9acbe8c12ad05f2b23f7e2f1bb4` confirms explicit Taster DIO and Core polling after normal work. Global NVS encryption changes default store initialization before setup and risks generation or erase. Keep it off. Dedicated encrypted pp_pair with HMAC was a feasibility proposal, now superseded. Activation, preservation of default data through Arduino recovery, migration, rollback, physical eligibility and customer choice remain open.
**Historical evidence (security prerequisites superseded 14 December) — [dedicated storage integration](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7695312543).** [Linked evidence](../firmware/README.md#s5-dedicated-storage-integration) at `ec360861316a7c230b4036e9afabbdf71f84d32b` supersedes proposal-only status for software. Both S5 roles now include the guarded HMAC read and exclusive pp_pair mount path. Trusted inputs deny startup. Default settings layout and app slots unchanged. No protected partition installed. Settings preservation, device qualification, rollback and physical connection remain open; protected-partition migration superseded. No change to customer discovery or Input Module scope.

**13 December 2026 — [#69 physical witness](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7672866349) · [partial functional pass, responsiveness blocked](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7672888451).** Dal ran frozen `d164ea3b07ec1b0d2c4494a3151ecb4d84cf56ad` on Core with simulated passages and a scratch card. Circuit sealed 10/10 on both lanes with Results, Details and Race Again. Lane 2 required an extra crossing after a missed pulse of unknown origin. Timing accuracy remains unverified. Rally Loop sealed one 1.310637 s split with zero penalty.

After confirmed Rally New setup, `/state` timed out. At uptime 1714954 and 1719954 ms the watchdog reported IDLE1 starvation with CPU1 running `httpd`. HTTP recovered in the same epoch with READY, retired result and simulation disarmed. The sequence establishes correlation only. No diagnostic download was running. Limited diagnostic retention remains a separate observation.

[Both retained stacks](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7676946017) decoded against artifact 16640880576 show Browser observation logging in synchronous full-file diagnostic eviction. The first sampled a file position check and the second sampled an SD write. The cumulative #71 branch retained this loop. [Draft #72](https://github.com/ConnalM/Plonk-and-Play/pull/72) batches the copy and checks elapsed time between I/O calls. Physical responsiveness remains unproved. Physical testing is paused. A controlled retest needs owner clearance, unchanged watchdog settings and isolated owner storage. Check confirmation, request result, HTTP responsiveness, epoch, retirement and disarm together. Drag, concurrent export, peak memory and the missed pulse remain open.

**13 December 2026 — [owner scope clarification](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7670100521).** Standalone Integrated Display setup and start are LAPS/ENDURANCE only. The combined branch exposed Practice through direct setup and inherited proposals. The correction checks authority in Race Control and keeps auxiliary views read-only. Gina’s linked HTML and manuals remain the Browser design baseline. The first integration covers simulated single-entry Loop and Sportsman setup and run views. The #71 correction adds a read-only Practice banner in both profiles, live pre-start staging, all current Loop splits, single-run review and retained Drag setup pending external ARM. The Browser now holds each intermediate Loop split for the approved three seconds from its controller crossing. BEST comparisons, measured speed, wider setup and results flows and independent visual acceptance remain open. No expansion of the frozen #69 witness.


#### Engineering checkpoint · 12 December 2026 · #54

#58 at 9ea9d9f corrects selected Best Run DNF scoring. #60 exercises circuit → Rally → Drag → circuit on one controller with simulated inputs. #61 adds Browser Loop and Sportsman controls. #62 adds read-only engineering display facts. Host tests and S3 links cover engineering integration only. Physical, full UI, official records, interoperability and release gates remain open.

Each generated partition table has two 6,553,600-byte app slots at 0x10000 and 0x650000. Figures in bytes use firmware.bin length and ELF static sections. Deltas compare each target with 33feb3b231081b6278e28256cde3a52209690b37 in the same role. Baseline and normalBase are that revision. Combined is 95f5549, browser is 97ea121 and aux is c4825d9, each with PP_TIMED_STAGE_ENGINEERING and PP_DRAG_ENGINEERING. Off and normal use c4825d9 without either flag.

| Target | Build | App | Δ app | Free per slot | DRAM data + BSS | Δ DRAM | IRAM incl. vectors and padding |
|---|---|---:|---:|---:|---:|---:|---:|
| core | baseline | 1277840 | +0 | 5275760 (80.50%) | 107396 | +0 | 81664 |
| core | combined | 1281120 | +3280 | 5272480 (80.45%) | 111268 | +3872 | 81664 |
| core | browser | 1286768 | +8928 | 5266832 (80.37%) | 111764 | +4368 | 81664 |
| core | off | 1279856 | +2016 | 5273744 (80.47%) | 107396 | +0 | 81664 |
| core | aux | 1286768 | +8928 | 5266832 (80.37%) | 111764 | +4368 | 81664 |
| core | normalBase | 1272864 | +0 | 5280736 (80.58%) | 107268 | +0 | 81664 |
| core | normal | 1274800 | +1936 | 5278800 (80.55%) | 107268 | +0 | 81664 |
| taster | baseline | 1376912 | +0 | 5176688 (78.99%) | 123452 | +0 | 83200 |
| taster | combined | 1383120 | +6208 | 5170480 (78.90%) | 127388 | +3936 | 83200 |
| taster | browser | 1388752 | +11840 | 5164848 (78.81%) | 127996 | +4544 | 83200 |
| taster | off | 1379712 | +2800 | 5173888 (78.95%) | 123452 | +0 | 83200 |
| taster | aux | 1390192 | +13280 | 5163408 (78.79%) | 127996 | +4544 | 83200 |

PlatformIO espressif32 8.0.0, Arduino, esp32-8048s070. Core comparison links core_runtime_esp32.cpp and system_time.cpp using partitions_16mb.csv, bench MUG trace, two entries, four SSE clients and PP_CORE_ENGINEERING_SIMULATION or PP_S4_PRODUCTION_CORE (normal rows). This isolated comparison cannot certify the pinned ESP-IDF release. Integrated Taster uses stage8bp1s3sd-wp7-physical-racing-test with test key only. Normal signed Taster remains unmeasured.

Follow-up d80b2a8 with both flags adds 144 app bytes per target over aux and leaves static DRAM unchanged. Core uses 1,286,912 (+9,072 against baseline), leaving 5,266,688 (80.36%). Taster uses 1,390,336 (+13,424), leaving 5,163,264 (78.79%).

History guard 198db26 (both flags, same profiles and partitions) uses 1,286,944 Core bytes (+32 vs d80b2a8), leaving 5,266,656 (80.36%). Taster uses 1,390,352 (+16), leaving 5,163,248 (78.78%). Static DRAM remains 111,764 and 127,996 respectively. Writable slot isolation passed. Eligible physical results and schema migration remain open.

Browser contract correction 2936ee8 (same engineering comparison profiles) uses 1,286,928 Core bytes and 1,390,336 integrated Taster bytes, each down 16 from 198db26. Free per slot is 5,266,672 (80.36%) and 5,163,264 (78.79%). Static DRAM remains 111,764 and 127,996. Pinned IDF images unavailable. Local Chromium 156 with Playwright 1.62.1 passed the unchanged B2 suite including rejected draft save and successful retry. Local S2 and C1 gates passed.

Browser journey e11e57b adds 320 bytes per image vs 2936ee8. Core comparison uses 1,287,248 bytes with 5,266,352 (80.36%) free. Integrated Taster test uses 1,390,656 with 5,162,944 (78.78%) free. Static DRAM remains 111,764 and 127,996. Embedded page with intercepted HTTP passed simulated setup, run, results and retirement. Real device transport and pinned IDF builds remain open.

Standalone Taster after #67 — the schema 2 text renderer passed host projection, freshness and expiry tests and the ESP32-S3 standalone role compile probe. No Core or integrated application code path changed. Standalone probe objects are not linked app images, so slot and runtime memory figures for this target remain unavailable. Panel and wireless qualification remain open.

Core demo build route after #68 — the engineering-only draft selects both racing flags under pinned IDF v5.5.5. Require exact-head successful link, digest and section evidence in the associated PR before treating any candidate as built. Prior Arduino comparison figures do not qualify. Rollback source is 3d66c05d1e7f07d66014b050c92ad64255b0096c. No physical qualification or approval to flash.

WP2 / WP8-05, 13 December — independent single-run History codec on frozen #69. Host fixtures round-tripped Loop and Sportsman alongside circuit History through reconstructed transactional slots. Corrupt, incompatible, unsealed, simulated and non-official inputs rejected. PB and track record unchanged. Official publication remains blocked by simulation-only START and frozen ineligibility. Settlement binding, device History retrieval and WP10 physical qualification remain open. No demo image change.

WP2 / WP8-05 — #70 read-only host extension. Interleaved PSF1 and RUN1 v1 reads after store reconstruction use persistent sequence IDs. The Browser fixture checks unknown/corrupt reporting, circuit lap details, Loop splits, DNF, signed Sportsman reaction and delayed responses. DOC-01 reconciles the older optional All / Lap / Endurance wording for this fixture by adding Loop and Sportsman categories when present. Formal specification closure, retry/event policy, Drag bests and additional geometries remain deferred. At that checkpoint both the official writer and device RUN1 reader remained open.

WP2 / WP8-05 — [13 December controller retrieval checkpoint](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7680656145). The combined engineering Core now reads committed RUN1 alongside circuit PSF1 through the existing History index, Results and Details routes. The Browser uses Loop review and Sportsman result layouts. Host fixtures cover reconstructed mixed storage and sequence selection. No official writer, synthetic device rows, parallel store or change to START eligibility. Actual Loop and Sportsman sessions remain simulated and excluded. Physical mixed retrieval, memory margins and official settlement publication remain unverified. Auxiliary work remains separate. Dal retained 162eaf1a as rollback. #72 remains the frozen functional witness.


Static DRAM growth warrants checking runtime margins. No separate static PSRAM payload identified in ELF (.ext_ram.dummy is mapping space). Dal to check heap minima, PSRAM, stack, timing and watchdog under concurrent racing, Browser, display and storage load at the next physical witness. AntyG review pending.


**Scope decision:** Timed Stage (Rally/Hill Climb/Sprint) and base single-lane two-sensor Drag are **required for V1**, not post-V1. Owner has no fixed go-live date and accepts the additional implementation, integration and qualification work. Neither design-only sign-off nor simulated prototype tests count as firmware/product acceptance. WP8-02 physical acceptance is closed. Al should assess dependencies and effort before scheduling the approved V21 Browser implementation and the new mode implementation; neither is authorised merely by this status correction. New release gate: both modes must pass complete race-engine, sensor, controller, Browser, auxiliary-display, records/persistence, negative/lifecycle and physical acceptance alongside existing V1 modes.

| V1 requirement / responsible work | Approved baseline and outstanding delivery |
|---|---|
| V1-TIMED-STAGE / Race Engine + WP8 Browser/auxiliary — Al implementation, Archie review | **Required V1, design frozen.** [Final HTML](https://github.com/ConnalM/Plonk-and-Play/blob/c26ff55dc6d21cd1317d92ca239c3db063b85f07/design/smugland/PP_Timed_Stage_review.html), [manual](https://github.com/ConnalM/Plonk-and-Play/blob/d3f46e8a56e134e11388e6127d957283259167af/design/smugland/PP_Timed_Stage_manual.md), [evidence](https://github.com/ConnalM/Plonk-and-Play/blob/8368c32bb1c62cbe4bd7f95f2af62a129b1c2cac/design/smugland/PP_Timed_Stage_test_evidence.md), 146/146 reported prototype assertions, [owner design freeze](https://github.com/ConnalM/Plonk-and-Play/issues/2#issuecomment-7047117044). Implement authoritative timing, configured attempts and penalties, stage/event classification, DNF/retry/tie rules, sensor mapping, lifecycle and actual results/record policy. Full host/Browser/physical tests OPEN. |
| V1-DRAG / Race Engine + WP8 Browser/auxiliary — Al implementation, Archie review (Gina only for approved design questions) | **Required V1, visual design approved and frozen; Gina programme closed.** [Owner freeze, 22 November 2026](https://github.com/ConnalM/Plonk-and-Play/issues/2#issuecomment-7085705598); [final HTML](https://github.com/ConnalM/Plonk-and-Play/blob/62bb2657519db57a065570c953311efdd638efdb/design/smugland/PP_Drag_review.html), [manual](https://github.com/ConnalM/Plonk-and-Play/blob/ad0ec57053eac2118f24320b124507b10f8158f8/design/smugland/PP_Drag_manual.md), [127/127 design regression](https://github.com/ConnalM/Plonk-and-Play/actions/runs/45066450633). Production implementation and acceptance remain open. Base two-sensor **single-lane** staging, rollback, Sportsman/Pro tree, reaction/ET, red-light, results, optional average speed, RACE AGAIN/NEW SETUP and auxiliary. Implement/test actual state machine, start/finish timing, record policy and physical acceptance. Dual-beam/REU competitive Drag and trap-speed hardware remain post-V1. |

**12 December engineering checkpoint (Cal).** [Planning gate accepted on PR #54](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7651426714). [Draft #57](https://github.com/ConnalM/Plonk-and-Play/pull/57) demonstrates the simulated one-lap Loop. The stacked engineering tests add splits, reversible point-to-point timing, sanctions, ordered attempts, retries and classification. See [test bounds and reproduction](../firmware/README.md#timed-stage-engineering-test-v1-51a). Connal approved the slowest valid adjusted finish including penalties plus the configured DNF penalty on 12 December. Independent review, production integration, Browser/auxiliary, records, full lifecycle and physical qualification remain open. The combined host witness now exercises Circuit → Rally → single-lane Drag → Circuit on one controller. Best Run compares only selected adjusted best scores. All Runs replaces each DNF separately. The Stage 8 fixture explicitly rearms simulation after retirement. ESP32-S3 Core runtime and Core and Taster role probes compiled as objects with both flags and with neither. No linked image or release acceptance is claimed.

**Browser engineering follow-up.** Armed Loop and Sportsman setup, live timing and result projections added behind both engineering flags. See firmware/README.md. Full Browser, auxiliary, physical and storage acceptance remain open.

**Auxiliary engineering follow-up.** Local WP7 read-only view and paired engineering display schema 2 added for Timed Stage and Drag. Host round trips and ESP32-S3 object compilation only. Full auxiliary, persistence, network and hardware gates remain open.

**Planning gate:** assess implementation effort, shared engine/sensor interfaces, race results schema, track configuration and UI/auxiliary integration after the closed WP8-02 checkpoint; sequence small verified increments rather than expanding the accepted candidate. [Owner promotion on issue #2](https://github.com/ConnalM/Plonk-and-Play/issues/2#issuecomment-7061304177).

### 5.2 Later v1 tasks — deferred by dependency, not abandoned

| WP | Outstanding work |
|---|---|
| WP7 | Integrate real optical detectors, wiring, gantry, Track Setup, replacement/fault handling, two-lane product-intent detection and expansion architecture. |
| WP6 | Physical signed firmware validation/automatic rollback. |
| WP8 / Gate C | Concentrated Browser/Integrated Display coexistence, Stage14C and Stage15 Phase8B, official-record isolation/reconnect/power-cycle, NVS, physical storage, audio and local operation. |
| WP9 | Owner scope gate; Timed Stage and base single-lane Drag explicitly promoted to mandatory V1 on 21 November 2026; other options excluded unless separately approved. |
| WP10 | Long-run qualification/abuse, network/SD/power/resource and diagnostic rollover follow-up, detector faults, independent review. |
| WP11 | Production PSU, electronics, cables, connectors, enclosure, gantry and reproducible tests. |
| WP12 | Instructions, novice-user trial, production/release/support process. |

## 6. Status reporting

When Connal asks **“where are we?”**, the answer must come from this file plus current repository evidence, not memory.

Routine status should contain only:

- current WP/gate;
- what has closed since last report;
- blockers;
- whether Connal must decide/do anything;
- next gate.

Technical detail remains in the underlying specifications, reconciliation, commits and acceptance evidence unless Connal asks for it.

## 7. Post-v1 / v2 candidate backlog

These entries preserve the existing deferred scope decisions. They are not a
separate plan or a commitment to a v2 release feature set. Prioritisation and
design approval remain outstanding; no entry may be promoted into v1 without
the Project Owner's explicit approval.

| Candidate | Disposition |
|---|---|
| Personal MUG displays | Post-v1 |
| Dedicated TV/projector display | Post-v1 |
| Timed Practice | Post-v1 |
| Wireless detectors | Post-v1 |
| Screen Designer | Post-v1 (distinct from the V1 auxiliary field-selection editor) |
| Multiple physical auxiliary displays, inter-P&P communications and independent per-unit configurations | Post-v1; single auxiliary Integrated Display only in V1 |
| Automated showcase of screens and product capabilities | Post-v1; distinct from ordinary simulated race presentation |
| Championships/events | Post-v1 |
| Rex/REU-dependent facilities | Post-v1. The 22 October architecture, analogue-interface and electrical records are preserved as [historical future-reference inputs](MAIN_BRANCH_RECONCILIATION_2026-11-21.md); core P&P remains independent and no V1 REU, controller-wiring, BEMF or motor-observation commitment is implied. |
| Personalised spoken announcements using racer names | Post-v1 |
| Named Race Setup presets / Save Setup and Load Setup | Post-v1 candidate if real use warrants it |
| Richer Racer/Car profiles, long-term statistics and car-specific records | Post-v1 candidates; stable identities retained in v1 |
| Other later expansion | Post-v1 unless explicitly promoted |

### 7.1 Previously deferred/unallocated design decisions

| Decision | Disposition |
|---|---|
| Exact controller hardware, electronics, speaker/amplifier, power and physical product | Required v1 under WP7/WP8/WP11 as applicable |
| Audio/SD implementation | WP8-03; required v1 audio and existing storage foundation |
| Persistence/history schema | Existing frozen storage design controls; outstanding compatibility and qualification in WP8-05/WP10 |
| Visual tokens, fonts, responsive design | WP8-04 for v1 |
| Physical moving cars, chequered flags, double-buffer experiments, animation polish | Deferred until core complete; WP9 scope decision |
| Power Module electrical design and RMS Yellow/Red/resume/track-power detail | Unallocated optional scope; WP9 |
| Attract hardware/artwork/sequence/wake-exit and local/Browser scope | Optional WP9 decision; automated showcase is deferred post-v1 as above |
| Shared simulation-input foundation and automated physical acceptance | WP8-02: accepted arm-enabled mechanism using PC-driven test sequences and no separate Race Engine. Standalone and SMUG paths were verified; simulated races remain excluded from records. Future customer Demo work remains separate; build/flash still require owner authority. |
| Customer Automatic Demo Race virtual-car routine, physical detection during Demo, manual controls and demo UI | Detailed design deferred; WP9 scope decision. Reuse WP8 simulation foundation; all simulated races non-recorded. |
| QR connection aid | Later optional enhancement |
| Drag dual-beam/REU design | Post-v1 |
| Championship management including CONTINUE | Post-v1 |
| Optional fuel/pit/refuelling, tyres/weather and sector/trap capabilities | Future candidates, no v1 commitment |
| Customer-installed audio packs | Outside approved scope, no automatic promotion |

Residual reconciliation is DOC-01; old stage deferrals are not automatically new tasks. Credit later acceptance and preserve existing scope. This register is not a promise about the contents of v2.


### WP8 design governance

For WP8-08, the governing auxiliary configurator reference is Gina's frozen V21 artifact at repository commit `b794e9e78642d586b107e6982d0372d7dc356b53`, `design/smugland/PP_Browser_v21_auxiliary_review.html`. Implementation and review reports must identify this artifact/revision and the corresponding source paths and [the consolidated Integrated Display design contract](PP_DESIGN_SPEC.md#pp-taster-spec--auxiliary-display), including its named-configuration requirements. Preserve previously accepted Browser transport behavior and engineering-only fixture controls under their existing build gates. Prototype-only mock controls are not product requirements. If an implementation exposes a screen or behavior with no approved design, escalate it to Connal and Gina; do not invent a replacement design.
