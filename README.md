# RoboCell Â· Operator Academy

RoboCell is a teaching simulator, not a validated industrial safety tool.

The playable reference is pinned in the legacy submodule. Clone with `git clone --recurse-submodules` or run `git submodule update --init`. See [the source audit](docs/AUDIT_REPORT.md) for the 28 original checks, behaviour corrections and golden fixtures.

The Unreal project targets UE 5.8.4 on Win64. Install VS 2022 with the C++ game workload, a supported v143 toolset and a Windows SDK. Set UE_ROOT if Unreal is outside the standard UE_5.8 launcher directory. From PowerShell run `./Tools/ci_local.ps1` to build the editor target, generate the test map and run the headless world checks and automation suite. Gate status is tracked in [PROGRESS](docs/PROGRESS.md).

## Play the Classic workcell

After building, run `./Tools/play.ps1` from PowerShell. Press **Space** to start or pause the nine-part sort. **C** cycles orbit, overhead and wrist-mounted views. Drag with the right mouse button to orbit or pan the overhead view. The wheel zooms.

Use **M** to cycle Manual, IK and Auto. In Manual, select a joint with **1–5** and move it with **Left/Right**. **G** opens or closes the gripper. In IK mode, click a part or a point on the table to target it and press **E** to change elbow preference. **R** resets the arrangement.
