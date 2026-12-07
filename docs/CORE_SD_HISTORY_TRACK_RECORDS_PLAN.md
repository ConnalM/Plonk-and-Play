# Core SD-backed Race History and Track Records

**Status: software implementation submitted for verification. Independent review and physical acceptance remain open.** This phase starts from the physically accepted independent Core bench. It implements the existing [persistent storage design](PP_DESIGN_SPEC.md#persistent-storage-design) and frozen record-eligibility rules. It uses the [saved Racer checkpoint](CORE_SD_MUG_CATALOG_INTEGRATION.md#physical-acceptance-and-recovery) as the recovery reference.

## Composition and implementation order

1. Reuse the existing boot-lifetime `PhysicalSdOwner` and `Esp32SpiSdStore` in the independent Core. Keep the bench at 4 MHz. Use the integrated `PP_PHASE8B_REAL_SD` composition in [main.cpp](../firmware/src/main.cpp) as the reference. Assess the logical readiness of each consumer after the one shared mount.
2. Replace the Core's unavailable History and Track Record adapters with `SlotHistoryStore`, `VersionedHistoryStore` and `VersionedTrackRecordStore`. Route Race Control, Race Engine and Browser through the existing interfaces. Keep small configuration and authority in NVS. Browser operations go through the existing authority and storage interfaces.
3. Integrate the existing `SdActiveDetailStore` and its bounded controller-loop draining where the frozen History transaction requires lap details. At completion, verify and link sealed details before publishing durable History. A failure keeps the authoritative RAM result intact and sets the existing persistence fault. Review timing and retry behaviour before enabling writes.
4. Verify restart reconstruction and fault isolation before accepting a physical write. Review the lazy History metadata and Track Record loaders for absent, corrupt and unreadable media cases. Preserve valid committed copies, expose unavailable or unreadable state, and leave retained entries recoverable through the existing owner-controlled policy. Keep card recovery outside active racing.

Use the existing on-card namespace and record versions. History metadata uses slots 6 and 208, payloads 8–207, Track Records 7 and 209, and the saved Racer catalogue 210–212. Retain the rolling 100-session policy, existing Record Era and PB semantics, and FAT 8.3-compatible staging. Restrict cleanup to established uncommitted transaction files. The saved Racer catalogue, board wiring, race-start capability gate, AP and retained Race Director remain part of the compatibility baseline.

The independent Core reconstructs both logical stores before serving Browser requests. An unreadable metadata copy blocks writes where the newest state cannot be established. A readable older copy stays available. History reports unreadable payloads and continues through the readable entries. Track Record improvements are queued in RAM from eligible laps and committed by the controller loop. A failed commit preserves the last confirmed record values and reports a storage fault. Core active details use the dedicated FAT short-name directory `/pp-p1/ppactive`. The integrated role retains its existing active-detail names.

## Software acceptance

- Run the persistent-storage transaction, production History, reconstruction readiness, active-detail failure/recovery, Track Record A/B, configuration migration and saved-catalogue groups. Extend the existing fixtures for the independent composition where coverage is missing.
- Verify compatible records on restart, newest-valid-copy selection, readable History beyond a damaged entry, interrupted writes, insufficient space, unavailable SD and retention at 100/101. Check that failures preserve the last valid History, details, PB and Track Record state. Verify that boot and fault handling cannot replace a corrupt or unobservable namespace with an apparently empty writable one.
- Compare the Browser's Results, History, Details and record responses with the authoritative stored data. Verify the unchanged handling of simulated, standalone and official races with the existing frozen eligibility matrix and positive host fixtures. The normal race engine and detector gates remain authoritative.
- Build and verify the exact independent Core commit under the pinned SDK, then review any shared changes against the integrated role. Keep browser navigation, race authority and catalogue creation regressions in the acceptance gate.

## Physical gate

After separate owner approval, start with a backed-up, disposable bench card and the verified app-only rollback procedure. Check read-only reconstruction first. Use an authorised official race with the required physical capability for the positive write test. Use existing simulated and standalone paths for negative record checks. Confirm History, linked Details and Track Records before and after a power cycle, verify settings and saved Racers, and record evidence of intact older data. Production hardware qualification and live detector acceptance remain separate.
