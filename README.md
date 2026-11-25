# RoboCell · Operator Academy

RoboCell is a teaching simulator, not a validated industrial safety tool.

The playable reference is pinned in the legacy submodule. Clone with `git clone --recurse-submodules` or run `git submodule update --init`. See [the source audit](docs/AUDIT_REPORT.md) for the 28 original checks, behaviour corrections and golden fixtures.

The Unreal project targets UE 5.8.4 on Win64. Install VS 2022 with the C++ game workload, a supported v143 toolset and a Windows SDK. Set UE_ROOT if Unreal is outside the standard UE_5.8 launcher directory. From PowerShell run `./Tools/ci_local.ps1` to build the editor target, generate the test map and run the headless world checks and automation suite. Gate status is tracked in [PROGRESS](docs/PROGRESS.md).

## Play *Order No. 1* (nights 1–3)

The game in progress (design: [docs/12](docs/12_GAME_DESIGN.md)). Run `./Tools/play.ps1 -Game`. You are the night keeper at Meridian Works: one arm, a hopper of toys and an order box.

Each night:
1. **The morning ritual.** The lamp clicks on, the camera passes the order board (the child's letter and M.'s notes), then the old arm plays the start of Program 001. Press Space to skip it.
2. **The shift.** Pack the night's boxes; the ticket says which box of the night you are on.
3. **The evening receipt.** It shows boxes, stars, earnings and the arm's power bill, and some nights a page from the founder's notebook. Open the workbench (B) if you like, then press Space to start the next night.

Balls arrive on night 2, along with V-jaws on the workbench. On night 3 the dock opens and the truck comes in the evening. Nothing earns while the game is closed, and nothing can be lost. Night progress is not saved yet: closing the game starts again at night 1.

| Key | Action |
|---|---|
| W/A/S/D (left stick) | Move the claw, relative to the camera |
| Q / E (triggers) | Lower / raise |
| R / F (shoulders) | Turn the jaws |
| Space, G, left click (A) | Grip / release. Outside the shift: close a card, skip the ritual, start the next night |
| Shift | Gentle: slow, careful moves (wobbly toys need it) |
| B | Workbench: 1 buys rubber pads, 2 buys V-jaws (from night 2) |
| T | Swap tool (once you own V-jaws) |
| C / right-drag / wheel | Camera, orbit, zoom |

The ring under the claw shows the grip you would get: green is secure, amber is wobbly, red slips. The top-right panel says why (centre, angle, tool). Pack the box to match the order ticket. Watch the board by the cell.

## Play the Classic workcell

After building, run `./Tools/play.ps1` from PowerShell. Press **Space** to start or pause the nine-part sort. **C** cycles orbit, overhead and wrist-mounted views. Drag with the right mouse button to orbit or pan the overhead view. The wheel zooms.

Use **M** to cycle Manual, IK and Auto. In Manual, select a joint with **1–5** and move it with **Left/Right**. **G** opens or closes the gripper. In IK mode, click a part or a point on the table to target it and press **E** to change elbow preference. **R** resets the arrangement.

## Explore the Lab

Press **H** or **F1** to see the selected joint matrices and the software mini-map. **F2** changes the line algorithm, **F3** changes the clipping algorithm, **−/=** zoom and **Shift + arrows** pan. The three counters show which segments were accepted, clipped or rejected.

During a sort, walk the operator with **I/J/K/L** or press **O** to start patrol. With the safety zone enabled, entry halts the arm and exit resumes its move. **Z** toggles the zone. In Manual mode use **T** to record a pose, **Y** to play the sequence and **U** to clear it. **F5** saves the program to `Saved/Programs/<name>.json` (the default name is Classic) and to a SaveGame slot, and **F9** reloads it.

**D** shows depth, **P** shows picking IDs and **W** selects wireframe. **X** switches front-only and two-sided parts. **V** selects a stereo pair. **S** adds 225 pyramids and **N** cycles individual actors, instancing and one merged mesh. **A/B** toggle joint axes and bounds, **F** toggles lighting, and **[ or ]** adjusts the perspective near plane.

In the Lab, **F4** toggles configured joint limits while the arm is idle. **F6** cycles bounded trapezoidal, S-curve and smoothstep moves, then restores Classic motion. Drag the speed slider to set 10–100 percent with a bounded profile. **F7** enables automatic elbow selection and **E** returns to manual elbow selection. **F8** toggles near-limit and singularity warnings.
With the Lab open, **6** toggles swept collision checks, **7** toggles non-adjacent link self-collision, and **8** includes scene actors tagged RoboCell.Obstacle in collision checks.

The Lab also supports **9** for contact feedback and **0** to cycle between zero and three additional workers. A forklift follows the vehicle aisle while traffic is active. **F10** enables a slow zone around the stop zone. **F11** enables the light curtain and door interlock. The semicolon key operates the door, the apostrophe toggles the event log, and backslash operates the simulated bypass.

Press **End** to latch the simulated E-stop. Once the guarded area is clear, use **Home** to release it, **Insert** to acknowledge and **Enter** to resume. The red, blue and green station buttons also accept clicks when the operator is within reach. The HUD shows the most recent logged event and its simulation time.
With the Lab open and the cell reset, **comma** switches between the Classic tray and the indexed conveyor. **Period** toggles the colour scan. The arm waits for a part to reach pickup and confirms its landing after release.

With the Lab open, **numpad multiply** toggles physical grasps and Chaos drops while the cell is idle. The cone turns green when a part is within grasp tolerance. Bin counts update after the part settles. **Slash** displays the joint energy estimate. With the conveyor active, **Tab** selects a fault, **F12** queues it and **Backspace** attempts recovery.

With the Lab open, Teach 2.0 edits the program. **Ctrl+Up/Down** selects a waypoint. **Shift+T** replaces the selected waypoint with the current pose, **Shift+U** deletes it and **Shift+Y** moves to it alone. **Ctrl+= / Ctrl+-** sets the loop count (1–9) and **Ctrl+Left/Right** sets playback speed (25–100 percent). **Q** shows a translucent ghost arm at the selected waypoint. Rename a program from the console with `RoboCellRename <name>`.

**Ctrl+T** records telemetry (joint angles, contact force, FSM state and events, the latest 60 seconds by default), and **Ctrl+E** exports it to `Saved/Telemetry/*.csv`. **Ctrl+R** starts and stops recording a replay. **Ctrl+Space** plays it back from the recorded starting state, ignores live input, and reports whether the result matched the recording exactly.
Program puzzles open in the Lab with Ctrl+Q (two stations) or Ctrl+Shift+Q (three stations). Left/right turns the ghost base by two degrees. Press T at each requested angle, then Y to run the taught route. Ctrl+Q returns to the previous Lab program.
Normal play starts with the Enhanced workcell. In the Lab, Ctrl+M restarts an idle cell with the other preset and keeps the current teach program. Add -Classic to the launch command to start directly in Classic.

## Explore the factory

`./Tools/factory.ps1` regenerates the factory campus (hall, fenced cell, neighbouring cells, storage, crane, mezzanine control room, loading dock and yard). To play it, run Unreal with the map `/Game/RoboCell/Maps/L_Factory_Persistent` and optionally `-Theme=Night` or `-Theme=Rain`. In the factory, **Tab** toggles first-person walking. Use **W/A/S/D** to move on the walkable floor and drag with the right mouse button to look. `./Tools/shots.ps1 -Factory` renders the eight review camera marks and `./Tools/perf.ps1` measures frame time at 1080p Low.

