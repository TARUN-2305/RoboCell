# Gate 04 GPU review

The review set uses the Win64 Development Editor, D3D11, Intel UHD and 1280 × 720. Run `Tools/shots.ps1 -Lab` to reproduce the images. Frame rates in the HUD are single-frame samples.

| Legacy demo | Observed result |
|---|---|
| Orbit, manual joints, IK and the sort | Gate 03 orbit, overhead and gripper images show the cell. The Phase 4 world run checks a manual joint step, a reachable and an unreachable IK target, and nine matching parts in the three bins. Local and world matrices are visible on the left in the Lab. |
| Operator entry | [Safety](GATE-04/Lab_Safety.png) shows the halted Auto cycle, red boundary, operator on the map and safety-stop message. The Classic operator walks at floor height, so the bench occludes its lower body during a breach. The smoke run checks that the arm freezes, resumes and supports patrol. Captures use muted sound. |
| Pillar contact | [Collision](GATE-04/Lab_Collision.png) shows the wrist blocked at the pillar, the collision message, joint axes and obstacle bounds. |
| Depth and picking | [Depth](GATE-04/Lab_Depth.png) shows the near arm and bench as dark silhouettes against the lighter distant floor. [Picking IDs](GATE-04/Lab_Pick.png) separates parts, bench and floor via the custom stencil. |
| Primitive rendering | The first wireframe capture still had solid surfaces. [Revised wireframe](GATE-04/Lab_Wire.png) shows the triangles on the arm, bowls and gaskets after setting the viewport mode. [Two-sided parts](GATE-04/Lab_BackFaces.png) shows both sides enabled. From outside a closed tetrahedron the silhouette stays the same. |
| Stereo | The first capture showed only the underlying orbit view. [Revised stereo](GATE-04/Lab_Stereo.png) shows two distinct eye views after opaque compositing. The Lab HUD covers part of each eye and can be hidden with H. |
| Submission cost | The floor grid is visible in [individual actor](GATE-04/Lab_Actors.png), [instanced](GATE-04/Lab_Instances.png) and [merged](GATE-04/Lab_Merged.png) modes. S toggles the same 225 gaskets across modes. |
| Table contact | [Force gauge](GATE-04/Lab_Contact.png) shows 28.3 N after fourteen manual shoulder decrements from the home pose. |
| Clipping | [Zoomed mini-map](GATE-04/Lab_MapDetail.png) shows DDA and Liang–Barsky with 11 in, 8 cut and 44 out. The default home view shows 59 in, 0 cut and 4 out. |
