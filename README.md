# RoboCell · Operator Academy

RoboCell is a teaching simulator, not a validated industrial safety tool.

The playable reference is pinned in the legacy submodule. Clone with `git clone --recurse-submodules` or run `git submodule update --init`. See [the source audit](docs/AUDIT_REPORT.md) for the 28 original checks, behaviour corrections and golden fixtures.

The Unreal project targets UE 5.8.4 on Win64. Install VS 2022 with the C++ game workload, a supported v143 toolset and a Windows SDK. Set UE_ROOT if Unreal is outside the standard UE_5.8 launcher directory. From PowerShell run `./Tools/ci_local.ps1` to build the editor target, generate the test map and run the headless world checks and automation suite. Gate status is tracked in [PROGRESS](docs/PROGRESS.md).

## Play *Order No. 1* (nights 1–3)

The game in progress (design: [docs/12](docs/12_GAME_DESIGN.md)). Run `./Tools/play.ps1 -Game`. You are the night keeper at Meridian Works: one arm, a hopper of toys and an order box.

You start on foot in the hall. Walk to the controls desk at the corner of the cell (its stack light and screen glow; a small CONTROLS label shows while it is in sight) and press **E** to take the controls. The desk's joystick, grip button and stack light follow what the claw does, and its screen shows the order. **Tab** or **Esc** steps away from the desk. Press **E** in front of the order board to read M.'s notes. The staff door in the south wall leads outside; a fence runs round the site.

| Key (on foot) | Action |
|---|---|
| W/A/S/D (left stick) | Walk, relative to the camera |
| Shift (left stick click) | Run |
| Mouse (right stick) | Look |
| Wheel | Camera distance |
| Space (A) | Jump; close a card |
| E (X) | Use the controls desk, read the board (A/D turn the notes), read the mail at the post terminal by the dock (A/D turn the letters), or sleep at the cot after the shift |

**The clock.** A whole day takes 20 minutes of play; the time is in the top-left panel, on the desk's screen and on the clock on the hall's north wall. You wake at 18:30. The shift starts by itself at 20:00 (or earlier: Space at the desk) and ends at 04:00, with the night's target of boxes; if the clock runs out first, the receipt prints with what you packed. After the shift you are off duty: roam the factory, or sleep in the cot by the west wall (E), which takes you to 18:30 the next evening. Space on the receipt at the desk sleeps too. Stay up and the next night begins at 18:30 anyway. The sun rises at 06:00 and sets at 18:00.

**The lorry and the mail.** At 19:00 each evening the lorry backs up to the dock with the night's post: an order letter from each shop and any notes from M. Read them at the post terminal beside the dock (E, then A/D): each order joins tonight's list and each note goes up on the board. The desk can start the shift early once the post is read; at 20:00 anything unread is opened for you. Packed boxes ride a belt to the dock and an empty box comes back on the other belt; the lorry takes the waiting boxes at its next visit.

**The hall wakes up.** Three lines of arms stand dark in the hall: blocks east of the cell, balls in the west, a stacker in the south bay. Each wakes with a note from M. (the first on night 1's first box) and works through the shift with you. Outside the fence there are fields, a village with lit windows, a farm, a railway bridge and hills.

**Saving.** The game saves as you play (each box, each letter read, each new night, and every half hour on the clock) and when you quit, to `Saved/SaveGames/OrderNo1.json`; starting it again carries on where you were. The box on the bench starts again empty. `./Tools/play.ps1 -Game -NewGame` starts over and keeps the old save as `OrderNo1.previous.json`. A save the game cannot read is kept aside as `OrderNo1.unreadable.json` and a new game starts.

Each night:
1. **The morning ritual.** The lamp clicks on, the camera passes the order board (the child's letter and M.'s notes), then the old arm plays the start of Program 001. Press Space to skip it.
2. **The shift.** Pack the night's boxes; the ticket says which box of the night you are on.
3. **The evening receipt.** It shows boxes, stars, earnings and the arm's power bill, and some nights a page from the founder's notebook. Open the workbench (B) if you like, then press Space to start the next night.

Toys, the box and the claw are solid: lower the open jaws off-centre and a finger rests on top of the toy, so lift, line up and lower again. Balls arrive on night 2, along with V-jaws on the workbench. Rubber ducks come from night 4 and plush bears from night 10. Nothing earns while the game is closed, and nothing can be lost.

**Names.** On night 1, after the job listing, you write your name on your badge; on night 3 you name the arm (M. called it Moth). Type and press Enter, or Esc to keep the suggestion. Your name appears on the panel, the receipt and the shops' letters.

**The teach pendant.** On night 3 M. leaves the teach pendant in the desk drawer. At the desk, **P** marks a waypoint where the claw is now: its position, the turn of the jaws, and whether they are closed. **Enter** plays the program during the shift: the claw goes from waypoint to waypoint and opens or closes its jaws where you recorded it. The waypoints show as numbers on the bench (green where the jaws are closed). A useful first program: grab a toy yourself, then mark a point high over the box (jaws closed), mark the same point after letting go (jaws open), and one back over the hopper; from then on, grab a toy and press Enter to have the arm carry it. Touch the stick or press Space and you have the controls back. From night 4, **[** and **]** set how many times it runs and **-** and **=** its speed; at 25% it moves as gently as Shift, which wobbly toys need. On a gamepad: d-pad up marks, right plays or stops, down undoes, left changes the speed, Y the loops.

| Key (at the desk) | Action |
|---|---|
| W/A/S/D (left stick) | Move the claw along the bench. In the home view (from the side: box on the left, hopper on the right) W is away from you, S toward you, A toward the box side, D toward the hopper side. Fixed to the bench, so orbiting never changes them; the letters are drawn on the bench around the claw |
| Q / E (triggers) | Lower / raise |
| R / F (shoulders) | Turn the jaws |
| Space, G, left click (A) | Grip / release. Outside the shift: close a card, skip the ritual, start the next night |
| Shift | Gentle: slow, careful moves (wobbly toys need it) |
| B | Workbench: 1 buys rubber pads, 2 buys V-jaws (from night 2) |
| T | Swap tool (once you own V-jaws) |
| Right-drag / wheel | Orbit / zoom the camera |
| Middle-drag (or Ctrl + right-drag) | Pan the camera over the bench |
| Home | Back to the home view |
| C | Camera: orbit, overhead, wrist |
| Tab / Esc | Step away from the desk |
| P (d-pad up) | Teach pendant, from night 3: mark a waypoint |
| Enter (d-pad right) | Play the program, or stop it |
| Backspace (d-pad down) | Remove the last waypoint (Shift+Backspace: all of them) |
| [ / ] (Y) and - / = (d-pad left) | Loops and speed, from night 4 |

While you hold a toy, a plumb line and an outline show where it would land; the box rim lights green, and the panel says "Over the box", when a drop now lands in the box. The ring under the claw shows the grip you would get: green is secure, amber is wobbly, red slips. The top-right panel says why (centre, angle, tool). Pack the box to match the order ticket. Watch the board by the cell.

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

