# Classic reference audit · 2026-11-22

Upstream commit `9ed27c009a46f647a1be83a8af4efafbdad299ba` is pinned by the legacy submodule. All 35 source files and both test files are covered below. The README names the contributors as Member A and Member B. The commit history identifies Tejasvi. Second contributor identity, permission and publication licence remain unconfirmed.

## Host and baseline

Windows 11 Home Single Language, build 26200. Unreal 5.8.4, CL 58902052, under C:\Program Files\Epic Games\UE_5.8. Windows SDK, MSVC and Visual Studio Installer were absent from standard installation locations. Git 2.54.0.windows.1, LFS 3.7.1. Workspace C:\Users\tarun\Downloads\UE (27 characters). Intel UHD Graphics, driver 32.0.101.7088, 8,268,902,400 bytes physical memory. Target Low at 1080p/30 fps on this host. High at 60 fps needs separate recommended-tier measurements. Budget at most eight shadow-casting dynamic lights in view on High. These are targets awaiting profiling.

MSYS2 UCRT64 GCC and freeGLUT 3.8.0 built the original test runner from unmodified translation units. The first build failed on GL/freeglut.h. Installing the missing development package resolved it. The test globals supply a silent beep. No GL window is needed for these tests.

## File destinations and contracts

Paired .h and .cpp entries cover the declaration and its implementation separately by role. Coordinates are float world units, Y up. Arm API angles are degrees and geometry helpers use radians internally. Timers use seconds. Raster coordinates are pixels starting at bottom left.

| Upstream file(s) | Public contract and state | Destination |
|---|---|---|
| src/App.h | App g owns arm, pose, operator, bins, parts, teach data, settings, counters and window | Core world state, runtime settings and view state |
| src/GLInclude.h | Windows include order and freeGLUT rendering dependency | Reference exporter only |
| src/main.cpp | Owns g, timers, cooldown, capture arguments, PPM row reversal and main loop | GameInstance, audio and capture runner |
| src/Simulation.h, src/Simulation.cpp | resetWorld, updateSimulation, commandIK, binBox, partGraspPoint, tryApplyAngles and armPoseCollides. Fixed update ordering below | Core simulation stepped by WorldSubsystem |
| src/math/Vec3.h | Float vectors, interpolation, angle conversion and clamp | Core/Math |
| src/math/Mat4.h | Column-major local and composite transforms, address col*4+row | Core/Math |
| src/arm/Arm.h, src/arm/Arm.cpp | State, limits, computeFK, armMoveTo, armInterpolate and drawArm. Grip is a linear opening | Core/Arm and arm Actor for drawing |
| src/arm/IK.h, src/arm/IK.cpp | solveIK, solveIKFlexible, ikResultText. Failed solutions leave output untouched | Core/Arm |
| src/arm/Behaviour.h, src/arm/Behaviour.cpp | Start/stop/update, collision callback, state labels. Tracks issued motion and retry count | Core/Arm |
| src/physics/Collision.h, src/physics/Collision.cpp | Segment/point distances, sphere/capsule/box and XZ safety predicates. Boxes use centre and half-extents | Core/Physics |
| src/physics/Force.h, src/physics/Force.cpp | updateForce and forceColour, smoothed state persists across calls | Core/Physics and HUD |
| src/raster/Raster2D.h, src/raster/Raster2D.cpp | RGB Canvas, DDA, Bresenham, midpoint circle, even-odd scanline and four-connected fills | Core/Raster, upload CPU buffer to texture |
| src/raster/Clip2D.h, src/raster/Clip2D.cpp | Region bits 1/2/4/8, CS/LB mutate endpoints, SH clips polygons, windowToViewport | Core/Raster |
| src/scene/Primitives.h, src/scene/Primitives.cpp | Boxes, wire boxes, axial cylinders, spheres, axes and grid. GLU quadric cached locally | Runtime mesh primitives and debug geometry |
| src/scene/Sierpinski.h, src/scene/Sierpinski.cpp | drawSierpinski(height,depth), four tetrahedra per subdivision, centroid sets outward winding | Core geometry and runtime mesh cache |
| src/scene/Scene.h, src/scene/Scene.cpp | Palette, display-list lifecycle, solid/pick passes, transparent zone and bounds. Global list base | Runtime scene, Lab render cost and stencil |
| src/view/Camera.h, src/view/Camera.cpp | Orbit, ortho top, gripper-relative eye and stereo offset. Camera owns view/projection inputs | Camera pawn and scene captures |
| src/view/Renderer.h, src/view/Renderer.cpp | Frame render and pickAt, depth readback/unprojection; stereo splits viewport | Runtime presentation and line trace |
| src/input/Input.h, src/input/Input.cpp | Registers callbacks/menus, mouse drag and pick, manual grip and teach actions mutate g | PlayerController, Enhanced Input and Lab panel |
| src/ui/Hud.h, src/ui/Hud.cpp | draw, insideMiniMap; persistent 260-square canvas, inset 18, margin 12. Map axes x and -z, counts accepted/cut/rejected | UMG HUD and Lab mini-map |
| tests/test_globals.cpp | Test-owned g, message assignment and silent playBeep | Isolated test world |
| tests/test_algorithms.cpp | CHECK increments pass/fail; main returns nonzero on failure. See check index below | Core, parity and simulation automation suites |

