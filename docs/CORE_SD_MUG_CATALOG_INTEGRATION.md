# Independent Core — SD-backed saved Racer catalogue integration

## Scope

This is a bench integration of the existing product `PhysicalSdOwner`,
`Esp32SpiSdStore` and `MugCatalog` facilities into
`firmware/core/core_runtime_esp32.cpp`. It does not create a second SD mount
owner and does not move saved Racer data into NVS.

The Core keeps its existing NVS-backed small configuration and authority
state. Saved Racer/MUG catalogue records use the established SD Store
namespace (catalogue A/B slots 210/211 and staging slot 212).

## Runtime composition

Startup order:

1. Start the existing Core NVS store.
2. Set the SD owner's lifecycle from Race Control and mount the physical card.
3. Start the shared SD Store. Create its directory on first use, require a
   readable directory, and follow the configured temporary-file cleanup scope.
4. Load the MUG catalogue. `EMPTY` is a valid first-use state;
   `CORRUPT`, `NO_MEMORY` and `UNAVAILABLE` must not be treated as empty.
5. Report the outcome on the ESP-IDF console captured by COM12. Browser
   startup follows the load attempt. Race Control and Browser share the
   catalogue, and Race Control is the Browser's `MugCatalogAuthority`.
   The Browser receives no direct filesystem or Store access.

The single `PhysicalSdOwner` arbitrates access for the Store. The Core bench
uses 4 MHz SPI because that is the clock at which this specific board/card/
breakout combination passed the read-only physical detection test. The
integrated product owner's existing 20 MHz default is unchanged.

## Boundaries

- This is not final production Core board qualification or completion of WP8
  S4. The selected production Core PCB and complete production pin/resource
  profile remain governed by the project plan.
- History, Track Records, active details, diagnostics persistence, detector
  drivers, Taster, maintenance/reset and storage recovery are not added here.
- The existing Core bench continues to fail closed for unavailable detector
  capability and unavailable History/Track Record stores.
- No MUG profile is created or changed by startup. Loading reads the existing
  catalogue; the normal Browser create operation is controller-authorised by
  Race Control and writes through the established catalogue transaction.

## Physical acceptance and recovery

**Bench acceptance passed on 7 December 2026.** PR #46 verified read-only card detection. PR #48 accepted a Browser-created saved Racer named `Test` as permanent ID 3. Core startup reconstructed that same entry after a power cycle. MUG 1 and MUG 2 remained ACTIVE and Race Director authority was retained.

| Item | Verified bench configuration |
| --- | --- |
| Core | ESP32-S3-N16R8 module on the carrier marked `2025-V1.4`, 16 MB flash and 8 MB Octal PSRAM |
| Identification | MAC `14:C1:9F:3A:91:50`, native USB Serial/JTAG on COM12 at 115200 baud |
| SD breakout | 3.3 V and common ground, CS GPIO10, MOSI/DI GPIO11, SCK GPIO12, MISO/DO GPIO13 |
| SD operating point | FSPI at 4 MHz, card reported SDHC/SDXC with 15,931,539,456 bytes, firmware uses FAT 8.3 slot and staging names |
| Browser and application | Direct `Plonk-and-Play` AP at `192.168.4.1`; `app0` at `0x10000` |
| Installed firmware | `8896d0afc01957e80cfd134c122fbe2a87067a37`, 1,257,728 bytes, readback SHA-256 `3cd401c9bdf73ad271cc75bcfa7d60421dcfac299a6a9c4299500a01c63b865a` |

The combined Core development baseline is `f40e0d5dc22b3881ab87380b0d0c9d67d5200a63` before the documentation and CI checkpoint. Its tree matches the installed image's source tree. The independent Core bench acceptance does not extend to a production carrier, real detectors, a wireless Taster, History or Track Records.

The local recovery folder `%USERPROFILE%\Documents\P&P Backups\2026-12-07-Core-PR46-PR48` holds the accepted PR #46 and PR #48 applications, the earlier Racers and PR #48 rollback images, the installed SDK and partition configuration, and filtered COM12 and catalogue evidence. The recovery manifest records the length and SHA-256 of each retained file. The original evidence and firmware images are retained separately.

- [PR #46 detection evidence](https://github.com/ConnalM/Plonk-and-Play/pull/46#issuecomment-7462126908)
- [PR #48 creation and power-cycle evidence](https://github.com/ConnalM/Plonk-and-Play/pull/48#issuecomment-7488661730)
- [Exact accepted Core build and catalogue regressions](https://github.com/ConnalM/Plonk-and-Play/actions/runs/47837808185)
- [Browser Chromium](https://github.com/ConnalM/Plonk-and-Play/actions/runs/47837808216) and [S4 host contracts](https://github.com/ConnalM/Plonk-and-Play/actions/runs/47837808139)

Archived and unknown Racer rejections have host coverage. Their physical verification and broader hardware qualification remain open. See the [next storage increment](CORE_SD_HISTORY_TRACK_RECORDS_PLAN.md).


## Accepted evidence — 7 December 2026

- [PR #46](https://github.com/ConnalM/Plonk-and-Play/pull/46): SD detection at 4 MHz, CS GPIO10, MOSI GPIO11, SCK GPIO12, MISO GPIO13, 3.3 V bench supply; merged into Core bench baseline.
- [PR #48](https://github.com/ConnalM/Plonk-and-Play/pull/48): merged into Core bench baseline as `f40e0d5dc22b3881ab87380b0d0c9d67d5200a63`. Installed candidate `8896d0afc01957e80cfd134c122fbe2a87067a37`, [build artifact](https://github.com/ConnalM/Plonk-and-Play/actions/runs/47837808185/artifacts/16066983799), 1,257,728 bytes, SHA-256 `3cd401c9bdf73ad271cc75bcfa7d60421dcfac299a6a9c4299500a01c63b865a`; app0-only readback matched, rollback retained.
- Browser draft loss and stale-list defects corrected; creation result shown inline. FAT 8.3 temporary filename corrected to `slot-212.tmp`; committed filenames unchanged. Exact-commit build, host catalogue/authority/history/filename/Browser checks, S4 and Chromium passed.
- [Physical acceptance](https://github.com/ConnalM/Plonk-and-Play/pull/48#issuecomment-7488661730): new Core MAC `14:C1:9F:3A:91:50`, COM12; empty catalogue, built-ins ACTIVE; controlling Browser created Test / ID 3, accepted by Race Control, reconstructed after verified power cycle. Existing Race Director retained.
- Physical archived/unknown selection, absent/corrupt card, interrupted writes, wider recovery and full production qualification are not claimed. Remaining delivery obligations are governed only by the Master Project Plan.
