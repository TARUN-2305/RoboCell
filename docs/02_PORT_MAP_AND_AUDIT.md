# 02: PORT MAP & SOURCE AUDIT

> The README was the only legacy material reviewed while writing this pack. Phase 0 must audit the real source.
> **If code and this document disagree, code wins; update this file and log it.**

## A. Phase 0 audit checklist (produce `docs/AUDIT_REPORT.md`)
For every file in `legacy/src` and `legacy/tests` record: purpose, public API, constants, hidden assumptions,
global state, units, angle conventions (deg/rad), known bugs/quirks, and the UE destination. Specifically verify:
- [ ] Constants: h=0.6, L1=2.0, L2=1.8, L3=0.6; k=400; force cap d≤0.12; smoothing 0.2/0.8; gripper grasp radius; bin/table/pillar AABBs
- [ ] Joint limits (are there any? if none, note it)
- [ ] IK: elbow-up uses the negative root; θ0=atan2(−z,x); wrist compensation φ; reachability bounds
- [ ] Smoothstep interpolation 3u²−2u³ and per-move durations
- [ ] Collision: ternary search; radius per link; "test before apply" gating; table check
- [ ] FSM transitions, timers, HALT/RECOVER semantics, how the operator patrol works
- [ ] Safety-zone geometry (cylinder? radius? height?), flashing and beep triggers
- [ ] Pick pass: palette indices, colour-ID encoding
- [ ] Each of the 28 checks: name, inputs, expected values, tolerance
- [ ] CLI flags (`--shot`, `--sim`, `--auto`, `--cam`, `--stereo`, `--bounds`, `--axes`, `--wire`, `--operator-in`, `--manual-hit`, `--pickview`, `--pick`, `--nohelp`, `--size`)
- [ ] Any quirk to **preserve** (Classic mode) vs **fix** (log it)
- [ ] Try building legacy (`build_vs.bat` / CMake) and running `RoboCellTests`. If it builds, **export golden fixtures** (see C). If not, derive from tests/README and log it.

