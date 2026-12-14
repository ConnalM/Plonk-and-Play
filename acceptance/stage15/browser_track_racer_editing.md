# Normal Browser two-lane assignments

[Archie's separate Browser work](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7707751297) follows the Master Project Plan WP7.3 and PP Design Spec installation rules. This extends the B2 read-only Track presentation for the controlling Race Director. It leaves the #77 and #79 bench package unchanged.

- In READY with a synchronised two-lane circuit setup, open Track. Installed lane and observed detector facts remain visible. Choose two distinct healthy, available identities matching their observations. Replacements needing reconciliation stay out of the choices. Selecting a detector does not write. Apply detectors submits both identities and the proposal revision to Race Control. After success or rejection the Browser reads back the controller state. On an unconfirmed response check installed lanes before retrying.
- In Race Setup replace an unavailable racer with an active catalogue entry. Apply requires two different eligible racers. Losing control disables both lane selectors and Apply. The Racers catalogue remains a viewing page.
- No automatic reassignment, new source type, physical activation or change to simulated results. Special-mode mappings stay with the existing controller gates.

Run the Stage 14c Chromium and read-only runtime tests and the Stage 7 Track Setup and Racer selection host contracts. The Chromium fixtures cover draft retention, duplicate prevention, rejected storage, successful readback and loss of control. Host tests use their default detector capacity and an in-memory Store with separate record lengths for Track and racer configuration. Physical verification remains open. Revert this change including the generated page for software rollback. It introduces no storage format change.

## Partial controls and Endurance

If either lane selector or its selection information is absent, Apply stays disabled. Polling, setup refresh and SSE recovery must continue even while the editor is incomplete. The existing Chromium job runs the three Stage 14c runtime scripts for these paths. Chromium also removes a selector and verifies that applying racers in Endurance sends the two MUG IDs with the unchanged zero lap target and duration. Core derives the assignment mask from those IDs.
