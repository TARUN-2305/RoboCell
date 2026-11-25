# Phase 7 review: *Order No. 1*, nights 1–3 (in progress)

Gate 07 (docs/04) needs:
- the user to accept the grab feel;
- days 1–3 to be playable;
- the economy simulation to be within the pacing targets;
- at least 40 grip and economy tests;
- save round-trip and migration tests;
- a smoke bot that plays day 1;
- all data in DataAssets.

This file tracks the evidence so far. **The gate has not passed** (status table at the end).

## Review shots
Captured with `Tools/shots.ps1 -Game` (D3D11, 1280 × 720, factory map, `-OrderNo1 -Theme=Night`). Every image below was inspected.

| Mark | Observed | Fixes made during review |
|---|---|---|
| [Game_Morning](GATE-07/Game_Morning.png) | Night 1's ritual, held on the order board: Order No. 1 and M.'s lamp note pinned below the painted MERIDIAN / ASSEMBLY lettering. The job-listing card is open ("NIGHT KEEPER WANTED ... Keys are under the lamp. - M."). The ticket reads "ORDER #1, box 1 of 5, Little Lantern Toys". | The first capture printed the card and the ticket in mid-grey (linear colour used as sRGB); ink is now sRGB dark. The grip readout showed "will slip" during the ritual; outside the shift it now reads "Morning" or "Evening". |
| [Game_Night1](GATE-07/Game_Night1.png) | Later in the ritual: the camera has glided to the cell, and the Program 001 ghost reaches in translucent cyan ("PROGRAM 001 playing"). Hopper of blocks, the order box, "Night 1" title, "Space  Start the shift". | Earlier review (prototype): no outer slow zone, light curtain or guard station in Act I (docs/12 §15). |
| [Game_Hover](GATE-07/Game_Hover.png) | The scripted pilot lowering over a green block. The ring under the jaws is green, and the panel reads "Grip 94% secure, centre 100%, angle 98%, tool 95%". | The new hopper layout moved the moment; the mark now uses `-Pilot=115`. |
| [Game_Carry](GATE-07/Game_Carry.png) | A block held between the fingers, carried gently toward the box ("Holding  Space to drop in the box"). | None. |
| [Game_Letter](GATE-07/Game_Letter.png) | The child's letter close up, with M.'s note "The lamp switch sticks. Hit it twice. - M." pinned beside it. | Earlier review: one text per line, a flat pale smudge. The night title covered the smudge, so the close-up now runs with `-NoHud`. |
| [Game_Receipt](GATE-07/Game_Receipt.png) | Night 1's receipt: 5 boxes, 15 of 15 stars, earned +25, arm power -2, tonight +23, coins 15 (pads bought). Below it, the founder's notebook page "On grips". "B  Workbench   Space  Start Night 2". | Ink fixed as above. |
| [Game_Board](GATE-07/Game_Board.png) | Night 3's ritual on the board: Order No. 1 and five notes from M., in arrival order (the lamp, the first box, balls tonight, tea at halfway, the truck tonight). The ticket has balls in it (#12, Kite Street Toys). | The notes first hung in the lettering band, and the painted sign covered their tops; they now sit in the lower band, in front of the paint. The fifth note was cut off, so the ritual camera now frames x 190–440. Note text was enlarged from 1.9 to 2.25 cm. A stale "Shift done" line carried into the morning; each morning now clears the message line. |
| [Game_Dock](GATE-07/Game_Dock.png) | Night 3's evening from the yard (`-NoHud`): the dock door is up, the hall is lit beyond it, and the truck has backed in to the door. | The receipt covered the dock, so this mark hides the HUD. |

## Evidence so far
- **Nights 1–3 (2026-11-25).** `Tools/ci_local.ps1` exited 0 with 32/32 tests (Saved/Automation/ba48f570-1e4d-4a94-adb6-f87a96c23d17).
  - `RoboCell.Core.Game.Day`:
    - the ritual holds the claw still, ends on its own or on Space, and nothing is gripped in it;
    - the shift ends after the night's orders;
    - the receipt counts boxes and stars;
    - the electricity bill is capped and never makes debt;
    - the evening waits for the player;
    - night 2 brings balls into its first order and a fresh hopper;
    - the tea note waits for the third box;
    - the dock opens on night 3, days past the table repeat the last row, and each beat fires once.
  - `RoboCell.Core.Game.Playthrough`: the pilot plays nights 1–3.
    - 18 orders in 490 s with 0 slips, 0 drops and 0 collisions.
    - First coin at 15 s, pads at 40 s, V-jaws on night 2.
    - Receipts: night 1 +25/-2, night 2 +41/-3, night 3 +42/-4.
    - All nine beats fire in story order, and a rerun is bit-identical.
  - `RoboCell.Sim.GameData`: DA_OrderNo1 builds the Core tables and matches `defaultGameData()` field by field. Every beat has text, every page has a title, and every shop has a name. Misordered toys and a missing economy are refused.
  - The game tests hold 125 assertions (113 in OrderNo1Tests.cpp, 12 in GameDataTests.cpp).
  - Smoke now writes the DataAssets (`ROBOCELL_GAME_DATA unchanged toys=4 tools=3 days=3 beats=9`). The world check plays night 1 in the factory through the player's commands, waits out the ritual, stops on the receipt, then starts night 2:
    `ROBOCELL_WORKSHOP_CHECK pass=1 data=1 night1=1 orders=5 earned=25 power=2 coins=15 stars=15 grips=15 slips=0 drops=0 beats=5 notes=2 page=1 cards=1 toys=10 actors=10 matching=10 box=1 letter=1 ghost=2 lamp=1 night2=1 collisions=0`.
  - Unchanged: Classic (2673 ticks), replay (e89705dab8b47f81, 2 matches), Chaos (3/3/3), factory (8/8 zones).
