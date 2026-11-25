# Phase 5 visual review

The Win64 D3D11 captures below cover motion, guards, traffic, conveyor feed, physical grasp and teach programs on Intel UHD. Reproduce a scene with Tools/shots.ps1 -Motion -Camera followed by its filename stem.

| Scene | Observed in the D3D11 capture |
|---|---|
| [Motion profile](GATE-05/Motion_Profile.png) | The arm is descending with the trapezoidal profile at 60% speed. Peak velocity reads 35 degrees/s and peak acceleration reads 207 degrees/s². The speed slider, joint matrices and mini-map are legible. |
| [Guard station](GATE-05/Guard_Station.png) | The first angle showed the rear of the panel. Moving the camera revealed the blue acknowledgement lamp, but the operator hid two buttons. Moving the operator aside in the capture exposed all three controls. |
| [Worker traffic](GATE-05/Worker_Traffic.png) | Reframing the shot exposed all three NPC workers, the player operator and the forklift. |
| [Teach ghost](GATE-05/Teach_Ghost.png) | The first framing hid the ghost behind the arm. The ghost pose was then set to base 50 deg, shoulder 45 deg and the real arm to base -60 deg. The translucent cyan ghost now reaches toward the parts, which stay visible through it. The teach panel shows Program Classic, Point 1/1, Loops 1, Speed 100% and Ghost shown. |
| [Conveyor feed](GATE-05/Conveyor_Feed.png) | A red part is visible on the belt approaching the pickup position. The headless simulation separately verifies the nine-part sort. |
| [Grasp cone](GATE-05/Grasp_Cone.png) | The fingers straddle the red part during GRASP. The green alignment outline is visible around its base, partly obscured by the part at contact. |
| [Program puzzle](GATE-05/Program_Puzzle.png) | The three-station route, draft angle and translucent arm are visible. The first capture showed ordinary manual controls and incorrectly labelled the ghost hidden. The revised HUD identifies the active ghost editor and shows waypoint editing shortcuts. |
