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
| [Game_Morning](GATE-07/Game_Morning.png) | Night 1's ritual, held on the order board under its clip light: Order No. 1 and M.'s lamp note below the MERIDIAN / ASSEMBLY lettering, the job-listing card open ("NIGHT KEEPER WANTED ... Keys are under the lamp. - M."). The ticket reads "ORDER #1, box 1 of 5, Little Lantern Toys". | Earlier review: card and ticket ink in sRGB; "Morning"/"Evening" replace the grip readout outside the shift. Play-test 3: the board is lit by its own clip light on the lamp switch. |
| [Game_Night1](GATE-07/Game_Night1.png) | Later in the ritual, from the new home view at the side of the cell (W moves away from it): the box on the left, the hopper on the right, the arm between them; one warm pool of lamp light on the walnut bench, the hall dark blue around it. The Program 001 ghost reaches in translucent cyan; the hopper holds blocks on its grid, the order box sits empty. "Night 1", "Space  Start the shift". | Play-test 3: relit; the operator figure and zone rings are gone. Play-test 4: home view yaw 180 (was -125) so it lines up with W; a view along the other axis (yaw -90) put the arm between the camera and the hopper. |
| [Game_Hover](GATE-07/Game_Hover.png) | The scripted pilot from the side home view, open jaws straddling a red block in the hopper grid, the arm clear of the toys. W, A, S and D are written on the bench around the claw; the panel reads "Grip 94% secure, centre 100%, angle 99%, tool 95%". | Play-test 3: second fill. Play-test 4: side home view and bench compass. |
| [Game_Carry](GATE-07/Game_Carry.png) | A block held square between the fingers on its way to the box. The drop guide is amber (not over the box yet): a plumb line to an outline on the bench, and "Holding  move it over the box". W, A, S and D are written on the bench around the claw. | Play-test 3: squared-up grip. Play-test 4: drop guide and bench compass. |
| [Game_Drop](GATE-07/Game_Drop.png) | The same carry a moment later, right over the box: the box rim and the plumb line are green, and the panel reads "Over the box  Space to drop" in green. | New in play-test 4 (`-Pilot=420`; at 470 the block was already in). |
| [Game_Letter](GATE-07/Game_Letter.png) | The child's letter close up in navy ink, with M.'s note "The lamp switch sticks. Hit it twice. - M." pinned beside it. | Earlier review: `-NoHud`. Play-test 3: lit by the board light; the ink is now passed to the text material as linear colour (it printed pale lavender once lit). |
| [Game_Receipt](GATE-07/Game_Receipt.png) | Night 1's receipt over the lit bench: 5 boxes, 15 of 15 stars, earned +24, arm power -2, tonight +22, coins 14 (pads bought). Below it, the founder's notebook page "On grips". | Ink fixed earlier. |
| [Game_Board](GATE-07/Game_Board.png) | Night 3's ritual on the board: Order No. 1 and five notes from M., in arrival order, readable in dark ink under the clip light. The ticket asks for balls (#12, Button & Bow). | Earlier review: the notes' band, size and framing; the stale message line. Play-test 3: the board went dark with the hall lights down, so it has its own light; the light was lowered so its brightest spot falls on the notes, not the lettering. |
| [Game_Dock](GATE-07/Game_Dock.png) | Night 3 at 19:05 from the yard (`-NoHud`): the lorry backed up to the dock, the door up in its header, the box folder and the belts inside; the site fence and lamp posts behind. Stage 3: it comes every evening at 19:00 (was: the evening, from night 3). | Retaken for stage 3. |
| [Game_Walk](GATE-07/Game_Walk.png) | Play-test 5: the keeper on foot in the hall, seen from behind, walking toward the lit cell. The controls desk glows at the cell's corner (screen and stack light), with CONTROLS and BOARD labels over the desk and the order board. | New. |
| [Game_Desk](GATE-07/Game_Desk.png) | The keeper on the desk's mat: "E  Use the controls (start the shift)" sits above the message line. | First take: the keeper stood 2 m away (no prompt), and the prompt covered the message line. |
| [Game_Console](GATE-07/Game_Console.png) | The desk close up while the pilot carries a block: the grip button lit green, the stack light green, the joystick knob, the e-stop, and the screen reading NIGHT 1 / SHIFT, ORDER #1, Little Lantern Toys, box 1 of 5, Wooden block 0 / 2, HOLDING Wooden block. | First take: the screen was a blank teal panel, and the keeper hid the desk; the long status line clipped. |
| [Game_Outside](GATE-07/Game_Outside.png) | Outside the staff door at night: grass, the door standing open on the lit hall, the desk's label visible through the doorway. | First takes: the door light hung 50 cm from the wall and burnt the cladding white; lamps lowered to about a lux and the door light moved out (the factory script had kept the old position: it reused the light without moving it). |
| [Game_Clock](GATE-07/Game_Clock.png) | Stage 2: the keeper looking up at the hall clock on the north wall, its hands at half past six; the HUD reads "Night 1  18:30" and "Shift 20:00 - 04:00  target 5 boxes". | New. |
| [Game_Noon](GATE-07/Game_Noon.png) | The Game_Walk view at 13:00 (`-SkyAt=13`): sunlight through the skylights lays bright bands across the floor, the hall in the Day theme's light, the clock visible on the north wall. | New. |
| [Game_Dusk](GATE-07/Game_Dusk.png) | Outside the staff door at 17:48 looking west: a low warm sun over the fence, the sky orange at the horizon and dusky above, lamp posts along the boundary. | First take faced the wall at 18:18 and showed no sky. |
| [Game_Cot](GATE-07/Game_Cot.png) | The cot by the west wall (red blanket, pillow, locker, a small lamp): "E  Rest (after the shift)" before the shift. The warm pool on the wall is the keeper's lantern. | First take: the boom camera hit a rack and sat on the keeper's back; the cot lamp was dimmed (0.4 cd, 42 cm from the wall). |
| [Game_Lorry](GATE-07/Game_Lorry.png) | Stage 3: the lorry coming in through the east gate at 18:46, headlights on, the keeper watching from the yard; the ticket says the lorry brings tonight's orders at 19:00. | New. |
| [Game_Post](GATE-07/Game_Post.png) | The post terminal by the dock at 19:03: its screen reads "6 NEW LETTERS", the HUD ticket says where the orders are. | First take: the keeper hid the screen; the camera now looks down over the keeper. |
| [Game_Mail](GATE-07/Game_Mail.png) | An order letter open at the terminal (2 of 6, "ORDER #1" from Little Lantern Toys, two wooden blocks): "On tonight's list: box 1 of 5". | New. |
| [Game_Belt](GATE-07/Game_Belt.png) | The packing line at 19:22 (the shift started early once the post was read): order #1 packed, its taped box riding the outfeed belt, empties waiting on the infeed belt, the belts through the cell fence's gap. | New. |
| [Game_LineEast](GATE-07/Game_LineEast.png) | Stage 4: line 1 working through night 1's shift, woken by its first box: blocks raw, painted and stamped along the belt, four arms, its stack light green. | New. |
| [Game_LineWest](GATE-07/Game_LineWest.png) | Line 2 by Cell 02 making balls (`-LinesRun` wakes every line for review). | New. |
| [Game_Stacker](GATE-07/Game_Stacker.png) | Line 3, the stacker in the south bay: cartons through the wall's strip curtain, the big arm, the pallet stack (`-LinesRun`). | New. |
| [Game_Country](GATE-07/Game_Country.png) | North past the fence at dusk: clumps of trees, the farm with a lit window, the water tower. | New. |
| [Game_Village](GATE-07/Game_Village.png) | West past the fence at 21:00: the village's lit windows. | New. |
| [Game_Bridge](GATE-07/Game_Bridge.png) | East through the gate at 17:36: the road under the railway bridge, the poles and wires, the town's blocks. | New. |
| [Game_Fields](GATE-07/Game_Fields.png) | North at noon: trees, the barn and silo, hills. | New. |
| [Game_Pendant](GATE-07/Game_Pendant.png) | Night 3, the teach pendant playing a carry the pilot taught (`-PilotTeach`): the panel reads "TEACH PENDANT  Moth / Playing  waypoint 3 of 3 / Enter Stop (or take the stick)"; on the bench "1 2" over the box (1 green: jaws closed, 2 amber: let go) joined to "3" over the hopper, faint plumb lines to the bench. The badge "Robin" in the title panel. | First take: waypoints 1 and 2 share a spot and "2" hid "1"; the labels floated high above the bench with nothing tying them down. |
| [Game_Badge](GATE-07/Game_Badge.png) | Night 1 after the listing card: the badge card, "Robin" typed with a caret, "Esc  Keep "Keeper"", the help bar for typing. | First take: the question ran past the card's edge; now two lines. |
| [Game_ArmName](GATE-07/Game_ArmName.png) | Night 3 at 19:00: "THE ARM'S NAME / M. called the arm Moth. / What will you call it?" with Moth offered; the empty pendant panel behind it ("No waypoints yet"). | Retaken with the two-line card. |
| [Game_Receipt3](GATE-07/Game_Receipt3.png) | Night 3's receipt: 7 boxes, 21 of 21 stars, +42, arm power -4, coins 60, "Robin and Moth" by the title, the notebook page "On rhythm"; the pendant panel shows the 3-waypoint program kept for the next shift. | New. |
| [Game_Top](GATE-07/Game_Top.png) | The overhead view mid-carry with nothing over the bench: the crane is parked. The claw panel fits "Holding  move it over the box". | Play-test 5: crane parked, ortho planes fixed, panel widened. |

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