Build metadata comprises CMakeLists.txt, build_vs.bat, build_mingw.bat and .gitignore. README.md, RoboCell_Presentation.pptx and eight numbered PNGs in docs/screenshots stay in the pinned reference. The slide deck and images are visual reference material.

## Simulation findings

- Home is (0,75,-110,-55,1). Base height 0.6, link lengths 2/1.8/0.6. At 50 cm per unit the reach is 220 cm and table width is 450 cm. Preserve the five local/world matrices. Only four inputs rotate frames. Joint ranges in order are ±180°, −20°..160°, ±165°, ±135°, and 0..1.
- IK yaw is atan2(-z,x). Subtract the tool vector at pitch φ. The wrist distance must lie in [|L1−L2|+0.0001,L1+L2−0.0001]. Elbow-up uses −acos. Normalize φ−shoulder−elbow to ±180° before checking limits. Flexible IK tries −90° through 0° in 15° increments, then repeats with the other elbow.
- Time interpolation uses 3u²−2u³. Duration is max(minimum, maximum joint delta/100), weighting grip delta by 60. Default minimum 0.4 s, gripper-only FSM minimum 0.35 s.
- Candidate joints clamp before collision. Capsules have radii 0.15/0.12/0.09. Segment distance uses 40 ternary iterations. Test each link against pillars, bins and operator. Elbow/wrist surface clearances are 0.12/0.10. Tip may penetrate 0.12. Surface is y=0 for |x|,|z|≤4.5, else −2.5. Rejecting a pose preserves all prior angles. Count a collision on entry. Beep cooldown 0.7 s.
- Pillars (centre; half-extents) are ((−2,.7,2);(.35,.7,.35)) and ((1.2,.55,2.9);(.3,.55,.3)). Bin base centres (.3,0,−2.9), (−1.4,0,−2.6), (−2.6,0,−1.4). Add .2 to y for collision centre, half-extents (.42,.2,.42). Parts height .32, grasp point halfway up. Manual grip selects nearest within .3. Auto attaches the chosen part after arrival and dwell.
- Update order is cooldowns, operator patrol, safety halt, collision-gated interpolation, teach playback, FSM, FK, force, then falling/held parts. Force raw=400×penetration, smooth=.2×raw+.8×previous, values below .01 snap to zero. The movement gate enforces the penetration cap. The force function itself accepts larger input.
- Patrol ping-pongs from (5.5,−2.5,−4.5) to (2.8,−2.5,4.5) at .07 path lengths/s. Safety compares the footprint of the .6×3.4×.6 operator with a radius-4.1 circle regardless of height. The drawn wall runs from −2.49 to 1.6 and flashes at 250 ms half-period. Entry beeps. Exiting resumes an issued motion.
- IDLE chooses first eligible part. APPROACH +.6, DESCEND, GRASP at .15 opening and dwell >.15 s, LIFT +.8, TRANSFER to bin +1.1, RELEASE cycles four slots and layers, RETRACT home, IDLE. DONE means no eligible part remains. HALT retains issued state. RECOVER homes with grip preserved and retries. A collision during recovery or after three attempts stops auto. Pausing the FSM leaves already issued interpolation active. Falling accelerates at 9.8 units/s². Even an off-bin manual drop ends in PART_BIN on landing. Preserve these Classic quirks; use explicit Enhanced handling for drop scoring.
- RGB palette indices 0/1/2 are red/green/blue. True pick pass writes red-channel IDs 1+i for parts, 200 table, 201 floor, 0 occluders. Displayed pick colours differ. Capture accepts --shot, --sim, --auto, --cam, --stereo, --bounds, --axes, --wire, --operator-in, --manual-hit, --pickview, --pick X Y, --nohelp and --size WxH.

## Teaching demonstrations

