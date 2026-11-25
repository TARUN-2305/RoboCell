# Phase 7 review: *Order No. 1* grab prototype (in progress)

Gate 07 (docs/04) needs:
- the user to accept the grab feel;
- days 1–3 to be playable;
- the economy simulation to be within the pacing targets;
- at least 40 grip and economy tests;
- save round-trip and migration tests;
- a smoke bot that plays day 1;
- all data in DataAssets.

This file tracks the evidence so far. **The gate has not passed.**

## Review shots
Captured with `Tools/shots.ps1 -Game` (D3D11, 1280 × 720, factory map, `-OrderNo1 -Theme=Night`). Every image below was inspected.

| Mark | Observed | Fixes made during review |
|---|---|---|
| [Game_Night1](GATE-07/Game_Night1.png) | The cell at night: hopper of blocks with a rim, the order box, the Program 001 ghost reaching into empty air in translucent cyan (the HUD says "PROGRAM 001 playing"), order ticket #1 (2 wooden blocks), coins 0, and the "Night 1" line. | The first capture showed the outer slow-zone ring, the light curtain and the guard station. In Act I nobody else is in the hall, so the workshop now starts with only the basic stop zone (docs/12 §15). |
| [Game_Hover](GATE-07/Game_Hover.png) | The scripted pilot lowering over a blue block. The ring under the jaws is green, and the panel reads "Grip 94% secure, centre 100%, angle 97%, tool 95%". | None. |
| [Game_Carry](GATE-07/Game_Carry.png) | A block held between the fingers (they stop at its surface), carried gently toward the box. The panel reads "Holding". | None. |
| [Game_Letter](GATE-07/Game_Letter.png) | The child's letter pinned to the board beside Cell A: "ORDER No. 1 / Dear Meridian, please make me a bear with one blue ear like my old one. I'll come back for it.", then a dash and a smudged name. | The first capture drew the letter as one multi-line text, which overflowed the card with a broken gap. The smudge was a lit sphere that rendered as a dark blob. Now each line is its own text, and the smudge is a flat pale block. |

## Evidence so far
- **Core tests:**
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

## Still open for Gate 07
- **Your hands-on review of the grab feel** (`./Tools/play.ps1 -Game`). That review is what decides Gate 07.
- Day cycle (days 1–3), the teach pendant front end, and save/load with migration.
- Catalogue and economy in generated DataAssets. The headless 20-day pacing simulation.
- More grip/economy tests, toward the docs/12 bar of 40 or more (Gate 07).
