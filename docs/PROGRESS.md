# Progress

## Current phase
Phase 7 in progress on phase/07-order-no-1 (*Order No. 1*, docs/12 v1.0 locked 2026-11-25). Last passed gate: gate-06 (main fast-forwarded to it). Nights 1–3 are playable, with the ritual, receipts, story notes and the dock, on DataAssets (committed 420c22a). Play-tests 3–5 are in and verified, not committed. Play-test 5 stages 1–3 are built: the keeper walks the factory, takes the controls at a real controls desk, the site has a door, grounds and a fence, a 20-minute day runs a night shift (20:00–04:00) with a cot, a sun, a moon and a hall clock, and each evening the lorry brings the night's orders as mail to a post terminal and takes the boxes a packing line has carried to the dock (docs/12 §23). The user play-tested stages 1–3 and approved them. Stage 4 is built: three arm lines in the hall wake one a night with M.'s notes, and the countryside past the fence (fields, a village with lit windows, a farm, a railway bridge, hills). Play-tests 3–5 are committed (d24af01). Save and load with migration are built: the game continues from its save and saves as you play. The teach pendant (night 3), the badge and arm names, the claw's feel in data and the 20-night pacing simulation are built (2026-12-09): every Gate 07 criterion has evidence. Not committed or tagged; the user has not played the pendant yet.

## Toolchain
Windows 11 build 26200, UE 5.8.4 at C:\Program Files\Epic Games\UE_5.8. VS Build Tools 17.14.45, MSVC 14.44.35230, Windows SDK 10.0.22621.0 and NetFxSDK 4.8.1 installed. Git 2.54.0.windows.1, LFS 3.7.1. Intel UHD Graphics / 7.70 GiB visible RAM. Workspace path length 27. Scale 50 cm/unit.

## Done and gate evidence
| Gate | Date | Evidence | Result |
|---|---|---|---|
| 00 | 2026-11-22 | AUDIT_REPORT.md covers 35 source files, two test files and 28 original checks. research_notes.md identifies installed headers. MSYS2 g++ -std=c++17 -O2 built RoboCellTests.exe from legacy/tests and legacy/src excluding main.cpp. Running it printed 28 passed, 0 failed, 300/300 IK poses, worst error 1.16e-06, 9/9 sorted, 0 collisions. Tools/legacy_export/export.ps1 completed at tick 2673. Parsed classic.json: 64 FK poses, 700 IK cases, 9 raster lines, midpoint circle, 128 each segments/polygons/capsules, 100 force steps, 268 FSM samples. SHA256 D4345BD2F23FFB66577F80DF50C3D842BF60EE38D788B1AE7E6C34EC8DED3CA9. | Passed |

## Blocked and fallback
Legacy compilation initially lacked GL/freeglut.h. Installed MSYS2 UCRT64 freeGLUT 3.8.0 and re-ran successfully. MinGW covers legacy tests and golden export. Win64 Unreal compilation requires the Microsoft toolchain.

## Next three steps
1. The user plays night 3's pendant and the naming cards; then commit and tag gate-07.
2. Phase 8: nights 4-20 and their new things (the pacing simulation shows a 33-minute gap after night 4), sound, menus, settings.
3. Phase 8 hardening: the packaged build, soak test and release notes.

## Phase 1 build attempt

Created the UE descriptor, editor/game targets, three module rules and entry points, a module-load automation test, generated-map script and build/test/smoke/package wrappers. L_TestCell creation, editor automation, packaging and gameplay smoke remain unverified. The current smoke wrapper is the Phase 1 editor-map check.

Running Tools/build.ps1 reached UnrealBuildTool using bundled .NET 10. UBT exited 6 before C++ compilation: "Platform Win64 is not a valid platform to build. SDK validation failed: Sdk: not found. Required version 10.0.19041.0." See the host log at %LOCALAPPDATA%/UnrealBuildTool/Log.txt. No Phase 1 commit or tag until the build and gate pass. MSYS2 cannot provide Unreal's Win64 SDK. Continue with Tools/ci_local.ps1 after toolchain installation.
## Phase 1 toolchain recovery
Installed VS 2022 Build Tools 17.14.45, Windows SDK 10.0.22621.0 and .NET Framework 4.8.1 Developer Pack. UBT selected compiler 14.44.35230. The previous SDK and SwarmInterface blockers are resolved. Tools/ci_local.ps1 exited 0. All 19 build actions succeeded, the commandlet emitted ROBOCELL_TEST_CELL_OPEN and RoboCell.Core.ModuleLoaded passed (Saved/Automation/6b888e4c-e6a0-421e-ad0e-dcc7ee04e7dc/index.json).

## Gate 01 · passed · 2026-11-22
Fresh local clone in Saved/gate01-clone. Tools/ci_local.ps1 exited 0. UBT built and linked all three modules. Saved/Logs/CellSmoke.log contains ROBOCELL_TEST_CELL_OPEN. Saved/Automation/360ef7c6-8952-4dbd-b155-5b4215deaab2/index.json in the clone records one passing test, RoboCell.Core.ModuleLoaded. Win64 SDK validation reported VALID. Next: port Classic logic, compare golden fixtures, and run the 28 original checks in Unreal.
## Gate 02 · passed · 2026-11-22
Tools/ci_local.ps1 exited 0. Report Saved/Automation/5a1c2a51-8f7e-4e40-8658-d4b44b431747/index.json records eight passing tests. Six Classic groups execute the original 28 predicates (PARITY.md), one checks module loading, and RoboCell.Parity.ClassicFixtures compares all reference datasets and the GL-to-Unreal frame mapping. Editor-target build and L_TestCell smoke passed. Runtime arm actors, input, camera images and gameplay smoke belong to later gates.
## Phase 3 in progress
The first playable workcell build passed its world test: manual=1, ik=1, unreachable=1, grip=1, sorted=9, views=9, bins=3, collisions=0. Existing eight automation tests passed (Saved/Automation/86cf15c7-42ba-483d-b550-2f2086ab0ef2/index.json). Three GPU captures were inspected. See docs/reviews/GATE-03.md. The next run adds PIE coverage and checks for three physically overlapping matching parts in every bin.

