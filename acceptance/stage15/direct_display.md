# Direct display engineering checkpoint

[Owner decision](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7696173209)
and [governing document changes in #76](https://github.com/ConnalM/Plonk-and-Play/pull/76)
supersede the protected-store checkpoint for this connection. This note
records implementation evidence only. Archie owns the documentation audit.

Source `362d11bccc9fb0207fa4338938fe38007e4b858b`. Run from repository root.

```sh
g++ -std=c++17 -Wall -Wextra -Werror -Ifirmware/include acceptance/stage15/direct_display_test.cpp -o /tmp/direct-display
/tmp/direct-display
node acceptance/stage15/mixed_history_browser.cjs
cd firmware
pio run -c s5.ini -e s5-core -e s5-taster
```

The engineering Taster scans for the existing Plonk-and-Play AP. It pins
the association to a BSSID, displays up to eight distinct addresses when
a choice is needed and saves six bytes in ordinary Preferences-compatible
NVS (pp-display/core) only after a valid response. A missing remembered
Core waits for that address. Identity is a radio locator without proof of
authenticity. Same-name APs can appear in the list. No customer replacement
flow or command input is included. No changes to the AP, signed updates,
partition layout, Browser authority, results or Input Module.

*(Protocol note superseded for V21 by reviewed `PPD3` extension [#8098506028](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-8098506028); historical `362d11b` `PPD2` build/SHA checkpoint below retained.)* Direct display uses one nonblocking AP listener on engineering TCP port 42754 with a 28-byte big-endian header (`PPD2` `0x50504432` or `PPD3` `0x50504433`, plus three 64-bit values: sequence, boot epoch, link ID; first request starts at sequence one with zero epoch and link). One read-only session is admitted per connection; the display cannot submit commands or write results, and authority-enabled frames (`tasterAllowed`) are rejected. Current engineering payload sizes (`firmware/include/pp/taster_link_display_payload.h` 216–222, `firmware/include/pp/direct_display.h` 33–57, 167–195, 248–331): with `PP_TIMED_STAGE_ENGINEERING` and `PP_DRAG_ENGINEERING` enabled, `PPD2` returns 362 payload bytes and `PPD3` returns 450 payload bytes (+88 bytes for V21 auxiliary screen/cycle configuration and racer names); without specialist flags, `PPD2` returns 322 bytes and `PPD3` returns 410 bytes. The `Server` replies using the peer's requested version (`PPD2` or `PPD3`) and payload size; the `Client` probes `PPD3` first, falls back to `PPD2` on legacy close/rejection with a 10 s reconnect re-probe (`legacyProbeAt`), and preserves the negotiated peer version (`legacyMode = !extended`) across sequential polls on the open connection. Subsequent reads echo the assigned session. Core samples after Browser and diagnostics. A 250 ms transaction deadline, 500 ms freshness limit (`SnapshotAgeUs - rtt`), monotonic `coreTimeUs` check, and interface invalidation bound displayed data; reconnection starts a new session. No cryptographic bootstrap, protected store or provisioning is invoked (retained [14 December owner security supersession](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7696173209)).

Historical `362d11b` Linux loopback passed selection, remembered absence, partial/malformed reply, timeout, competing client, simulated circuit/Loop/Drag, stale clearing, reconnect and command-authority denial (`direct_display_test.cpp` updated in `#84` with `-lcrypto -pthread` also covers `PPD2`-client-to-`PPD3`-server and `PPD3`-client-to-legacy-`PPD2`-server sequential polling). Chromium mixed History, auxiliary rendering, execution fence, socket and S4 composition tests passed. These host tests do not qualify live radio, touch, AP interface filtering, memory under concurrent Browser traffic, STA `WIFI_PS_NONE` normal-build stability, recovery timing or physical boot.

| Role | App bytes | Static RAM bytes | App SHA-256 / ELF SHA-256 |
|---|---:|---:|---|
| Core | 1,321,184 | 112,276 | `858c37e49ee3e76a8395d1988b7da8a7770953b50373844af818b26244d101d0` / `da41ef3aa4115c5351243924497668b6de2933f97cce5165b87b1ecd5f014503` |
| Taster | 927,824 | 48,036 | `cbc6311192babb21d6eab8d8f3526c357dfda308515dc53c268dcab9a08176b9` / `5040b01556321cd6124ceef15c0d2cd9991c0a198dd3d1c74fa74281dc728d27` |

For a separately approved bench witness compare Browser and display across
all three modes, boot with one and multiple Cores, interrupt and restore
the selected AP, and confirm no stale GO, replacement or result mutation.
Verify local recovery binaries, board identity, live tables and slots first.
Retain Core 72fe62a8 and auxiliary F6A415CF rollback identities. No flash
or table change authorised. Source fallback is #75 at 501e649.