| Legacy control and concept | Unreal Lab demonstration |
|---|---|
| N/S, geometry submission cost | Compare repeated actors, instancing and merged geometry with the 225-part stress scene |
| D, depth ordering | Show scene depth and explain per-pixel occlusion |
| X/W, winding and topology | Two-sided material switch and wireframe |
| P, indexed selection | Trace for selection and stencil ID display with the documented IDs |
| V, binocular projection | Side-by-side captures with eye offsets |
| Primitive and recursion controls | Inspect generated mesh edges and depth 0–4 |
| Right-click, event-driven menus | Lab panel with corresponding actions and visible state |

## Golden evidence

Tools/legacy_export/export.ps1 links the unmodified legacy translation units with the test globals. It emits Content/RoboCell/Tests/golden/classic.json. All expected values originate in upstream code. FK includes joint extremes and all ten matrices. IK evaluates both elbows for 350 targets including failures. CPU pixel sets, segment and polygon clipping, capsule distances, a 100-step force trace and the entire 60 Hz nine-part run are included. Replay at identical inputs, compare pixel sets and categorical outputs exactly, compare positions within 1e-6 legacy units and angles within 1e-6 radians after converting degrees. Legacy's looser random IK reconstruction test remains independent of these tolerances.

## Original check index

The source locations below resolve against the pinned commit. Each predicate is the exact acceptance condition. The containing function defines its input data and tolerances.

| Source line | Expected result from the original run |
|---|---|
| [test_algorithms.cpp L22](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L22) | FK: all joints 0 -> tip at (L1+L2+L3, h, 0) |
| [test_algorithms.cpp L25](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L25) | FK: shoulder 90 -> arm straight up |
| [test_algorithms.cpp L28](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L28) | FK: base +90 turns +X to -Z |
| [test_algorithms.cpp L58](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L58) | IK round trip: 300/300 random poses reproduced (worst error 1.16e-06) |
| [test_algorithms.cpp L61](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L61) | IK: target beyond L1+L2 is unreachable |
| [test_algorithms.cpp L63](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L63) | IK: part at (2.6, 0.16, 0) reachable from above |
| [test_algorithms.cpp L65](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L65) | IK: gripper pitch is -90 (pointing down) |
| [test_algorithms.cpp L87](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L87) | Bresenham: gap-free in all 8 octants, endpoints included |
| [test_algorithms.cpp L95](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L95) | DDA: one pixel per step along the major axis |
| [test_algorithms.cpp L103](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L103) | Bresenham trace (2,3)->(10,7) = y 3,3,4,4,5,5,6,6,7 |
| [test_algorithms.cpp L112](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L112) | Midpoint circle: 8-way symmetric |
| [test_algorithms.cpp L116](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L116) | Flood fill (4-conn.) stays inside the circle |
| [test_algorithms.cpp L124](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L124) | Boundary fill fills exactly the 19x14 interior |
| [test_algorithms.cpp L129](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L129) | Scan-line fill: 10x10 square -> 100 pixels |
| [test_algorithms.cpp L150](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L150) | Cohen-Sutherland and Liang-Barsky agree on 7 test lines |
| [test_algorithms.cpp L151](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L151) | Cohen-Sutherland region code for (-1,11) = TOP\|LEFT (1001) |
| [test_algorithms.cpp L158](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L158) | Sutherland-Hodgman: triangle over a corner -> 5 vertices, all inside |
| [test_algorithms.cpp L161](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L161) | Window-to-viewport: window centre -> viewport centre |
| [test_algorithms.cpp L166](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L166) | Capsule passing 0.1 from a face collides (r=0.2) |
| [test_algorithms.cpp L167](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L167) | Capsule 0.5 away does not collide |
| [test_algorithms.cpp L168](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L168) | Segment-AABB distance to a corner = sqrt(2) |
| [test_algorithms.cpp L170](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L170) | Safety circle detects operator at x=4.2 |
| [test_algorithms.cpp L176](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L176) | Home pose is collision free |
| [test_algorithms.cpp L192](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L192) | Auto pick-and-place sorts all parts: 9/9 in bins, 9 in the right bin, 0 collisions |
| [test_algorithms.cpp L205](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L205) | Operator in zone -> arm halted, FSM in HALT |
| [test_algorithms.cpp L208](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L208) | Operator leaves -> FSM resumes |
| [test_algorithms.cpp L221](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L221) | Manual drive into pillar is blocked, gripper link flagged red |
| [test_algorithms.cpp L227](https://github.com/Tejasvi-hegde/robotic_arm/blob/9ed27c009a46f647a1be83a8af4efafbdad299ba/tests/test_algorithms.cpp#L227) | Force F=k*d = 400*0.05 = 20, smoothed converges |