## Gate 03 · passed · 2026-11-22
Tools/ci_local.ps1 succeeded. Nine tests passed including RoboCell.Sim.WorkcellPIE. Report Saved/Automation/2b57e695-9d65-4f57-95fd-7c916efe64d3/index.json. CellWorldCheck.log recorded manual=1 ik=1 unreachable=1 grip=1 sorted=9 views=9 bins=3 collisions=0. Each bin reported three matching part actors overlapping its trigger. Three D3D11 screenshots captured and inspected after framing adjustments. See reviews/GATE-03.md. Next: operator safety, teach controls, and Lab demonstrations with parity checks.

## Phase 4 verification · 2026-11-23
UE 5.8.4 built the Lab HUD, safety controls and teach-program changes. Saved/Logs/CellWorldCheck.log records halt=1 resume=1 patrol=1 teach=1 and sorted=9 bins=3 collisions=0. The reference exporter produced 24 mini-map configurations. Remaining gate checks include the automation report, real-RHI screenshot inspection, and the legacy demo checklist.
Automation report Saved/Automation/5ccb0cbc-ba7d-43c4-8eae-7f8357264c1d/index.json recorded 11 passing tests. During GPU inspection the wireframe and stereo captures both showed the ordinary lit orbit view. Corrections are being rebuilt and re-captured before tagging.

## Gate 04 · passed · 2026-11-23
Tools/ci_local.ps1 exited 0. Report Saved/Automation/d78ab33a-66ba-4d8a-9ffc-ba375019404c/index.json records 11 passing tests, including PIE, Classic fixtures, the 72 mini-map counter comparisons and JSON round-trip/rejection. CellWorldCheck.log records halt=1 resume=1 patrol=1 teach=1 and 9 sorted with zero collisions. The safety check requires exactly one entry beep event and no additional event during the 90-step hold. Twelve reviewed D3D11 images and the demo checklist are in reviews/GATE-04.md. Source audio is loaded from Engine Content; speaker output was not audited.

## Phase 5 in progress · 2026-11-23
Created the Enhanced arm configuration DataAsset through the Unreal editor API. F4 selects configured joint travel in the Lab. The headless world check toggled the setting in both directions. Saved/Automation/43885561-d9b8-45a2-93b2-240af3dd6cf5/index.json recorded 12 passing tests, including rejected and clamped joint travel and restoration of Classic IK. Work on velocity and acceleration limits, three motion profiles and a speed slider is under test.
The 14-test P1 run passed, including pose diagnostics and both elbow branches (Saved/Automation/57870d36-dff8-497c-b5d0-21f10367ad39/index.json). The headless world check sorted 9/9 with zero collisions in 2673 Classic, 2418 trapezoidal and 2812 S-curve ticks (60 Hz). P2 swept collision, self-collision and tagged obstacles are in verification.
The 15-test run at Saved/Automation/75b3dada-2655-4d24-a78c-3ee1ea171555/index.json passed. Core checks cover a mid-path obstacle, folded wrist self-contact, degenerate capsule endpoints and registry shapes. The world smoke spawned, moved into contact with, and destroyed a tagged obstacle, then checked the registry again. The compiler emitted no module warnings. Inspected reviews/GATE-05/Motion_Profile.png: trapezoidal motion at 60%, peak 35 deg/s and 207 deg/s² during descent. The slider, matrices and mini-map remain legible at 1280 × 720. Next steps are contact feedback, two-tier zones and the latching E-stop procedure. Gate 05 remains open.

## Phase 5 safety and traffic verification · 2026-11-25
The traffic build passed 17 automation tests with zero failures in Saved/Automation/e75cd995-b2d7-427b-8b97-1613136f9d32/index.json. CellWorldCheck.log recorded reset_door_curtain=1, halt=1, resume=1, patrol=1, teach=1 and 9 sorted with zero collisions. A headless contact check verified the Niagara system asset and one feedback pulse for sustained table contact. Physical controller vibration remains unverified. The first GPU captures showed the guard buttons facing away from the camera and workers behind the Lab controls. Revised camera placement is under review.
The revised traffic capture shows all three workers, the player operator and the forklift. The revised station capture shows the blue acknowledgement lamp, but the operator still occludes two buttons. A further station capture will move the operator to one side. After reframing, 17 tests still passed in Saved/Automation/d45ec8a2-27a1-4d31-a25a-53bd11b756ca/index.json.
The conveyor world run delivered, scanned and sorted nine parts in 3164 fixed ticks (52.73 simulated seconds) versus 2673 for Classic. Reviewed Conveyor_Feed.png with one red part approaching pickup and Guard_Station.png with all three buttons visible. The fault-recovery and energy tests are running separately.
Fault recovery and energy verification passed 20/20 tests in Saved/Automation/4f83e96a-4f33-43ad-b029-0742b7ddd8be/index.json. The headless world recorded ROBOCELL_FAULT_CHECK recovery=1. docs/fsm.md lists transitions observed while recovering from four injected faults. Next checks are nine Chaos landings, teach-program editing and replay determinism.

