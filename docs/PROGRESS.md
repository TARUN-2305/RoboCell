# Progress

## Current phase
Phase 5 in progress. Last passed gate: gate-04.

## Toolchain
Windows 11 build 26200, UE 5.8.4 at C:\Program Files\Epic Games\UE_5.8. VS Build Tools 17.14.45, MSVC 14.44.35230, Windows SDK 10.0.22621.0 and NetFxSDK 4.8.1 installed. Git 2.54.0.windows.1, LFS 3.7.1. Intel UHD Graphics / 7.70 GiB visible RAM. Workspace path length 27. Scale 50 cm/unit.

## Done and gate evidence
| Gate | Date | Evidence | Result |
|---|---|---|---|
| 00 | 2026-11-22 | AUDIT_REPORT.md covers 35 source files, two test files and 28 original checks. research_notes.md identifies installed headers. MSYS2 g++ -std=c++17 -O2 built RoboCellTests.exe from legacy/tests and legacy/src excluding main.cpp. Running it printed 28 passed, 0 failed, 300/300 IK poses, worst error 1.16e-06, 9/9 sorted, 0 collisions. Tools/legacy_export/export.ps1 completed at tick 2673. Parsed classic.json: 64 FK poses, 700 IK cases, 9 raster lines, midpoint circle, 128 each segments/polygons/capsules, 100 force steps, 268 FSM samples. SHA256 D4345BD2F23FFB66577F80DF50C3D842BF60EE38D788B1AE7E6C34EC8DED3CA9. | Passed |

## Blocked and fallback
Legacy compilation initially lacked GL/freeglut.h. Installed MSYS2 UCRT64 freeGLUT 3.8.0 and re-ran successfully. MinGW covers legacy tests and golden export. Win64 Unreal compilation requires the Microsoft toolchain.

## Next three steps
1. Commit the Phase 5 work on phase/05-simulation and tag gate-05 (evidence below, 2026-11-25 Teach 2.0 section).
2. Read docs/06 and start Phase 6 (environment) on a phase/06 branch.
3. Re-check that DA_ArmConfig and M_Ghost, which are loaded by path, are cooked by package.ps1 (BACKLOG).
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