- **Prototype tests (before the day cycle):**
  - `RoboCell.Core.Game.Grip` checks the catalogue, symmetry folding, centre and angle loss, tool fit, pads, transit limits and slip-reason text.
  - `RoboCell.Core.Game.Workshop` checks hopper stocking, determinism, empty grabs, the shop, packing and payout with stars, toy unlocks, rejecting a wrong toy, and the Act I stop zone.
  - `RoboCell.Core.Game.Playthrough`: the scripted pilot packs 6 orders in 149 s with 0 slips, 0 drops and 0 collisions. It earns its first coin at 15 s and buys pads at 41 s (targets: under 60 s and under 4 min), and the result is bit-identical on a second run.
- **World check** (`-OrderNo1 -RoboCellWorkshopCheck`, in smoke): the pilot plays through the same claw commands a player sends:
  `ROBOCELL_WORKSHOP_CHECK pass=1 orders=2 coins=10 grips=5 slips=0 drops=0 toys=10 actors=10 matching=10 box=1 letter=1 ghost=1 collisions=0`.

## Play-test 1 (the user, 2026-11-25)
What the user said, in short:
- "It IS HARD and COZY, right on the mark." They packed two wooden blocks into the box.
- **Balls: "no way."** Each tap moved the claw too far to line one up.
- **Aim:** getting the amount of movement right is "good and hard". The user suggested the scroll wheel could set the movement size, and asked to keep that in mind (BACKLOG). They had not tried Shift (gentle) yet.
- **Camera:** they wanted to orbit the arm for a better view, then found right-drag.

What the numbers showed, and what changed:
- **Ball window.** With the old jaws, a ball only gave an amber grip within **1.2 cm** of its centre: tolerance 8 cm × 0.29, at fit 0.50. A full-speed tap moves the claw about 7 cm, and a Shift tap about 2 cm. Changed to tolerance 12 cm and old-jaw fit 0.58:
  - old jaws: amber within about 3 cm, never green;
  - with pads: amber within about 4 cm;
  - V-jaws: green within about 3 cm.
  Carrying an amber ball still needs Shift. The ball is now harder than a block (whose green window is about 3.4 cm), but fair.
- **Bug: jolt at the end of the automatic lift.** The lift stopped at full acceleration (14 u/s²) the moment it reached carry height. Every amber grip has a transit limit below that, so every amber toy slipped there with "Too fast", even though the player had not moved. The lift now brakes at the gentle rate, with the braking distance planned ahead. It still settles at carry height.
- **Hints.**
  - A wobbly grip now says "Hold Shift to carry it".
  - An off-centre slip adds "hold Shift for fine moves".
- **New checks:** Grip has five ball-window checks. Workshop has five checks on a wobbly ball: it survives the lift without Shift, slips when carried off at full speed, and carries fine with Shift.
- **Pilot playthrough** (it always carries gently): unchanged, 6 orders in 148.9 s with 0 slips and 0 drops.
- **Evidence:** `Tools/ci_local.ps1` exited 0 with 30/30 tests (Saved/Automation/a5d12337-27fb-497e-8f82-d79faeb2f0e9). The workshop check is unchanged: `pass=1 orders=2 coins=10 grips=5 slips=0 drops=0`.
- **Next play:** use Shift for fine aim on balls. Movement size (wheel step or a hold-to-speed-up ramp) waits for that result.

## Play-test 2 (the user, 2026-11-25)
"Yes, Shift is good, works like butter." With play-test 1 ("hard and cozy, right on the mark"), this is recorded as the user accepting the grab feel. The scroll-wheel step idea stays parked in BACKLOG.

## Gate 07 status
| Criterion | Status |
|---|---|
| The user has reviewed and accepted the grab prototype | Accepted in play-tests 1–2 (above) |
| Days 1–3 are playable | Nights 1–3 play in the factory: ritual, shift, receipt, notes, pages, the dock. **The teach pendant (day 3, docs/12 §8, §12) is not built yet** |
| Economy simulation within the pacing targets | First coin 15 s and pads 40 s (targets: 1 min, 4 min); V-jaws on night 2. **The 20-day headless pacing simulation is not built yet** |
| Grip and economy tests (≥ 40) | 125 assertions across 5 tests, all passing |
| Save round-trip and migration tests | **Not built yet** |
| The smoke bot plays day 1 (grab, pack, buy, save, reload) | Grab, pack and buy pass, through to the receipt and night 2. **Save and reload are not built yet** |
| All data lives in DataAssets | Toys, tools, economy, days and story beats are. **The claw's feel tunables (speeds, accelerations, reach) are still Core defaults** |

**The gate has not passed.** Next: the teach pendant, save/load with migration (with naming the badge and the arm), and the pacing simulation.
