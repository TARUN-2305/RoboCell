# Progress

## Current phase
Phase 6 in progress on phase/06-environment. Last passed gate: gate-05. The Gate 06 checks below pass, but nothing is committed or tagged yet.

## Toolchain
Windows 11 build 26200, UE 5.8.4 at C:\Program Files\Epic Games\UE_5.8. VS Build Tools 17.14.45, MSVC 14.44.35230, Windows SDK 10.0.22621.0 and NetFxSDK 4.8.1 installed. Git 2.54.0.windows.1, LFS 3.7.1. Intel UHD Graphics / 7.70 GiB visible RAM. Workspace path length 27. Scale 50 cm/unit.

## Done and gate evidence
| Gate | Date | Evidence | Result |
|---|---|---|---|
| 00 | 2026-11-22 | AUDIT_REPORT.md covers 35 source files, two test files and 28 original checks. research_notes.md identifies installed headers. MSYS2 g++ -std=c++17 -O2 built RoboCellTests.exe from legacy/tests and legacy/src excluding main.cpp. Running it printed 28 passed, 0 failed, 300/300 IK poses, worst error 1.16e-06, 9/9 sorted, 0 collisions. Tools/legacy_export/export.ps1 completed at tick 2673. Parsed classic.json: 64 FK poses, 700 IK cases, 9 raster lines, midpoint circle, 128 each segments/polygons/capsules, 100 force steps, 268 FSM samples. SHA256 D4345BD2F23FFB66577F80DF50C3D842BF60EE38D788B1AE7E6C34EC8DED3CA9. | Passed |

## Blocked and fallback
Legacy compilation initially lacked GL/freeglut.h. Installed MSYS2 UCRT64 freeGLUT 3.8.0 and re-ran successfully. MinGW covers legacy tests and golden export. Win64 Unreal compilation requires the Microsoft toolchain.

## Next three steps
1. Commit the Phase 6 work on phase/06-environment, tag gate-06 and fast-forward main (this needs the user's go-ahead; the evidence is in the Phase 6 sections below).
2. Get user sign-off on docs/12_GAME_DESIGN.md v0.2 (*Order No. 1*: toy factory, hidden-goal story, claw mode). The user answered 7 of 8 questions; Gate 07 uses the §20 default. No Phase 7 code until it is signed off. Then rewrite docs/01/03/04/07 and build the grab prototype first.
3. Move the Core safety devices (door frame, guard station) into the generated fence line (BACKLOG). This could be done as early Phase 7 groundwork, because Safety Inspector and operator walk need the whole fenced cell.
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
