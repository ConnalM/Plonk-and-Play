# WP8 Shared Simulation and Physical-Taster Acceptance

**Status:** Acceptance and engineering simulation facility. The shared simulated Input Module boundary is compiled only in explicitly opted-in acceptance/engineering profiles (`PP_WP7_ACCEPTANCE_SIMULATION=1` for isolated XIP, `PP_SIMULATED_RACING_TEST` for `stage8bp1s3sd-simulated-racing`, and `PP_CORE_ENGINEERING_SIMULATION` for the engineering Core profile); it is absent from normal XIP, normal `stage8bp1s3sd`, and `PP_S4_PRODUCTION_CORE`/`TASTER` customer firmware.

## Boundary

All four detector origins terminate at the existing Input Module and are
consumed by the existing Race Engine, Race Control, Message Bus, Noticeboard,
Taster presentation and Browser projection. There is no second racing loop.

| Origin | Current use | Record policy |
|---|---|---|
| Physical detector | Normal racing | Existing frozen source/eligibility policy |
| Customer Manual Demo/Test via SMUG | Design §9.3–§9.4; deferred to WP9 (no customer ingress in this build) | Must arm `simulatedSession`; never official |
| Automated Demo | Reserved future origin only; no customer feature in this build | Must arm `simulatedSession`; never official |
| PC acceptance script | Opt-in engineering `/fixture` input | `simulatedSession` is frozen at START; never official |

The engineering serial `a` key arms simulation for a new START, and `1` and
`2` use the same passage gate as the PC fixture in an explicitly enabled
simulation image. Both lanes use the shared
busy check and timed release. Ordinary sessions reject the keys. Normal XIP
builds omit these serial commands and leave the fixture action unavailable.
The isolated XIP build opts in with `PP_WP7_ACCEPTANCE_SIMULATION=1`; the
dedicated PlatformIO physical-racing bench profile opts in via
`PP_SIMULATED_RACING_TEST`.

The separate PlatformIO `stage8bp1s3sd-simulated-racing` profile also exposes
and services the engineering Browser fixture. Its P1 and simulation flags
are sufficient for queue processing. The normal `stage8bp1s3sd` build
omits the simulation flag and keeps this ingress unavailable. The separate
engineering Core profile opts in via `PP_CORE_ENGINEERING_SIMULATION` through
the same shared simulated Input Module boundary, while `PP_S4_PRODUCTION_CORE`
and `PP_S4_PRODUCTION_TASTER` reject all simulation flags at compile time.

`simulatedSession` is frozen into `SessionDefinition`. The Race Engine gates
History, Personal Bests, Track Records and persistent race details on that
frozen flag. A simulated session may remain live on the Noticeboard, Taster
and Browser, but cannot later become official through SMUG connection or
control handover.

Race Again, confirmed Restart Race, End Race and End Session preserve sporting
setup and retire the previous fixture admission. The controller adapters clear
both virtual source levels and release timers before the next input sample.
The Browser reports stale queued commands and requests whose bodies straddled
the exit as cancelled. A new engineering race needs explicit re-arm before
START. Resume, Honour Restart and Grid Restart continue the same frozen
session and retain its simulation and record eligibility.

## Standalone Taster bridge

On the acceptance image only, `/fixture` accepts `taster-setup`,
`taster-arm`, `taster-start`, `taster-pause`, `taster-resume`,
`taster-lane1`, `taster-lane2` and `taster-reset` while no controlling Browser
is connected. The bridge calls `Wp7PhysicalRacingUi` for setup/start/pause/
resume, so requests retain the registered `StandaloneTaster` endpoint and
Race Control's ordinary authority decision. Crossings remain the existing
momentary simulated Input Module sources. A connected Race Director blocks
every `taster-*` action, just as it blocks a physical local action.

Sequences and assertions are external:

- `acceptance/stage8/physical_taster_simulation_acceptance.py` exercises
  standalone setup, START, PAUSE/RESUME, two-lane finish, Browser-visible
  result and record snapshots.
- `acceptance/stage13/http_acceptance.py` is the revised controller/SSE
  simulated-race acceptance.
- `acceptance/stage15/multiclient_http_acceptance.py` is the revised
  multi-client authority/SSE acceptance.

All scripts require an explicit authorised URL and `--acceptance`. They do
not erase records. The physical test operator must still witness the Taster
screen during each generated state; remote Browser state proves projection,
not pixels.

## Acceptance coverage and limits

The shared host journey verifies simulated session freezing, normal timing,
finish settlement and record exclusion. The external Taster journey adds
standalone authority and pause/resume. Stage 13/15 cover controller authority,
Browser convergence, SSE replacement and Browser-visible result/detail data.
The image is only prepared in this checkpoint: it must not be flashed or run
on the physical Taster without a separately authorised physical test.