## Phase 5 Teach 2.0, telemetry and replay · 2026-11-25
Completed docs/05 items 21, 23 and 24. Item 22 (program puzzle levels) depends on the Phase 7 game layer and moved to BACKLOG (DECISIONS).
- Teach 2.0: one `TeachState` in Core (the duplicate in App.h is gone). Name, rename, 1–9 loops, 25–100% playback speed, step-through, select/replace/delete waypoint and ghost preview. Classic stays the default (one pass at speed 1, T appends even during playback). Programs persist as JSON v2 in Saved/Programs/<name>.json and as a SaveGame slot. Version 1 files still load.
- Telemetry: Core ring buffer (default 3600 samples = 60 s, `TelemetryCapacity` in DefaultGame.ini) of joints, force, FSM state, halt, held part, fault and events (state changes, halts, faults, every message, safety log). Lab export to Saved/Telemetry/*.csv.
- Replay: `URoboCellReplaySubsystem` keeps an `App` snapshot (includes the feed seed) and every applied command and Chaos drop observation, indexed by fixed step. Playback re-applies them, ignores live input and compares Core `stateHash` with the recorded hash.
- Ghost: translucent unlit M_Ghost material generated by Tools/create_cell.py. The ghost reuses the arm's posing code at the selected waypoint.

Evidence: Tools/ci_local.ps1 exited 0 (log Saved/Logs/ci_local_last.txt). The build reported zero warnings in our modules. 24/24 automation tests passed in Saved/Automation/9ade3a7a-4a81-4327-9b2a-fc64ee5f4818/index.json. New tests: RoboCell.Core.Enhanced.TeachEditing, .TeachPlayback, .Telemetry, .ReplayDeterminism, plus the extended RoboCell.Sim.TeachJSON. CellWorldCheck.log:
`ROBOCELL_TEACH_CHECK edit=1 persist=1 ghost=1 playback=1`, `ROBOCELL_TELEMETRY_CHECK pass=1 rows=601`,
`ROBOCELL_REPLAY_CHECK pass=1 matches=2 steps=1460 hash=91d2d241760407b3` (two playbacks of a 1460-step conveyor + two-worker + two-tier + jam recording, with live input ignored). Classic parity is unchanged: `ROBOCELL_MOTION_CHECK classic=2673 trapezoid=2418 scurve=2812`, sorted=9, collisions=0, `ROBOCELL_CHAOS_CHECK settled=9 bins=3/3/3`. The D3D11 capture docs/reviews/GATE-05/Teach_Ghost.png was inspected. The ghost arm is translucent at the recorded waypoint, and the solid arm is at a different pose.

Gate 05 checklist: Classic parity suite green. Every docs/05 item 1–21 and 23–24 has Core and/or world tests. Enhanced 9/9 sort ≤ 1.5× Classic (feed 3164 ≤ 4009, trapezoid 2418, S-curve 2812). Nothing is committed yet, so gate-05 is not tagged.

## Phase 5 follow-up · 2026-11-25

Committed the verified teach, telemetry and physical sorting milestone as 6d1a4e3. The follow-up adds two program puzzle routes with ghost-only drafting, checks a deliberately wrong route, and compares a training score across both replay runs. The gate remains open pending headless and visual verification. Next steps are to check both route outcomes, review the puzzle and grasp images, and verify the combined Enhanced preset against the Classic time limit.
Both configured program routes passed the headless puzzle check, including rejection of an incorrect program, no physical movement during drafting, and restoration of the Lab program. The training-score run passed 25/25 tests in Saved/Automation/e59a3405-4b5d-4370-9e1d-291f744d1cda/index.json. Two replays matched the recorded score and state hash e89705dab8b47f81.

## Gate 05 passed · 2026-11-25

Tools/ci_local.ps1 exited 0. Saved/Automation/b197df6e-7a1c-4418-9ffe-d31725419baa/index.json records 26 successes, zero warnings, zero failures and zero skipped tests. Classic sorted nine parts in 2673 ticks. Default Enhanced sorted nine into three matching bins in 2972 frames (49.53 s at 60 Hz, 1.11 times Classic), with zero wrong bins and zero collisions. The world checks exercised both program puzzles and compared the training score and hash across two replays. Seven inspected GPU captures are listed in reviews/GATE-05.md. Physical gamepad rumble remains unverified on this machine. Next three steps are the generated factory layout, the environment obstacle and prop-swap checks, and GPU review of all eight factory camera marks.

## Phase 6 environment · 2026-11-25
Codex generated the factory campus: Tools/create_factory.py and factory_layout.py, ARoboCellEnvironment, layout/theme/prop-swap data assets, materials, L_Factory_Persistent with five always-loaded sublevels, and walk mode. This session checked that work and completed the gate.
- Reviewed all eight docs/06 camera marks with D3D11 at default quality. Five were fixed: the Gripper_Cam timing for conveyor feed, ControlRoom_View glass (a dark see-through pane material), Operator_FirstPerson_ZoneEdge framing, Dock_Exterior framing, and the Night theme. Themes now carry fill-light and practical-light levels. See reviews/GATE-06.md.
- Headless factory check (Tools/smoke.ps1, Saved/Logs/FactoryCheck.log):
  `ROBOCELL_FACTORY_CHECK pass=1 environments=4 instances=1198 obstacles=34/34 clearance_cm=123 blocked=1 released=1 swap=1 zones=8/8`.
  All 34 environment obstacles register in Core collision. The nearest is 123 cm outside the arm's full reach, so the fence is outside the restricted space. A crate left at the tool tip stops a joint step, and removing it frees the arm. Swapping the carton prop for a sphere changes every carton instance. The operator has navmesh paths to zones A, B (loading side), C, D, E, G (via the mezzanine ramp), H and I.
- Navigation fixes: bForceRebuildOnLoad builds the navmesh when the factory loads (the maps hold no baked data). Worker and forklift figures no longer carve the navmesh, which had cut a hole at the operator's own position and blocked walk mode. The mezzanine ramp is now 150 cm wide.
- Performance (Tools/perf.ps1, docs/perf_log.md): at 1920x1080 Low (forced resolution, D3D11, Auto running) the first true measurement was 21.3 fps, GPU-bound. ProfileGPU showed 24.5 ms of 4x MSAA debug-overlay compositing and 15.8 ms of TSR. With FXAA as the project default and single-sample overlay compositing at Low, the result is Day 76.1 fps (GPU 13.1 ms, p95 15.9 ms) and Night 69.8 fps. The Core step is 0.005 ms. Target is >= 30 fps.
- Tools/ci_local.ps1 now runs factory.ps1 before smoke. It exited 0, with 27/27 tests in Saved/Automation/9ea1f6ca-da74-4728-94eb-7545339de3f9/index.json (new: RoboCell.Sim.PropSwap). Classic (2673 ticks, 9/9, 0 collisions), replay (hash e89705dab8b47f81, two matches) and Chaos (3/3/3) are unchanged.
- Not done: the environment overlap/floating-prop validator, docs/ASSET_SHOPPING_LIST.md (Tier B), and a Rain theme capture. These are in BACKLOG and are not part of the Gate 06 checklist.

Gate 06 checklist: 8 mandated marks rendered and reviewed. Environment obstacles are registered, clear of the reach envelope, and an in-cell obstacle blocks the arm. The docs/10 minimum-tier budget is met on this machine. Final Tools/ci_local.ps1 after the docs exited 0 with 27/27 tests in Saved/Automation/f706d617-094e-4067-880e-4a68a4d4488b/index.json and the same factory, Classic, replay and Chaos results.

## Phase 6 follow-up · 2026-11-25
Cleared the Phase 6 BACKLOG items that were not on the gate checklist.
- Environment validator: `Tools/validate/environment.py`, wrapped by `Tools/validate.ps1` and run by ci_local.ps1 right after the build. It checks recipe props for floating props (props not connected to the ground), same-facing coplanar faces, duplicates and unmounted signs. Its planted-fault self-test was confirmed to fail when a check is disabled. The first run found 519 findings. Most came from the check being too strict, fixed with the same-material and buried-face rules. The real ones were fixed in factory_layout.py:
  - unsupported items: hanging lights, floating stairs, crane, ducts, fans, boards, fire points, a sign panel and the feed chute;
  - cartons 7.5 cm above their decks, drums and tyres above their floors, a 3 cm roof gap, desk legs above the mezzanine floor;
  - totes buried in the Cell 03 plinth, and Z-fighting where rack decks meet beams and at the column tops.
  Now: `ROBOCELL_ENV_VALIDATE pass=1 props=1463 signs=11 findings=0`.
- Tier B prop swaps: docs/ASSET_SHOPPING_LIST.md, plus `Content/RoboCell/ThirdParty/PropSwaps.json`, which create_factory.py reads (a null value hides a kit batch). Replacement meshes are fitted to the kit shape's bounds and keep their own materials, through UPropSwapTable::Fit and Hidden.
  - RoboCell.Sim.PropSwap now also checks fitting with a 1 cm cube and an irregular engine mesh.
  - The factory check swaps cartons for the 1 cm cube, hides the tape, and verifies each fitted carton box to 0.1 cm.
- Navmesh "Empty bounds" warning: part and merged-part procedural meshes opt out of navigation before registering. FactoryCheck.log no longer has the warning.
- Rain: a new Rain_Theme_Dock review mark, inspected. Perf Rain: 79.0 fps at 1080p Low (docs/perf_log.md).
- After the geometry changes, all 9 marks were recaptured and inspected (reviews/GATE-06.md).
- Tools/ci_local.ps1 exited 0, with 27/27 tests in Saved/Automation/70b4a023-0932-4843-b32b-3a34fcdb3697/index.json and:
  `ROBOCELL_FACTORY_CHECK pass=1 environments=4 instances=1303 obstacles=34/34 clearance_cm=123 blocked=1 released=1 swap=1 zones=8/8`.
  Classic (2673 ticks), replay (hash e89705dab8b47f81, 2 matches) and Chaos (3/3/3) are unchanged.
- An earlier CI run failed on swap=0. That was a bug in the new probe, which compared both carton batches (two materials) with the first one. It was fixed before the passing run.
- Still open (BACKLOG): moving the safety devices into the fence line, the other docs/09 static validators (the asset ledger check first), and the recommended-tier TSR and render-thread budget.

## Phase 7 design discussion · 2026-11-25
The user rejected the Sierpinski parts as the weak point (a parallel gripper cannot hold a pyramid, and the grasp is faked) and asked for a cozy, repetitive game with upgrades around the arm, with a claw-machine feel. References: Unharvest, Leaf it Alone, claw machines, and the ending of No Other Choice. Researched these plus the Project Horseshoe cozy-games report, PowerWash Simulator and Pecorella's idle-game math. Wrote docs/12_GAME_DESIGN.md, draft v0.1:
- a shuttered toy factory that wakes up as you play;
- claw-mode grabbing with an honest grip-quality model (no rigged odds);
- toys and tools in place of Sierpinski parts (which stay in the Lab);
- the existing Phase 2–5 systems revealed as an automation arc;
- ambient, data-driven story;
- headless pacing simulation.

docs/07 now carries an under-review notice. Nothing is decided. §19 lists the eight questions for the user.
Later the same day, the user answered (toy factory, finite with a hidden looping goal, no background earning, story from films, penalties only where the story asks, control and name left to Claude). docs/12 is now v0.2, *Order No. 1*:
- a child's letter, Order No. 1, sits on the board from night 1 and is never a quest;
- the arm's interrupted Program 001 ghost carries the founder's story (an old accident, which is why safety matters);
- three acts (Night, Dawn, Day) across 20 days;
- the ending reveals the keeper's own name on the letter and closes with a bookend shot and Program 002.

Film techniques are borrowed from The Lion King, Kantara, No Other Choice, Perfect Days, Hugo, The Lunchbox, Up, Toy Story 3, Cinema Paradiso, WALL·E and Pinocchio, with no characters or plots copied. Still unsigned.

## Phase 7 start: *Order No. 1* grab prototype · 2026-11-25
Phase 6 was committed (`1a2fc2d`, tag gate-06; the design draft followed in `abdd85b`), `main` was fast-forwarded to gate-06, and this branch was cut. docs/12 was locked as v1.0. docs/01 (pillars, R5), docs/03 (classes), docs/04 (Phase 7/8 and Gate 07) and docs/07 (now a pointer plus carried-over requirements) were updated to match.

Built:
- **Core** `RoboCell/game/`:
  - `Toys.h`: block, ball, duck, plush bear; old jaws, V-jaws, soft fingers; the grip-quality model with honest slip reasons and transit limits.
  - `Workshop.h`: claw mode (IK-driven tool tip, a flange roll for the jaws, a gentle mode), a seeded hopper, orders, box packing with stars, coins, and the rubber pads and V-jaws upgrades.
  - `Pilot.h`: a scripted player that acts only through claw inputs.

  State lives in `App` and is part of the state hash. Classic is untouched (toys have `kind >= 0`).
- **Runtime:**
  - `-OrderNo1` starts the workshop in the factory, and `ECellAction::Workshop/Claw/ClawGrip/Tool/Buy` carry player input.
  - Controls are WASD, Q/E, R/F, Space, Shift and B (also on gamepad).
  - Toys are built from basic shapes with distinct silhouettes, and the fingers stop at the toy's surface and turn with the jaws.
  - On screen: the order box, the hopper rim, the grip ring (green, amber, red), and the HUD (ticket, coins, tool, grip breakdown, workbench).
  - Story touches: the **Order No. 1 letter** on the board beside Cell A, and the **Program 001 ghost** reaching and freezing when the arm wakes.
  - `./Tools/play.ps1 -Game` launches it.
- **Evidence:**
  - `Tools/ci_local.ps1` exited 0, with 30/30 tests in Saved/Automation/8ef53fd3-1443-4118-bfda-23e8cbe3cb3a/index.json. New: `RoboCell.Core.Game.Grip`, `.Workshop` and `.Playthrough`. The pilot packs 6 orders in 148.9 s with 0 slips, 0 drops and 0 collisions; first coin at 14.9 s, pads at 40.8 s, and the run is bit-identical when repeated.
  - Smoke now includes `ROBOCELL_WORKSHOP_CHECK pass=1 orders=2 coins=10 grips=5 slips=0 drops=0 toys=10 actors=10 matching=10 box=1 letter=1 ghost=1 collisions=0`.
  - Classic (2673 ticks), replay (hash e89705dab8b47f81, 2 matches), Chaos (3/3/3) and the factory check (8/8 zones) are unchanged.
  - Four review shots are in reviews/GATE-07.md. Fixes made during review: the letter's layout and smudge, and no extra safety kit in Act I.
- **Bugs found and fixed during the build:**
  - The jaw roll was clamped at ±180°, so the pilot could no longer align once enough roll had built up; it now wraps continuously, like a real J6 flange.
  - The world check compared toy actors in the same frame a toy was recycled; it now verifies three frames later.
- **Not done** (in BACKLOG and GATE-07.md): pile physics in the hopper, DataAssets, the tool stand and more tools, the day cycle, saves, the pacing simulation, audio and juice, and the user's feel review.

## Play-test 1 · 2026-11-25
The user played `./Tools/play.ps1 -Game`. Verdict: "hard and cozy, right on the mark"; they packed two blocks. Balls were near impossible. Two causes:
- With the old jaws, the amber window was about 1.2 cm.
- The automatic lift stopped with a jolt that exceeded every wobbly grip's transit limit.

Changes:
- Ball tolerance raised to 12 cm and old-jaw ball fit to 0.58.
- The lift now brakes gently.
- Wobbly and off-centre messages now point to Shift.
- 10 new checks across Grip and Workshop.

The user's scroll-wheel step idea is parked in BACKLOG. Details are in reviews/GATE-07.md and DECISIONS. `Tools/ci_local.ps1` exited 0: 30/30 tests (Saved/Automation/a5d12337-27fb-497e-8f82-d79faeb2f0e9). Workshop, replay (e89705dab8b47f81), Chaos (3/3/3) and factory (8/8) checks are unchanged.

## Phase 7: nights 1–3 · 2026-11-25
- **Play-test 2:** "Shift is good, works like butter." Recorded as the user accepting the grab feel (GATE-07.md).
- **Built:**
  - The day cycle in Core: morning ritual → shift of N orders → evening receipt (stars, earnings, a capped electricity line) → next day. Toys and upgrades arrive by day: balls and V-jaws on night 2.
  - The story beat table in Core: nine Act I beats for nights 1–3 (the job listing, M.'s notes, three notebook pages, the dock opening).
  - All Order No. 1 data moved to DataAssets generated from `Tools/game_data.py`, with a drift test against Core.
  - In the game:
    - the ritual camera over the order board;
    - the work lamp that sticks;
    - the Program 001 ghost re-armed each morning;
    - M.'s notes pinned on the station board;
    - the receipt with a notebook page;
    - cards, a toast, shop names on tickets, "box k of n";
    - the dock door and the evening truck from night 3.
- **Evidence:**
  - `Tools/ci_local.ps1` exited 0 with 32/32 tests (Saved/Automation/ba48f570-1e4d-4a94-adb6-f87a96c23d17).
  - The smoke world check plays night 1 to its receipt and opens night 2 (`ROBOCELL_WORKSHOP_CHECK pass=1 ... night1=1 ... night2=1`).
  - 10 review shots were inspected (GATE-07.md). The fixes they led to: sRGB ink, the notes' band and size, the ritual framing, the stale message line, and no grip readout outside the shift.
- **Not done:** the teach pendant, save/load, naming, the 20-day pacing simulation, claw tunables in data, the radio, and hall lights waking up (BACKLOG). Nothing is committed.

## Phase 7: play-test 3 · 2026-11-25
- **Feedback:** the night was glaring and over-saturated, the bench should not be white, and nothing was solid. A screenshot also showed the claw held by a safety stop.
- **Causes:**
  - The work lamp was aimed at the roof (SpawnActor composes the spotlight's own -90 pitch). The glare came from the hall practical over the cell, about 23 lux on a light bench against the Day theme's 4.
  - Classic keys (I/J/K/L, O, Z) still worked in claw mode and walked the operator into the stop zone.
  - Core had no contacts in claw mode.
- **Built:**
  - The night look for Order No. 1: walnut bench, the lamp at 75 cd aimed down, the cell practical off, hall at 0.35×, two cool fills, a clip light on the order board, linear ink.
  - Claw mode passes only camera, zoom and Lab keys; no patrol, no operator figure or zone rings in the game.
  - `game/Contact.h` in Core: solid toys, box, table and claw; squared-up grips; toys that slide off or stack; a jittered hopper grid. `half_length` added to the toy data.
  - The pilot routes round the arm's base and uses free box corners.
- **Evidence:**
  - `Tools/ci_local.ps1` exited 0 with 33/33 tests (Saved/Automation/b9c8cc71-4125-4420-8910-856f3246f5c3).
  - The new `RoboCell.Core.Game.Contact` test runs a whole night of the pilot with no step where a toy is inside another or the claw is inside anything.
  - The pilot plays nights 1–3 in 505.7 s (18 orders, 0 slips, 0 drops). The smoke workshop check passes (night 1: 5 orders, earned 24, power 2).
  - All eight GATE-07 shots re-taken and inspected.
- **Not done:** as before (teach pendant, save/load, naming, pacing simulation, claw tunables in data), plus the BACKLOG items on duck and bear solids and the base dead zone.

## Phase 7: play-test 4 · 2026-11-25
- **Feedback:** which way WASD moves was unclear; orbiting needed long drags; no way to pan; no way to tell from the side whether the toy is over the box. The user also said Codex has retired: Claude is the only agent on the project now.
- **Built:**
  - W/A/S/D fixed to the bench (W away from the side home view, D toward the hopper), with the letters drawn on the bench around the claw.
  - Pixel-based orbit (0.35°/px), middle-drag or Ctrl + right-drag to pan, Home to reset the view.
  - A drop guide while holding: plumb line, landing outline, box rim; green over the box, amber elsewhere. Core `overOrderBox` and `landingSpot`.
- **Evidence:** `Tools/ci_local.ps1` exited 0 with 33/33 tests (Saved/Automation/fabab843-2f3b-475f-9f53-8f8c51988fa8). Game_Night1, Game_Hover, Game_Carry and the new Game_Drop shots inspected. Mouse orbit and pan speeds need the next play-test.

## Phase 7: play-test 5, stage 1 · 2026-11-26
- **Feedback:** the overhead view was blocked by something moving; the user could not walk around; the controls were "a cuboid on a cuboid" and should be where they take over while the keeper acts; HUD letters were blurry. They also asked for a 20-minute clock with shift targets and free time, sleeping, an evening lorry with mail that becomes tasks, conveyors, fake arm lines, sky, scenery and a boundary (stages 2–4, docs/12 §23).
- **Built:**
  - The crane is parked until day 6 (it swept over the cell); the overhead camera sits below it with fixed ortho planes.
  - Crisp HUD text (Roboto at its pixel size, scaled by window height); board notes on a card.
  - The keeper: a third-person UE5 mannequin (`Tools/characters.ps1` copies 48 engine template assets; `ci_local.ps1` runs it), khaki overalls, a shoulder lantern; walk, run, jump, mouse look, camera distance. Hidden collision copies of the props on their own actor.
  - The controls desk replaces the pendant (factory_layout `controls_desk`): E takes the controls, Tab or Esc steps away. The joystick, grip light and stack light follow the claw (`HoldMotion` with a turn; `*Lit` movers start dark); a world-space Slate screen shows the night, order, needs and claw state.
  - The site: staff door, grounds, lamp posts and yard and door lights at about a lux, a fence round the site, the lorry's gate closed to the keeper.
  - HUD labels hide behind walls; the claw panel is wider; the E prompt clears the message line.
  - `create_factory.py` now moves reused site lights to their new positions.
- **Evidence:**
  - `Tools/ci_local.ps1` exited 0 with 33/33 tests (Saved/Automation/55695334-4c79-4142-82a7-819c97b15e07). Layout validator: 1643 props, 0 findings.
  - New smoke check: `ROBOCELL_KEEPER_CHECK pass=1 body=1 solids=752 wall=-1351 door=-1958 fence=-2642 gate=3992 bench=-263 desk=-283 reach=1 desk_view=1 walk_view=1`. Replay (e89705dab8b47f81), Chaos (3/3/3), factory and workshop checks unchanged.
  - All 14 GATE-07 shots re-taken on the final build; Game_Walk, Game_Desk, Game_Console, Game_Outside, Game_Top, Game_Night1 and Game_Dock inspected (GATE-07.md). After CI the dock-side yard lights moved off the wall (lighting only; validator 0 findings, factory rebuilt, Game_Dock re-taken).
- **Not done:** stages 2–4 (clock, lorry and mail, scenery), and Gate 07's teach pendant, save/load, pacing simulation and claw tunables in data. Nothing is committed.

## Phase 7: play-test 5, stage 2 (the clock) · 2026-11-26
- **The user chose:** a night shift (the story stays a night keeper's) and a receipt on time whatever was packed.
- **Built:**
  - Core clock: `ClockPlan` in the game data (20 real minutes a day; wake 18:30; shift 20:00–04:00; sun 06:00–18:00), `DayCycle::minutes`, stepped and hashed. The shift starts by itself at 20:00 or earlier from the desk, ends at 04:00 with the receipt, and a night you stay up through rolls into the next at 18:30.
  - The cot by the west wall: E after the shift sleeps (fade out, wake at 18:30 beside it); before or during the shift it says when. An invisible blocker keeps the keeper off it.
  - `ARoboCellSky`: a sun on the clock, the tuned moon, fills and fog blended by daylight; a dark navy night fog. `-SkyAt=<hour>` pins the shown hour for shots.
  - The time on the HUD (with the shift's hours under the ticket), on the desk screen and on a hall clock with turning hands.
  - The keeper steps up 30 cm (was 40).
- **Evidence:**
  - `Tools/ci_local.ps1` exited 0 with 33/33 tests (Saved/Automation/24889356-dd9b-4661-aaa5-6e7263a4cf48); the Day test covers the clock, the GameData test the clock data.
  - `ROBOCELL_KEEPER_CHECK pass=1 ... cot=-1860 cot_z=-123 ... rest=1`; `ROBOCELL_WORKSHOP_CHECK pass=1 ... steps=12066`; replay hash unchanged (e89705dab8b47f81).
  - 18 GATE-07 shots taken; Game_Clock, Game_Noon, Game_Dusk, Game_Cot, Game_Night1 and Game_Dock inspected. After CI, data only (night fog colour, cot lamp, two shot framings; validator and factory rebuild re-run).
- **Not done:** stages 3–4, and Gate 07's teach pendant, save/load, pacing simulation and claw tunables in data. How the 20-minute day and the 75 seconds before the shift feel needs a play-test. Nothing is committed.

## Phase 7: play-test 5, stage 3 (the lorry and the mail) · 2026-11-26
- **Built:**
  - Core: tonight's orders written at waking and delivered in the post with M.'s night notes; the lorry at 19:00 (the mail) and 19:20 (it takes the dock's boxes); reading at the terminal (`ECellAction::ReadMail`) makes tasks and pins notes; the desk starts the shift early only once the post is read; 20:00 opens anything unread. Hashed; the pilot reads the post.
  - `ARoboCellDock`: the lorry's drive through the gate and round to the dock from the clock, the sliding gate, the two-panel dock door, boxes on two belts between the bench and the dock, the post terminal's screen.
  - Layout: belts, a box folder, the post terminal, the cell fence's belt gap, the gate leaf, the road, the lorry around its centre, a dock door that closes. HUD: the letter reader, the POST label, tonight's list before the shift, the desk screen's evening states.
  - Story text: the listing, the first-coin note and night 3's driver note match the lorry.
- **Evidence:** `Tools/ci_local.ps1` exited 0 with 34/34 tests (Saved/Automation/52c0016b-85d8-4ce1-b5a1-07886645ab34); `ROBOCELL_WORKSHOP_CHECK pass=1 ... letters=6 dock=5 cartons=5 lorry=1 night2=1 shipped=5`; `ROBOCELL_KEEPER_CHECK pass=1 ... bench=-263 ... belt=-209 post=1728 ... mail=1`; replay hash unchanged (e89705dab8b47f81), Chaos 3/3/3, factory check 1616 instances; validator 1776 props, 0 findings. Found on the way: collision copies of moving props were made before the exterior sublevel had built its movers, so they stayed at the rest pose (the lorry's, authored about its centre, sat under the bench); movers are now made on first use. After CI, the ticket's lorry line was shortened and the Game_Post framing changed; Game_Lorry, Game_Post, Game_Mail, Game_Belt and Game_Dock taken and inspected.
- **Not done:** stage 4, and Gate 07's teach pendant, save/load, pacing simulation and claw tunables in data. The evening routine's timing and the lorry's drive need a play-test. Nothing is committed.

## Phase 7: play-test 5, stage 4 (the rest of the factory) · 2026-11-26
- **Play-test of stages 1–3 (the user):** the evening is long enough to walk to the post, the lorry is "more than fine", the box swap is "amazing", the colours are good. Go-ahead for the next stages.
- **Built:**
  - Three arm lines (blocks, balls, a stacker) with `ARoboCellLines`: IK arms, indexing belts, toys painted and stamped, a pallet stack, lamps and stack lights. Each wakes with a note from M. (`note_first_coin`, new `note_west_line`, `note_stacker`; world changes `line_east`, `line_west`, `line_south`) and runs through the shift.
  - The countryside past the fence (`out_*` props in the Exterior sublevel): fields, hedges, clumps of trees, a village with lit windows, a farm, a water tower, poles, a railway bridge over the lorry's road, hills.
  - Tests: the lines' waking in `RoboCell.Core.Game.Day`, the new notes in the playthrough, new `RoboCell.Sim.ArmLines`; the workshop check counts the arms and the awake line.
- **Evidence:** `Tools/ci_local.ps1` exited 0: 35 tests, 34 succeeded and 1 succeeded with a warning (an engine HTTP connectivity ping timing out during `RoboCell.Core.Game.Playthrough`, unrelated), 0 failed (Saved/Automation/fcc2bd67-af92-4d32-a2e1-8844c747a729); `ROBOCELL_WORKSHOP_CHECK pass=1 ... arms=8 awake=1 line_lamps=2 ... night2=1 shipped=5`; `ROBOCELL_KEEPER_CHECK pass=1` (unchanged legs); `ROBOCELL_FACTORY_CHECK pass=1 instances=2405`; replay hash unchanged (e89705dab8b47f81), Chaos 3/3/3; validator 2565 props, 0 findings. Game_LineEast, Game_LineWest, Game_Stacker, Game_Country, Game_Village, Game_Bridge and Game_Fields taken and inspected (the first countryside shots showed a wall of trees; thinned into clumps and retaken).
- **Not done:** Gate 07's teach pendant, save/load, pacing simulation and claw tunables in data. Stage 4 needs a play-test. Nothing is committed.

## Phase 7: save and load · 2026-11-27
- **The user:** stage 4 is "awesome"; save and load chosen next.
- **Built:** `game/Save.h` (JSON saves by id, version 2, migration from version 1, catch-up of new story beats, refusal of bad saves); `ECellAction::LoadProgress`; autosave in `URoboCellSimSubsystem`; loading at start in `ARoboCellGameMode` (`-NewGame`, `-SaveSlot=`, `-NoSave`; scripted runs never touch the player's save); the presentation skips a loaded night's ritual, cards and notes and rebuilds the dock's belts.
- **Fixed:** the evening paid the night's last order again every step (found by the save test); unity builds off for the `RoboCell` module.
- **Evidence:** `Tools/ci_local.ps1` exited 0 with 36/36 tests (Saved/Automation/2919d59d-0689-46f6-831c-f6a8f7a50ebf), including `RoboCell.Core.Game.Save`; `ROBOCELL_WORKSHOP_CHECK pass=1 ... pads=1 save=1 reload=1 night2=1 shipped=5`; keeper, factory, replay (hash e89705dab8b47f81 unchanged) and Chaos checks pass; validator 0 findings. In a real game (`-SaveSlot=Probe`), a night 1 evening save loaded (`ROBOCELL_SAVE loaded ... night=1`) and was rewritten as the clock ran, with a `.bak`; a file of plain text was kept as `Probe.unreadable.json` and a new game started and saved.
- **Not done:** the teach pendant, naming the arm and badge, the pacing simulation, the claw tunables in data. The save changes are not committed.

## Phase 7: the teach pendant, names, claw data and pacing · 2026-12-09
- **The user:** "continue with the game now, what was left to be completed, step by step".
- **Built:** `game/Pendant.h` (record, undo, clear, play, stop, loops, speed; the keeper's input always wins; stuck detection); names (`cleanName`, `setName`); save version 3; `DA_Claw` (claw feel, pendant plan, suggested names); `ECellAction::Pendant` and `::Name`; the pendant panel and bench markers, the naming cards, names on the panel, receipt and letters; `note_pendant` (night 3) and `note_loops` (night 4); `RoboCell.Core.Game.Pendant` and `.Pacing`; docs/pacing.md.
- **Fixed (found by the pacing simulation):** the hopper could not supply an order needing more of a toy than the last order freed; the pendant read a held toy as jaws open; the pilot's carry height, drop spot and tall-toy grip.
- **Evidence:** Tools/ci_local.ps1 exited 0 (log Saved/Logs/ci_gate07_final.txt): 38/38 tests succeeded with no warnings in Saved/Automation/b8df29dd-1f89-4fe0-aee6-7dcf74ea06ab (new: RoboCell.Core.Game.Pendant, RoboCell.Core.Game.Pacing; RoboCell.Sim.GameData now covers DA_Claw). `ROBOCELL_WORKSHOP_CHECK pass=1 ... pads=1 names=1 save=1 reload=1 night2=1 shipped=5 collisions=0`; keeper, factory and Chaos checks pass; `ROBOCELL_REPLAY_CHECK pass=1 hash=e89705dab8b47f81` unchanged. Review shots Game_Pendant, Game_Badge, Game_ArmName and Game_Receipt3 inspected.
- **Not done:** the user's play-test of the pendant and names; commit and gate-07 tag; non-ASCII names (Phase 8 text entry).