## Play-test 3 (the user, 2026-11-25)
What the user said:
- "Lighting is very bad and heavily saturated, feels so bright."
- "Collisions are not respected to any amount." Their screenshots: the claw sunk into a cluster of blocks, jaws through a held block, two blocks in one place in the box, a ball under a block in the hopper.
- "Don't use a white table, use something that absorbs some colour."
- One screenshot showed "SAFETY STOP: operator inside the safety zone", red zone rings, and an on-screen engine warning about competing directional lights.

What was wrong:
- **The work lamp never lit the bench.** `SpawnActor` composed the -90 pitch with the spotlight's own downward root rotation, so it pointed at the roof. The glare came from the hall practical 2 m over the cell: 91 cd at night, about 23 lux on the bench, against about 4 lux in the Day theme. On the light grey-blue bench top (139, 157, 159) that burnt the colours out.
- **The claw froze** because the Classic keys still worked in claw mode: I/J/K/L walk the operator, O patrols, Z toggles the zone. The operator walked into the stop zone and the safety stop held the claw.
- **Nothing was solid.** The claw moved through toys and the box; released toys landed at the box floor whatever was below; the hopper placed toys 19 cm apart regardless of their size or turn.

What changed:
- **Light (Order No. 1, Night):**
  - The bench is dark walnut (84, 62, 46).
  - The work lamp is aimed down at 75 cd (about 4 lux on the bench, the Day theme's level). It is set Movable before it is aimed.
  - The practical over the cell is off; the other hall practicals run at 0.35×.
  - Two shadowless cool fills (the theme fill at 8×, and its mirror from the other side), so toy sides are not black.
  - A clip light over the order board on the lamp's switch, so the letter and notes read during the ritual. Ink on the letter and notes is now linear colour.
  - The sun outranks the fill for forward shading (no more on-screen warning).
  - Tuning flags for shots: `-LampCd=`, `-HallGlow=`, `-FillScale=`, and `Tools/shots.ps1 -Extra`.
- **Keys:** claw mode now swallows every key except the camera, zoom and the Lab overlay. Nobody patrols in Act I; the operator figure and the zone rings are hidden in the game. The stop zone itself still works (the Workshop test still walks someone in).
- **Contacts (Core, `game/Contact.h`):**
  - Footprints are boxes or discs in the table plane over a height range: each toy (new `half_length` in the toy data), the table, the box floor and its four walls, and the claw (two fingers, the palm bar, the wrist link, and the held toy).
  - The claw slides along whatever blocks it sideways and comes to rest on whatever is below it. Something it already overlaps never blocks it, so it cannot get stuck.
  - In claw mode the fingers open 2.5–12.5 cm either side (2.5–9 cm in Classic), so open jaws straddle a block with 4 cm to spare along the jaw axis. Lowered off-centre, a finger rests on top of the toy, and Grip says "The jaws are sitting on top of a toy"; the panel says "Jaws on top of a toy: lift and line up".
  - Closing jaws square the toy up and centre it between the fingers; the grip keeps the quality it was rated at.
  - A released toy falls inside the walls if it fell in, outside them if it straddled one, slides up to 6 cm off the edge of another toy, or stacks squarely on top. A toy whose support is taken away falls.
  - The hopper is a jittered 3 × 5 grid; a cell is free when its toy keeps 2.5 cm clear of every resting toy. Toys not on the order go to a free spot beside the box.
- **Pilot:** it routes round the arm's base (it had pinned itself against the reach limit when a corner drop put the base in its path) and sets toys in free corners of the box.
- **New test `RoboCell.Core.Game.Contact`:** the hopper has no overlaps; off-centre jaws rest on a block and grab nothing; centred jaws straddle it to the lowest height; dragged sideways a finger stops at the block; a twisted, off-centre block is squared up and centred; a held block stops on the box wall; dropped toys slide off or stack; an unsupported toy falls; and a whole night of the pilot has no step with a toy inside another or the claw inside anything.
- **Numbers:** the pilot plays nights 1–3 in 505.7 s (was 490.5): 18 orders, 0 slips, 0 drops, first coin 15.6 s, pads 42.1 s, V-jaws on night 2. Night 1 takes 126.1 s. The smoke world check: `ROBOCELL_WORKSHOP_CHECK pass=1 ... earned=24 power=2 coins=14 ... slips=0 drops=0 ... collisions=0`.
- **Evidence:** `Tools/ci_local.ps1` exited 0 with 33/33 tests (Saved/Automation/b9c8cc71-4125-4420-8910-856f3246f5c3). Replay (e89705dab8b47f81), Chaos (3/3/3) and factory checks are unchanged. All eight review shots were re-taken and inspected (table above).

## Play-test 4 (the user, 2026-11-25)
What the user said:
- They did not understand which way W, A, S and D move the claw. Asked whether to fix the keys to the camera, to the arm, or to the bench, they chose the bench: "better and constant".
- Orbiting with right-drag was far too slow: "to rotate a little amount I have to pull a lot". They asked for x, y camera motion as well as the orbit around the arm.
- Over the box they could not tell whether they were directly above it without turning the camera.

What changed:
- **W/A/S/D and the left stick are fixed to the bench:** W moves along UE +X, D along +Y (toward the hopper). The home view looks along +X from the side of the cell, with the box on the left and the hopper on the right. W, A, S and D are drawn on the bench around the claw during the shift, so the directions read from any camera angle.
- **Camera:** drags are measured in screen pixels: 0.35° a pixel to orbit (a 100-pixel drag turns 35°). Middle-drag or Ctrl + right-drag pans the view over the bench (clamped to the hall around the cell). Home returns to the home view.
- **Drop guide:** while a toy is held, a plumb line runs from it to where it would land (Core `landingSpot`, the same rule a release uses), with its outline there. Over the box, the guide and the box rim turn green and the panel says "Over the box  Space to drop"; elsewhere it is amber, "Holding  move it over the box". The "over the box" rule now lives in one Core function (`overOrderBox`) used by both the release and the guide.
- **Tests:** two more Contact checks (the guide lands a held block on the box floor over the box, on the bench away from it).
- **Evidence:** `Tools/ci_local.ps1` exited 0 with 33/33 tests (Saved/Automation/fabab843-2f3b-475f-9f53-8f8c51988fa8). Game_Night1, Game_Hover, Game_Carry and the new Game_Drop were re-taken and inspected (table above). Orbit speed and panning need a mouse and were not checked in a shot; they are for the next play-test.

## Play-test 5 (the user, 2026-11-26)
What the user said:
- "From the top view the moving pane obstructs view regularly, was this intentional"
- "I can't like walk around freely". They want the controls desk ("just a cuboid on a cuboid") to be where they take
  over: "the player me controls the move, the character acts there". Otherwise the keeper walks freely.
- A clock with shift hours and targets, free time to roam, a 20-minute day and night ("like Minecraft"), sleeping at
  night; a lorry each evening that brings mail (read at a terminal, it becomes tasks) and leaves with the boxes;
  conveyors to the bench; fake arm lines; sky and scenery; a boundary only the lorry crosses; a better character.
- "Are the things words letters are also rendered along with the scene because they are heavy blurry"
- After the first build: the controls desk was still the old pendant.

What changed (stage 1 of 4; the clock, the lorry and the scenery are stages 2–4, docs/12 §23):
- **The crane** was the obstruction: its bridge swept over the cell. It is parked against the north wall until zone F
  (day 6), and the overhead camera sits below it with fixed ortho planes.
- **Text:** the HUD drew the engine's small bitmap font scaled up to 2.2×. It now draws Roboto at its real pixel size,
  scaled to the window. Board notes open on a card (E at the board).
- **The keeper:** a third-person UE5 mannequin (khaki overalls, a shoulder lantern) that walks, runs and jumps. Solid
  props are hidden collision copies on their own actor (752 instances), so the arm's registry and the navmesh are
  unchanged.
- **The controls desk** replaces the pendant: cabinet, sloped panel (joystick, grip button, keys, e-stop), screen hood,
  stack light. E takes the controls; Tab or Esc steps away. The joystick leans with the claw stick and twists with the
  jaws, the grip button lights while a toy is held, the stack light is green in the shift and amber outside it, and the
  screen (a Slate panel in a world-space widget) shows the night, the order, what it needs and what the claw is doing.
- **The site:** a staff door in the south wall, grass, lamp posts, yard and door lights, a fence round the site with the
  lorry's gate (an invisible wall for the keeper).
- **HUD:** the CONTROLS and BOARD labels hide when something stands between you and them; the claw panel is 272 wide;
  the E prompt moves above the message line while one shows.
- **New smoke check `-RoboCellKeeperCheck`:** the keeper walks into the south wall (stops at y −1351), out of the
  staff door (y −1958), into the fence (−2642) and the gate (x 3992), into the bench (−263) and the desk (y −283);
  then it uses the desk (the view goes to the bench camera) and steps away (back to the keeper).
- **Evidence:** `Tools/ci_local.ps1` exited 0 with 33/33 tests (Saved/Automation/55695334-4c79-4142-82a7-819c97b15e07);
  `ROBOCELL_KEEPER_CHECK pass=1 body=1 solids=752 ... reach=1 desk_view=1 walk_view=1`. Replay, Chaos, factory and
  workshop checks are unchanged. Walking, the mouse look and the desk's joystick feel need the next play-test.

### Stage 2: the clock (2026-11-26)
The user chose a night shift and a receipt on time whatever was packed.
- **Core:** `DayCycle::minutes` since waking and `ClockPlan` in the game data (economy asset: 20 real minutes a day, wake
  18:30, shift 20:00-04:00, sun 06:00-18:00), stepped in `workshopStep` and hashed. The shift starts by itself at 20:00
  (the ritual no longer starts it); at 04:00 it ends with the receipt ("The shift is over: 3 of 5 boxes"); staying up
  rolls into the next night at 18:30; NextPhase in the evening is sleeping.
- **Sleep:** the cot by the west wall; E there after the shift fades out, sleeps to 18:30 and wakes the keeper beside
  it; before or during the shift it says when. An invisible blocker stands round the cot: the walking capsule rode up
  over its 34 cm frame.
- **Sky:** `ARoboCellSky` (sun by the clock, moon at the tuned night angle, fills and fog blended by daylight); the
  Night theme's fog is dark navy (the default pale blue glowed like a lit sky).
- **Time on show:** the HUD (top-left, and the shift's hours under the ticket), the desk screen, the hall clock.
- **Tests:** `RoboCell.Core.Game.Day` checks the 20-minute day, waking at 18:30, the shift waiting until 20:00 and
  starting by itself, the 04:00 receipt with nothing packed, rolling into night 2 when staying up, and waking at 18:30
  after sleeping. `RoboCell.Sim.GameData` checks the clock against Core. The keeper check walks into the cot (stops at
  x -1860 on the floor) and finds the cot refusing sleep before the shift.
- **Evidence:** `Tools/ci_local.ps1` exited 0 with 33/33 tests (Saved/Automation/24889356-dd9b-4661-aaa5-6e7263a4cf48);
  `ROBOCELL_WORKSHOP_CHECK pass=1 ... steps=12066` (the check now waits for 20:00), `ROBOCELL_KEEPER_CHECK pass=1 ...
  cot=-1860 cot_z=-123 ... rest=1`. After CI, data only (validator 0 findings and factory rebuilt): the night fog colour,
  the cot lamp, and the Game_Dusk and Game_Cot framing. All 18 GATE-07 shots taken; the four new ones and Game_Night1
  and Game_Dock inspected.

### Stage 3: the lorry and the mail (2026-11-26)
- **Core:** tonight's orders are written at waking (`Workshop::tonight`) and come in the post (`Workshop::post`, letters
  for each order and for M.'s DayStart notes). `ClockPlan::lorry` (19:00) brings the mail; `lorryWait` (20 minutes) later
  the lorry takes `dockBoxes` (each packed order adds one). `readLetter` turns a letter into a task or a pinned note;
  `startShift` (the desk's Space, `ECellAction::NextPhase`) needs the post in and read; `skipRitual` and the 20:00 start
  open whatever is unread. `ECellAction::ReadMail` carries reading through the replay; the post, tonight's orders and
  the dock are hashed. The pilot waits for the lorry and reads one letter a step.
- **Presentation (`ARoboCellDock`):** the lorry's path from the clock (road, gate, a forward turn, a reverse turn to the
  door), the gate leaf and the two-panel dock door; boxes on the belts (a taped box rides out, an empty is pushed in, full
  boxes queue at the dock and go into the lorry one by one); the post terminal's screen. The lorry, the door panels and
  the gate are solid for the keeper and move with their movers.
- **Layout:** the belts, legs, a box folder and the post terminal; the cell fence's east side gap; the gate leaf; a road
  beyond the gate (two skyline blocks moved off it); the lorry rebuilt around its centre; the dock door in two panels
  that close to the floor (the old panel stopped 2.3 m short). Validator: 0 findings.
- **Tests:** `RoboCell.Core.Game.Day` checks the post (a note and one letter per order, nothing before 19:00, the
  mail at 19:00, the desk refusing until it is read, reading pins the note and changes the hash, the box at the dock,
  the lorry leaving with it, 20:00 opening unread mail). `RoboCell.Core.Game.Playthrough` counts the first coin from the
  shift's start (the night opens with the lorry). New `RoboCell.Sim.LorryPath`: no jumps, the gate open whenever the
  lorry crosses the fence line, the door up whenever it is near, never into the wall (it caught the door closing on the
  lorry's rear). The workshop check now also checks the night's letters, the five boxes at the dock and on the belt, and
  night 2's lorry taking them; the keeper check walks into the belt and up to the post terminal.
- **Evidence:** `Tools/ci_local.ps1` exited 0 with 34/34 tests (Saved/Automation/52c0016b-85d8-4ce1-b5a1-07886645ab34); `ROBOCELL_WORKSHOP_CHECK pass=1 ... letters=6 dock=5 cartons=5 lorry=1 night2=1 shipped=5`; `ROBOCELL_KEEPER_CHECK pass=1 ... bench=-263 ... belt=-209 post=1728 ... mail=1`; replay hash unchanged (e89705dab8b47f81), Chaos 3/3/3, factory check 1616 instances; validator 1776 props, 0 findings. Found on the way: collision copies of moving props were made before the exterior sublevel had built its movers, so they stayed at the rest pose (the lorry's, authored about its centre, sat under the bench); movers are now made on first use. After CI, the ticket's lorry line was shortened and the Game_Post framing changed; Game_Lorry, Game_Post, Game_Mail, Game_Belt and Game_Dock taken and inspected.

### Stage 4: the rest of the factory (2026-11-26)
- **Layout:** three arm lines (`factory_layout.py` `arm_lines`: belts, plinths and pedestals, bins, paint drums, a
  strip-curtain hatch in the south wall, a pallet and a stack of empties, control cabinets with stack lights and
  "LINE n" plates, task lamps hung from the roof trusses); the drums moved to the dock and the loose pallets to the
  stacker. The countryside (`countryside`): land, fields, hedges, 81 trees in clumps, ten houses, lane lamps, a barn,
  a silo, a water tower, poles and wires, a railway embankment and bridge, the road on to the horizon, hills. Props
  named `out_*` go to the Exterior sublevel and are not collision copies for the keeper. Validator: 0 findings.
- **Presentation (`ARoboCellLines`):** the arms (two-link IK, elbow up, moving round their axis so swings are arcs),
  toys on indexing belts (a toy's colour comes from the cycle that made it), the stacker's pallet, the lamps' point
  lights and the stack lights. A sleeping line is dark and folded; awake it unfolds, its lamps stutter on, it runs
  through the shift and finishes its cycle when the shift ends. `-LinesRun` wakes and runs every line for review shots.
- **Data:** `note_first_coin` (new text) wakes `line_east`; new notes `note_west_line` (night 2, first box) and
  `note_stacker` (night 3, first box) wake the others. Core mirrors them; the toast names the line.
- **Tests:** `RoboCell.Core.Game.Day` checks each line wakes on its night's first box and not before;
  `RoboCell.Core.Game.Playthrough` expects the two new notes in story order. New `RoboCell.Sim.ArmLines`: every arm reaches
  its whole cycle and its folded pose, no jumps (it caught the unloader's 0.8 s swing back, 5 m/s at the tip), each cycle
  ends where the next begins, the jaws never go into a toy or the belt, neighbours keep 40 cm apart, toys are put down and
  lifted where the belt has them, and the stacker's twelve cartons sit in twelve places on its pallet. The workshop
  check now also checks eight arms, one line awake after night 1 and its two lamps lit.
- **Evidence:** `Tools/ci_local.ps1` exited 0: 35 tests, 34 succeeded and 1 succeeded with a warning (an engine HTTP connectivity ping timing out during `RoboCell.Core.Game.Playthrough`, unrelated), 0 failed (Saved/Automation/fcc2bd67-af92-4d32-a2e1-8844c747a729); `ROBOCELL_WORKSHOP_CHECK pass=1 ... arms=8 awake=1 line_lamps=2 ... night2=1 shipped=5`; `ROBOCELL_KEEPER_CHECK pass=1` (unchanged legs); `ROBOCELL_FACTORY_CHECK pass=1 instances=2405`; replay hash unchanged (e89705dab8b47f81), Chaos 3/3/3; validator 2565 props, 0 findings. Game_LineEast, Game_LineWest, Game_Stacker, Game_Country, Game_Village, Game_Bridge and Game_Fields taken and inspected (the first countryside shots showed a wall of trees; thinned into clumps and retaken).

### Save and load (2026-11-27)
- **Core (`game/Save.h`):** `saveGame` writes the keeper's progress as JSON: the career (night, coins, upgrades, the
  tool, boxes made and shipped, M.'s notes by id) and the night as it stands (phase, clock, tonight's orders, the post,
  the dock, the receipt so far, the dice). Toys are not saved: `loadGame` stocks a fresh hopper and the box on the bench
  starts again empty. Beats and toys are saved by id; ones the game no longer has are skipped, and beats from nights
  already lived that the save never saw (new content) fire quietly. Version 1 is the shape of a save from before the
  lorry and the clock (commit 420c22a): it resumes at the next night's waking with its boxes shipped. A save that is
  not JSON, not Order No. 1's, from a newer game or missing a field is refused and the game is left as it was.
- **The game:** `ECellAction::LoadProgress` carries the save's text, so a replay loads the same save. A real game
  (`-OrderNo1` without check, shot or pilot flags) loads `Saved/SaveGames/OrderNo1.json` at start and saves whenever
  progress changes (a box, a letter, a new phase or night, half an hour on the clock) and when the world ends, through a
  temporary file with the old save kept as `.bak`. `-NewGame` keeps the old save as `.previous.json`; an unreadable one
  is kept as `.unreadable.json`. A loaded night does not replay its ritual or re-show its cards and notes; the dock
  rebuilds its belts.
- **Found on the way:** after the night's last box, the full order on the bench was paid again every step of the
  evening (245 boxes in four seconds in the test). Only the shift packs orders now. And the game module's sources clash
  when compiled as unity blobs (file-local `Cube`, `Turn`, `InY`...); adaptive unity had hidden it until the commit, so
  unity builds are off for `RoboCell`.
- **Evidence:** `Tools/ci_local.ps1` exited 0 with 36/36 tests (Saved/Automation/2919d59d-0689-46f6-831c-f6a8f7a50ebf), including `RoboCell.Core.Game.Save`; `ROBOCELL_WORKSHOP_CHECK pass=1 ... pads=1 save=1 reload=1 night2=1 shipped=5`; keeper, factory, replay (hash e89705dab8b47f81 unchanged) and Chaos checks pass; validator 0 findings. In a real game (`-SaveSlot=Probe`), a night 1 evening save loaded (`ROBOCELL_SAVE loaded ... night=1`) and was rewritten as the clock ran, with a `.bak`; a file of plain text was kept as `Probe.unreadable.json` and a new game started and saved.

### The teach pendant, names, the claw in data and the pacing simulation (2026-12-09)
- **The teach pendant (`game/Pendant.h`, docs/12 §8, §12):** from night 3 (M.'s note "The teach pendant is in the desk
  drawer", world change `pendant`) the keeper marks waypoints at the desk: where the tool tip is, the jaws' turn and
  whether they are closed (a held toy counts as closed even though the fingers stop more than half open). Enter plays
  the program during the shift: the claw drives to each waypoint with its own limits and opens or closes the jaws where
  they were recorded, so a program can carry a held toy to the box and let go. Any stick, jaw-turn or grip input, the
  end of the shift, or a waypoint it cannot get closer to for 2.5 s stops it. From night 4 (M.'s `note_loops`) it loops
  1-9 times at 25-100%; 25% moves with Shift's limits. Twelve waypoints at most. One `ECellAction::Pendant` carries
  every pendant command, so replays and saves cover it; the HUD shows the program and numbers its waypoints on the bench.
- **Names (docs/12 §21):** the badge after night 1's listing card and the arm when the pendant comes (M. called it
  Moth), typed on a card (`InputKey`), 1-16 letters, digits, spaces and - ' . (`cleanName`); Esc keeps the suggestion.
  The badge shows in the title panel, on the receipt with the arm's name, and in the shops' letters. Scripted runs never
  ask. `ECellAction::Name`; the smoke check names them and the reloaded save brings them back (`names=1`).
- **The save is version 3:** names and the pendant's program (loops, speed, waypoints). Version 2 still loads.
- **The claw in data:** speeds, accelerations, jaw turn, reach, heights and the capture radius, and the pendant's
  nights, size and settle time, are `DA_Claw` (UClawAsset) from `CLAW`, `PENDANT` and `NAMES` in Tools/game_data.py;
  `RoboCell.Sim.GameData` checks them against Core and the ClawState defaults.
- **The pacing simulation (`RoboCell.Core.Game.Pacing`, docs/12 §11, §19):** four scripted players live 20 nights
  each: eager, careful (2 s of thought before every grip, release and letter), saver (never buys) and programmer
  (careful, with the pendant). The test fails if a player does not reach night 20, owes coins, a bill passes its cap, a
  night ends with boxes unpacked, the pendant comes on any night but 3, first coins take over a minute or the first
  upgrade over four minutes at the careful pace, nights 1-4 go 25 minutes without something new, a saver cannot afford
  every upgrade by night 20, or careful play drops a toy. Results in [docs/pacing.md](../pacing.md): every player packs
  every box of all 20 nights with no drops; careful play takes 1:44 for 20 nights, the programmer 1:33 (362 program
  runs). The longest wait for something new is 4:55 through night 4, then 32:41 between ducks (night 4) and bears
  (night 10): nights 5-20's new things are Gate 08's content (docs/12 §20).
- **Found by the simulation and fixed:** (1) the hopper refilled only the slots the last order emptied, so an order for
  three ducks with two in the hopper could never be packed; toys the order has no use for are now swapped for needed
  ones (Core, affects players). (2) The pendant read a held toy's jaws as open and never let go (fixed before it was
  played). (3) The scripted pilot pushed a held toy against two stacked ducks all night, rocked between two corners
  because a held duck's angle follows the arm, and could not reach a plush bear's grab height under the palm; it now
  carries over the box's tallest stack, keeps its drop spot, and grips where a tall toy stops the claw, as a person would.
- **Evidence:** Tools/ci_local.ps1 exited 0 (log Saved/Logs/ci_gate07_final.txt): 38/38 tests succeeded with no warnings in Saved/Automation/b8df29dd-1f89-4fe0-aee6-7dcf74ea06ab (new: RoboCell.Core.Game.Pendant, RoboCell.Core.Game.Pacing; RoboCell.Sim.GameData now covers DA_Claw). `ROBOCELL_WORKSHOP_CHECK pass=1 ... pads=1 names=1 save=1 reload=1 night2=1 shipped=5 collisions=0`; keeper, factory and Chaos checks pass; `ROBOCELL_REPLAY_CHECK pass=1 hash=e89705dab8b47f81` unchanged. Review shots Game_Pendant, Game_Badge, Game_ArmName and Game_Receipt3 inspected.

## Gate 07 status
| Criterion | Status |
|---|---|
| The user has reviewed and accepted the grab prototype | Accepted in play-tests 1–2 (above) |
| Days 1–3 are playable | Nights 1–3 play in the factory: ritual, shift, receipt, notes, pages, the dock, the names, and the teach pendant on night 3 (`RoboCell.Core.Game.Pendant`, Game_Pendant) |
| Economy simulation within the pacing targets | `RoboCell.Core.Game.Pacing`, 20 nights, four players ([docs/pacing.md](../pacing.md)): at a person's pace first coins 23 s into the shift (target 1 min), first upgrade 1:37 (4 min), the pendant on night 3 (night 3), something new at most 4:55 apart through night 4 (15-25 min); every box packed, no debt, bills within their cap. The second cell (night 8) and the ending (6-9 h) are Gate 08 content |
| Grip and economy tests (≥ 40) | 142 assertions across 6 tests (Contact added in play-test 3), all passing |
| Save round-trip and migration tests | `RoboCell.Core.Game.Save`: round trips at eight moments of nights 1–2, a loaded night packs on to its receipt, two loads play alike, a version 1 save migrates, broken and newer saves are refused |
| The smoke bot plays day 1 (grab, pack, buy, save, reload) | Passes: night 1 with rubber pads bought, saved to a file at the receipt, read back and loaded the game's way, then night 2 and its lorry played on the loaded game (`pads=1 save=1 reload=1`) |
| All data lives in DataAssets | Toys, tools, economy, the claw and pendant (`DA_Claw`), days and story beats, all generated from Tools/game_data.py and checked by `RoboCell.Sim.GameData` |

**Every criterion has evidence.** The gate is not tagged: the work since d24af01 is not committed, and the user has not
yet played the pendant and the naming cards.
