# Direct display engineering checkpoint

[Owner decision](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7696173209)
and [governing document changes in #76](https://github.com/ConnalM/Plonk-and-Play/pull/76)
supersede the protected-store checkpoint for this connection. This note
records implementation evidence only. Archie owns the documentation audit.

Source `846d75321dec5f710b31831a6cc09b1bd330dd9f`. Run from repository root.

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

PPD2 uses one nonblocking AP listener on engineering TCP port 42754.
One admitted client requests full schema 2 snapshots, starting at sequence
one with zero epoch and link. The 28-byte big-endian header contains PPD2
and three 64-bit values (sequence, boot epoch, link). Responses return the
header with the assigned session followed by 362 bytes. Subsequent reads
echo the session. Core samples after Browser and diagnostics. The display
cannot submit commands or write results. Authority-enabled frames are
rejected. A 250 ms transaction deadline, 500 ms freshness limit and
interface invalidation bound displayed data. Reconnection starts over.
No cryptographic bootstrap, protected store or provisioning is invoked.

Linux loopback passed selection, remembered absence, partial/malformed
reply, timeout, competing client, simulated circuit/Loop/Drag, stale
clearing, reconnect and command-authority denial. Chromium mixed History,
auxiliary rendering, execution fence, socket and S4 composition tests passed.
These tests do not qualify live radio, touch, AP interface filtering,
memory under concurrent Browser traffic, recovery timing or physical boot.

| Role | App bytes | Static RAM bytes | App SHA-256 / ELF SHA-256 |
|---|---:|---:|---|
| Core | 1,321,184 | 112,276 | `2984e179aaa6d1f12fbaffef5e3895c63d1936917f38f37df17df38ab1118b33` / `c67f5834fa0c1c1ab6eb25d1e76064dba7f923d806d75604c08bdde2f6cc5b08` |
| Taster | 927,888 | 48,036 | `cea18b7bbb471df2ab78b699fa51bb0e2ff0b7b1082aaf2f5cf706366a34e77e` / `7ff20de036def5c940b7533dca32cee4e44feda361312bd9de261683dda175a0` |

## Signal expiry and acceptance scope

[Review follow-up](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7698709675).
Direct Client views now clear Go, green, red lamp count and Drag green
on stale time, missing deadlines or arrival at the conservative upper
clock bound. Host TCP regression covers the last valid microsecond,
expiry, a later view, clock reversal and stale data with an unexpired phase.
The previous Browser witness above remains historical evidence.

S3c now runs the direct regression. Historical handshake, vault, first-use
and dedicated TLS tests remain available by manual workflow dispatch only.
Mixed socket, framing, lifecycle, discovery, role isolation and authority
coverage remains active. S4 requires the listener and locator in their
respective roles. Signed updates, official result integrity and physical
qualification keep their existing acceptance requirements.

## Paired bench checklist for separate approval

1. Stop until local recovery files match these SHA-256 values and live board
   identities, readbacks, existing tables and active slots are verified.
   Core recovery is `72fe62a8a5528148e561f8757c8a41a31faa0b010fbafec9828b0ac88a9103c7`.
   Auxiliary recovery is `F6A415CF20AE943095491D8AD7DDCB460E228B05CD74B52505C1744F35C1040A`.
   No rollback files are supplied here. Preserve both existing tables,
   bootloaders, settings and OTA data. Both apps fit 0x640000 slots.
   Compare candidate hashes above. Isolate owner media. No installation
   authority is granted by this package.
2. Check one-Core automatic discovery, touchscreen choice between two
   Cores, saved selection across restart, absence without substitution,
   radio loss during countdown and GO, reconnect with a fresh session
   and rejection of a second display. Confirm no stale GO or lamps.
3. Keep Browser Director and spectator HTTP/SSE sessions active. Compare
   Circuit lap counts, Rally Loop splits and Drag staging/reaction/ET with
   Core. Check pause, finish and history during reconnect. Confirm no
   display control, unexpected disconnect, watchdog reset or stale replay.
   Record heap, stack and socket margins. Simulated inputs remain
   nonofficial and must never create official results or records.
4. On mismatch stop and retain evidence. Separately authorised recovery
   requires the corresponding verified application and slot, full readback
   and prior boot checks. Source fallback is #75 at 501e649.