## B. Module-by-module port map
| Legacy | Role | UE destination | Notes |
|---|---|---|---|
| `math/Vec3, Mat4` | column-major math | `RoboCellCore/Math` | Preserve float operations for Classic parity; adapter to FVector/FTransform |
| `arm/Arm` | hierarchy + FK | `RoboCellCore/Arm` + `ARoboCellArm` | Core computes; Actor poses meshes from core output |
| `arm/IK` | closed-form IK | `RoboCellCore/Arm/IK` | Classic already enforces limits and tries both elbows. Enhanced adds configuration and solution ranking |
| `arm/Behaviour` | pick-place FSM | `RoboCellCore/Arm/Behaviour` | New states in docs/05; Classic transitions retained |
| `physics/Collision` | capsule vs AABB | `RoboCellCore/Physics` | Plus env obstacle registry; optional UE trace cross-check |
| `physics/Force` | spring + smoothing | `RoboCellCore/Physics` | HUD bar + gamepad haptics |
| `Simulation.*` | per-frame update | `URoboCellSimSubsystem` (fixed 60 Hz step) | Decouple from render rate |
| `scene/Primitives` | GL primitives | UE static meshes / procedural meshes | Wireframe via view mode |
| `scene/Sierpinski` | recursive gasket | `RoboCellCore/Geometry` + `UProceduralMeshComponent` or `UDynamicMesh`, **cached per depth 0-4** | Depth selectable in Lab |
| `scene/Scene` display lists | perf demo | **Re-expressed**: Lab "Render cost" panel comparing individual actors vs instanced meshes vs merged mesh (`stat unit`) | `N`/`S` equivalents |
| `scene/Scene` pick pass | colour-ID picking | Line trace by channel for gameplay + **Custom Depth Stencil ID visualisation** for the `P` pick-buffer view | |
| `scene/Scene` safety cylinder (painter's sort) | translucent zone | Translucent material on mesh; document that UE sorts per-object; keep a Lab note on depth sorting | |
| `view/Camera` | 3 projections | Spring-arm orbit cam, ortho top cam, gripper cam (camera/scene-capture on gripper socket) | Near-plane `[ ]` demo via camera near clip override |
| `view/Camera` stereo | side-by-side VR | Lab "stereo" via two scene captures; real VR is Phase 9 (OpenXR) | |
| `view/Renderer` depth/back-face toggles (`D`,`X`) | teaching toggles | **Re-expressed**: Lab visualisations (Scene Depth buffer view, wireframe, two-sided/back-face material switch). Log exact equivalence. | UE cannot disable the depth buffer globally |
| `input/Input` | GLUT callbacks, menus | Enhanced Input + UMG; context menu → Lab panel | Key map in docs/08 |
| `raster/Raster2D, Clip2D` | DDA, Bresenham, circle, fills, clipping, window→viewport | `RoboCellCore/Raster` **ported verbatim** | CPU raster to a dynamic texture for the mini-map widget |
| `ui/Hud` etc. | HUD, matrices, force bar, mini-map | UMG (CommonUI) | Lab overlay panel + in-game HUD |
| `main.cpp` beep | sound | MetaSounds/SoundCue | |
| `tests/` (28) | self-tests | Automation Specs `RoboCell.Core.*` | Same names where possible |
| CLI `--shot` flags | report screenshots | `-RoboCellShot=...` handled by a GameInstance subsystem + screenshot API | Used for the visual verification protocol |
| `RoboCell_Presentation.pptx` | slides | `docs/legacy_presentation/` (read-only reference) | Don't edit |

## C. Golden fixtures (parity proof)
Create `Tools/legacy_export/` that compiles against `legacy/src/{math,arm,physics,raster}` and writes
`Content/RoboCell/Tests/golden/*.json`:
- FK tip + all link matrices for ≥50 joint vectors (include extremes)
- IK solutions for ≥300 targets (both elbows), including unreachable ones (expected failure)
- Bresenham/DDA/circle pixel lists for the 8 octants and a textbook case ((2,3)→(10,7))
- Clipping results (CS vs LB) for ≥100 segments; Sutherland–Hodgman polygons
- Collision distances for ≥50 capsule/AABB pairs
- Force smoothing trace over 100 steps
- FSM trace: state + joint angles every N ticks for a full 9-part run
Core tests load these and compare within tolerance (angles 1e-6 rad, positions 1e-6, pixel lists exact).

## D. Coordinate-frame adapter (single source of truth)
- Legacy/Core frame: **right-handed, Y-up, X right, −Z forward (OpenGL)**, unit = "legacy unit".
- UE frame: **left-handed, Z-up, X forward, Y right**, unit = cm.
- Conversion lives ONLY in `RoboCellCore/Frames.h` (+ `FRoboCellFrames` in the game module). Conceptual position map:
  `UE = (−z_gl, x_gl, y_gl) × LegacyUnitToCm`, a handedness-flipping map (det = −1), so rotations need careful
  conversion. **Do not hand-derive each case; write the adapter once and prove it with golden tests** (FK tip in
  legacy vs UE world position for the 50 fixtures; rotation direction of each joint).
- `LegacyUnitToCm` default **50** (reach ≈ 2.2 m). Pick the final value after auditing table/bin sizes; record in DECISIONS.
- All game code above Core talks UE units; Core never sees UE units.

## E. Re-expressed features (cannot be literal in UE): record exact equivalence in AUDIT_REPORT
Display lists, depth-buffer toggle, back-face-culling toggle, colour-ID pick buffer, stereo, immediate-mode
primitives, freeGLUT menus. Each needs: what the student learns, the UE-native demonstration, and a Lab-panel control.

## Source corrections at gate 00

The audited implementation includes terminal DONE, degree-based float math, fixed Classic joint limits, a grip opening scalar, and a seven-pitch search repeated for the alternate elbow. Force depth is bounded by the collision gate. The standalone spring calculation is uncapped. The visual safety cylinder has finite height while the safety test ignores height. See AUDIT_REPORT.md for exact thresholds, reset/landing behaviour, test locations and geometry.
