# S5 AUX diagnostic-only instrumentation

This opt-in instrumentation is for bench diagnosis only. Define
`PP_S5_DIRECT_DIAGNOSTICS=1` in both the Core and Taster engineering builds;
the default build has no counters or diagnostic output and retains the frozen
protocol, deadlines, reconnect behavior and race behavior.

## Evidence emitted

The Core reports bounded five-second counter summaries for incomplete 28-byte
requests, response-deadline expiry, peer EOF/error, protocol rejection,
session mismatch, projection/sample rejection, Taster-authority denial,
responses queued, and projection rejection categories. The Taster reports
connect/response timeout, send/receive EOF/error, response decode rejection,
responses accepted and stale-recovery escalations. Counters are reset after each report;
there is no per-packet logging.

Projection rejection categories are: bounds, proposal-revision mismatch,
lifecycle mismatch, unterminated label, preference mismatch and final display
validation. A category is recorded only when `projectDisplay()` returns false.

## Scope and removal

Files changed are `firmware/include/pp/direct_display.h`,
`firmware/include/pp/taster_link_display_projection.h`,
`firmware/core/core_runtime_esp32.cpp` and `firmware/src/s5_taster.cpp`.
Removing the `PP_S5_DIRECT_DIAGNOSTICS` define removes the counters and serial
reports; reverting this isolated commit restores the frozen source exactly.
The instrumentation must be reviewed before any diagnostic image is built or
installed. No NVS, SD, network, reset or firmware action is implied by this
document.

## Verification

Run the existing host-only auxiliary/projection tests with and without the
define, plus the socket tests on a POSIX host. Verify the same PASS results and
compare the default binary behavior and size before considering a bench image.
