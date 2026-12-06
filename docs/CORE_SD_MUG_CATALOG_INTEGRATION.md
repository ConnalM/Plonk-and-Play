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
   readable directory, and preserve temporary slot files left by other
   consumers of the shared namespace.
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
- No firmware is flashed and no physical saved-profile write/reboot test is
  claimed by this change.

## Required verification

Software:
- Exact-commit independent Core cloud build.
- Existing `mug_catalog_integration_test`,
  `frozen_mug_history_test`, catalogue unit tests and Racer Browser contract.
- Browser V21 regression and existing Core runtime checks.
- Review startup handling for all `MugCatalog::LoadResult` values.

Hardware acceptance, only after the candidate is reviewed and explicitly
approved for installation:
- Confirm startup reports SD owner/store ready and catalogue EMPTY or
  REMEMBERED as appropriate.
- Create one harmless named test Racer through the controlling Browser.
- Confirm it appears in `/racers` and remains after a power cycle.
- Confirm archived/unknown identities remain non-selectable and are reported
  as reconciliation states.
- Verify no regression to the built-in Racer assignments, Browser/AP or
  existing Core NVS configuration.

The read-only SD diagnostic pass proves card initialisation at 4 MHz; it does
not prove this catalogue integration or persistent write/reconstruction path.
