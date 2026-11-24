# RoboCell · Operator Academy

RoboCell is a teaching simulator, not a validated industrial safety tool.

The playable reference is pinned in the legacy submodule. Clone with `git clone --recurse-submodules` or run `git submodule update --init`. See [the source audit](docs/AUDIT_REPORT.md) for the 28 original checks, behaviour corrections and golden fixtures.

The Unreal project targets UE 5.8.4 on Win64. Install VS 2022 with the C++ game workload, a supported v143 toolset and a Windows SDK. Set UE_ROOT if Unreal is outside the standard UE_5.8 launcher directory. From PowerShell run `./Tools/ci_local.ps1` to build the editor target, generate the test map and run the headless world checks and automation suite. Gate status is tracked in [PROGRESS](docs/PROGRESS.md).

## Play the Classic workcell

After building, run `./Tools/play.ps1` from PowerShell. Press **Space** to start or pause the nine-part sort. **C** cycles orbit, overhead and wrist-mounted views. Drag with the right mouse button to orbit or pan the overhead view. The wheel zooms.

Use **M** to cycle Manual, IK and Auto. In Manual, select a joint with **1�5** and move it with **Left/Right**. **G** opens or closes the gripper. In IK mode, click a part or a point on the table to target it and press **E** to change elbow preference. **R** resets the arrangement.

## Explore the Lab

Press **H** or **F1** to see the selected joint matrices and the software mini-map. **F2** changes the line algorithm, **F3** changes the clipping algorithm, **−/=** zoom and **Shift + arrows** pan. The three counters show which segments were accepted, clipped or rejected.

During a sort, walk the operator with **I/J/K/L** or press **O** to start patrol. With the safety zone enabled, entry halts the arm and exit resumes its move. **Z** toggles the zone. In Manual mode use **T** to record a pose, **Y** to play the sequence and **U** to clear it. **F5** saves the sequence to `Saved/Programs/Classic.json` and **F9** reloads it.

**D** shows depth, **P** shows picking IDs and **W** selects wireframe. **X** switches front-only and two-sided parts. **V** selects a stereo pair. **S** adds 225 pyramids and **N** cycles individual actors, instancing and one merged mesh. **A/B** toggle joint axes and bounds, **F** toggles lighting, and **[ or ]** adjusts the perspective near plane.

In the Lab, **F4** toggles configured joint limits while the arm is idle. **F6** cycles bounded trapezoidal, S-curve and smoothstep moves, then restores Classic motion. Drag the speed slider to set 10–100 percent with a bounded profile. **F7** enables automatic elbow selection and **E** returns to manual elbow selection. **F8** toggles near-limit and singularity warnings.
With the Lab open, **6** toggles swept collision checks, **7** toggles non-adjacent link self-collision, and **8** includes scene actors tagged RoboCell.Obstacle in collision checks.

The Lab also supports **9** for contact feedback and **0** to cycle between zero and three additional workers. A forklift follows the vehicle aisle while traffic is active. **F10** enables a slow zone around the stop zone. **F11** enables the light curtain and door interlock. The semicolon key operates the door, the apostrophe toggles the event log, and backslash operates the simulated bypass.

Press **End** to latch the simulated E-stop. Once the guarded area is clear, use **Home** to release it, **Insert** to acknowledge and **Enter** to resume. The red, blue and green station buttons also accept clicks when the operator is within reach. The HUD shows the most recent logged event and its simulation time.
