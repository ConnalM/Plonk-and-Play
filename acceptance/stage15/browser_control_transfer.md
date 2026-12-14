# Normal Browser control transfer and repeat setup

Stage 15 acceptance evidence for [Archie's Browser assignment](https://github.com/ConnalM/Plonk-and-Play/pull/54#issuecomment-7701998330) under the Master Project Plan §5.1a. The frozen Rally Loop and Drag Sportsman designs and Core eligibility rules remain unchanged.

Run `node acceptance/stage15/engineering_browser_journey.cjs` with Playwright Chromium after embedding the normal page. In each simulated setup, transfer Race Director control away and back without changing the proposal revision. Mode selection must disable and recover without a reload. After Drag results, choose Race Again and change the controller gate from external ARM required to racer required. The retained setup must show the current reason and keep Start disabled. The journey checks the request sequence for unintended commands.

These checks use simulated, nonofficial results. They do not qualify physical sensors or a paired bench. To roll back this isolated candidate, revert its commit including the generated page. Keep the #77 bench package unchanged.

The existing Browser V21 Chromium job also runs this journey on matching pull requests, including edits to the journey itself. The Drag fixture reconstructs an early launch on reconnect. Check that the live run and sealed result both show RED LIGHT and −0.08 s reaction while the sealed elapsed time remains 7.00 s. This tests presentation of controller facts only.

## Racer identity on reconnect

Setup displays the proposed racer. Live and sealed Rally Loop and Drag Sportsman views use the lane 1 entry from the race snapshot. If that identity is unavailable, display a dash. The next proposal cannot identify the racer who made an earlier attempt.

The simulated journey changes the proposal to MUG 2 while MUG 1 is racing and checks MUG 1 after reconnect and finish in both modes. The two-entry engineering_browser_test.cpp host test checks that both sealed controller snapshots supply the original racer in lane 1.
