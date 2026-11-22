# Classic regression coverage

The original predicates run inside the six indicated Unreal automation tests. The 2026-11-22 editor report in Saved/Automation/18657db1-39b8-4c5d-9434-af2e6fbe8758 records all six groups green.

| Upstream check | Unreal automation test | Result |
|---|---|---|
| FK: all joints 0 -> tip at (L1+L2+L3, h, 0) | RoboCell.Core.Classic.FK | Pass |
| FK: shoulder 90 -> arm straight up | RoboCell.Core.Classic.FK | Pass |
| FK: base +90 turns +X to -Z | RoboCell.Core.Classic.FK | Pass |
| IK seeded pose round trip | RoboCell.Core.Classic.IK | Pass |
| IK: target beyond L1+L2 is unreachable | RoboCell.Core.Classic.IK | Pass |
| IK: part at (2.6, 0.16, 0) reachable from above | RoboCell.Core.Classic.IK | Pass |
| IK: gripper pitch is -90 (pointing down) | RoboCell.Core.Classic.IK | Pass |
| Bresenham: gap-free in all 8 octants, endpoints included | RoboCell.Core.Classic.Raster | Pass |
| DDA: one pixel per step along the major axis | RoboCell.Core.Classic.Raster | Pass |
| Bresenham trace (2,3)->(10,7) = y 3,3,4,4,5,5,6,6,7 | RoboCell.Core.Classic.Raster | Pass |
| Midpoint circle: 8-way symmetric | RoboCell.Core.Classic.Raster | Pass |
| Flood fill (4-conn.) stays inside the circle | RoboCell.Core.Classic.Raster | Pass |
| Boundary fill fills exactly the 19x14 interior | RoboCell.Core.Classic.Raster | Pass |
| Scan-line fill: 10x10 square -> 100 pixels | RoboCell.Core.Classic.Raster | Pass |
| Cohen-Sutherland and Liang-Barsky agree on 7 test lines | RoboCell.Core.Classic.Clip | Pass |
| Cohen-Sutherland region code for (-1,11) = TOP\|LEFT (1001) | RoboCell.Core.Classic.Clip | Pass |
| Sutherland-Hodgman: triangle over a corner -> 5 vertices, all inside | RoboCell.Core.Classic.Clip | Pass |
| Window-to-viewport: window centre -> viewport centre | RoboCell.Core.Classic.Clip | Pass |
| Capsule passing 0.1 from a face collides (r=0.2) | RoboCell.Core.Classic.Collision | Pass |
| Capsule 0.5 away does not collide | RoboCell.Core.Classic.Collision | Pass |
| Segment-AABB distance to a corner = sqrt(2) | RoboCell.Core.Classic.Collision | Pass |
| Safety circle detects operator at x=4.2 | RoboCell.Core.Classic.Collision | Pass |
| Home pose is collision free | RoboCell.Core.Classic.Simulation | Pass |
| Autonomous sort places all parts in matching bins | RoboCell.Core.Classic.Simulation | Pass |
| Operator in zone -> arm halted, FSM in HALT | RoboCell.Core.Classic.Simulation | Pass |
| Operator leaves -> FSM resumes | RoboCell.Core.Classic.Simulation | Pass |
| Manual drive into pillar is blocked, gripper link flagged red | RoboCell.Core.Classic.Simulation | Pass |
| Force F=k*d = 400*0.05 = 20, smoothed converges | RoboCell.Core.Classic.Simulation | Pass |

Golden suite: RoboCell.Parity.ClassicFixtures passed. See the Gate 02 evidence in docs/PROGRESS.md.
