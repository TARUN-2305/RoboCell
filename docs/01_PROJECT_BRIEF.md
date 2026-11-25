# 01: PROJECT BRIEF

## User-supplied facts (USER: fill these in before starting; Codex must verify them in Phase 0)
```
OS                     : Windows 11 Home Single Language, build 26200
Unreal Engine version  : 5.8.4 (CL 58902052)
UE install path        : C:\Program Files\Epic Games\UE_5.8
Visual Studio          : VS / MSVC / Windows SDK not detected
GPU / RAM              : Intel UHD Graphics / 7.70 GiB visible RAM
Repo path              : C:\Users\tarun\Downloads\UE
Git LFS installed      : yes, 3.7.1
Web access for Codex   : upstream Git fetch succeeded with approval
Target players         : students + hobbyists, keyboard/mouse first, gamepad supported
Max tolerated scope    : full plan (Phases 1-8); Phase 9 optional
Credits                : CS373IA team of two. Commit author Tejasvi. Second name and teammate agreement unverified.
```

## What the legacy project is (from its README)
RoboCell is a CS373IA Computer Graphics & VR mini-project (team of 2): a **5-DOF industrial robot arm** in a
workcell, C++17 + classic OpenGL + freeGLUT. The arm picks coloured **Sierpinski-pyramid** parts off a table
and sorts them into matching bins. Pitch: *an operator-training and safety simulator for industrial robot
workcells.*

Capabilities that MUST survive the port (full detail in `docs/02`):
- 5 joints (base, shoulder, elbow, wrist, gripper), manual joint control, forward kinematics
- Closed-form inverse kinematics (click a target; elbow-up/down; reach check; "Target unreachable")
- Autonomous pick-and-place FSM (IDLE→APPROACH→DESCEND→GRASP→LIFT→TRANSFER→RELEASE→RETRACT, + HALT, RECOVER)
- Collision detection (link capsules vs AABBs, table check), red links, blocked motion, tested before applying a step
- Safety zone: arm freezes when the operator enters; flashing red zone; beep; resume on exit; operator patrol
- Contact-force bar (F = k·d, smoothed)
- Teach mode (record / play / clear waypoints)
- Cameras: orbit, top (orthographic), gripper cam; stereo "VR" view
- Syllabus visualisations: DDA / Bresenham / midpoint circle, scan-line / boundary / flood fill, window-to-viewport,
  Cohen-Sutherland / Liang-Barsky / Sutherland-Hodgman clipping on a **mini-map**, HUD with live 3×3 / 4×4 matrices,
  reach rings, colour-ID pick buffer, depth-buffer / back-face toggles, display-list vs immediate FPS stress test
- 28 algorithm self-tests; CLI screenshot flags

## What we are building
A **vertical slice → full game** in Unreal Engine 5, in three layers:

1. **Faithful port** (Phases 2-4): same behaviour, proven by tests with golden values from the legacy code.
2. **Better simulation** (`docs/05`): joint limits, swept collision, self-collision, two-tier safety zones,
   E-stop, light curtain, speed override, energy model, conveyor feed, etc.
3. **Game + world** (`docs/06`, `docs/07`, `docs/08`): a full factory environment around the cell, a
   cozy story-driven game, *Order No. 1* (docs/12): you reopen a toy factory grab by grab, automate the arm, and
   discover the order that never shipped. The robotics and CG concepts are taught through the upgrades and the
   founder's notebook, the original syllabus stays in RoboCell Lab, and UI/audio/VFX are polished.

## Pillars (use these to settle design arguments)
1. **Learn by doing**: every mechanic teaches a real robotics/CG/safety concept. The automation upgrades *are* the curriculum, and RoboCell Lab keeps the theory overlays.
2. **The grab is the game; calm by default**: one satisfying, honest grab, repeated and upgraded. No timers or lost progress. Safety has consequences only where the story earns them (docs/12 §15).
3. **Readable at a glance**: clear colours, silhouettes, signage and feedback. The player always knows why something slipped or why the day ended.
4. **Believable place**: the cell sits inside a lived-in factory, not a grey void.
5. **Reproducible**: the whole project rebuilds from the repo with scripts; no manual editor-only steps.

## Non-goals
- Not a validated safety tool (keep disclaimer). Real standards (e.g. ISO 10218, ISO/TS 15066 on collaborative
  operation) are *inspiration* for mechanics, not claims of compliance.
- No multiplayer/online backend in Phases 1-8. Leaderboards are local (+ optional export file).
- No generative-AI-produced art/audio shipped without a recorded licence (see docs/11).

## Requirement IDs (the final report must map each to evidence)
| ID | Requirement |
|----|-------------|
| R1 | Every legacy feature present or explicitly re-expressed (docs/02 table) |
| R2 | All 28 legacy checks ported + new tests; all green |
| R3 | Simulation improvements in docs/05 implemented (or logged as deferred with reason) |
| R4 | Factory environment per docs/06, incl. surroundings (hall, dock, yard, control room, neighbouring cells, dynamic props) |
| R5 | Game per docs/12 (*Order No. 1*): grab and grip model, toys and tools, orders and economy, automation arc, the 20-day three-act story with the Order No. 1 ending, saves and replays, RoboCell Lab |
| R6 | UI/UX/audio/VFX per docs/08 |
| R7 | Performance targets met (docs/10) |
| R8 | Packaged Windows build passes the smoke test |
| R9 | Docs, README, CHANGELOG, KNOWN_ISSUES, credits, licence ledger complete |
