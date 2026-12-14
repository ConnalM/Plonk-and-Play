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
| Core | 1,321,184 | 112,276 | `858c37e49ee3e76a8395d1988b7da8a7770953b50373844af818b26244d101d0` / `da41ef3aa4115c5351243924497668b6de2933f97cce5165b87b1ecd5f014503` |
| Taster | 927,824 | 48,036 | `cbc6311192babb21d6eab8d8f3526c357dfda308515dc53c268dcab9a08176b9` / `5040b01556321cd6124ceef15c0d2cd9991c0a198dd3d1c74fa74281dc728d27` |

For a separately approved bench witness compare Browser and display across
all three modes, boot with one and multiple Cores, interrupt and restore
the selected AP, and confirm no stale GO, replacement or result mutation.
Verify local recovery binaries, board identity, live tables and slots first.
Retain Core 72fe62a8 and auxiliary F6A415CF rollback identities. No flash
or table change authorised. Source fallback is #75 at 501e649.
