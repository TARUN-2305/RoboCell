# 08: UI/UX, CONTROLS, AUDIO, VFX (Phase 8)

## Screens (UMG + CommonUI; all navigable by keyboard/mouse/gamepad)
Boot splash (disclaimer: *teaching simulator, not a validated industrial safety tool*) · Main menu · Mode select ·
Academy list/lesson · Shift select (map of zones, stars) · **Order ticket briefing** · In-game HUD · Pause · **Debrief** (score breakdown, safety log timeline, tips, unlocks, replay/retry/next) ·
Profile (rank, XP, perks) · Achievements · Leaderboards · Lab panel · Settings (Graphics, Audio, Controls/rebind, Accessibility, Gameplay) · Credits & licences.

## In-game HUD (layout rules)
- Top-left: shift timer, order progress (icons per colour), score + combo multiplier.
- Top-right: safety status (stack-light style), speed override, mode (Manual/IK/Auto), camera.
- Bottom-left: selected joint + angle, gripper state, FSM state. Bottom-centre: contextual key hints (change with state).
- Bottom-right: **force bar**, energy gauge. Score feed (right edge) shows +/- events with reasons.
- Alerts: banner + sound + beacon for incidents; required response shown ("Press E-STOP", "Acknowledge restart").
- **Lab overlay** (toggle `H`/F1): 3×3 and 4×4 matrices for the selected joint, mini-map with clipping counters (in/cut/out), reach rings, algorithm selectors, render-cost panel, telemetry export.
- Everything scalable (UI scale 75-150 %), safe-zone aware, readable in all themes.

## Controls (Enhanced Input; every action rebindable; contexts: Controller, Operator, Menu, Lab)
| Legacy | New default (KB/M) | Gamepad |
|---|---|---|
| Right-click menu | **Esc** pause / **F1** Lab panel | Start / Select |
| Left-drag orbit | Hold RMB or LMB-drag orbit (setting) | Right stick |
| Left-click pick/IK target | LMB | A on reticle |
| Wheel/PgUp/PgDn zoom | Wheel / PgUp/PgDn | Triggers |
| **M** mode | M | Y |
| **Space** auto start/pause | Space | X |
| 1-5, ↑↓ joint select; ←→ rotate | 1-5, ↑↓; ←→ | D-pad / left stick |
| **G** gripper | G | RB |
| **E** elbow up/down | E | LB |
| **C** camera cycle | C | R3 |
| **V** stereo (Lab) | V | — |
| `[` `]` near clip (Lab) | `[` `]` | — |
| **I J K L** move operator / **O** patrol | IJKL (Controller ctx) · WASD + mouse (Operator ctx) · O | — |
| **Z** safety zone | Z (Lab/Sandbox only) | — |
| T / Y / U teach | T / Y / U | Lab menu |
| W B A | W (wireframe), B (bounds), A (axes) | Lab |
| D X P F N S | Lab panel toggles (depth view, back-face, pick-ID, lighting, display mode, stress test) | Lab |
| `- = , Shift+arrows` mini-map | same | Lab |
| R reset · H help · Q/Esc quit | R · F1 · Esc→menu | — |
| *New:* E-STOP | `Backspace` (or click the physical button in the world) | B |
| *New:* Role switch | Tab | Back |
| *New:* Speed override | `Ctrl+Wheel` or `+`/`-` | D-pad L/R |
Document the final map in `docs/controls.md`; never bind the same key twice in one context (validated by a test that loads the input config).

## Camera behaviour
Orbit (spring arm, collision-safe) · Top (orthographic, pan on drag) · Gripper cam (smooth, vignette, picture-in-picture option on a wall monitor) · Operator FPS (head-bob optional/off by default) · Replay free-cam. Smooth transitions between modes (≤ 0.4 s).

## Audio (MetaSounds preferred; verify in the installed version)
- **Cell**: per-joint motor whine (pitch/volume ∝ angular velocity), gripper clicks, grasp/release thunk, bin drop, contact scrape/rumble scaled by force.
- **Safety**: slow-zone soft pulse, stop-zone alarm, E-stop latch clunk, reset confirm chime, stack-light relay click, forklift reversing beep, PA announcements (text on screen; synthesized voice only if licensed).
- **Environment**: hall reverb bed, compressor/welding/conveyor/crane/truck/rain emitters (docs/06 zones).
- **UI**: hover/click/confirm/error, score tick (pitch rises with combo), star award stinger, rank-up fanfare.
- **Music**: 3 adaptive layers (calm → busy → incident) with crossfades; separate volume sliders (Master/Music/SFX/UI/Ambience). Audio must work if device missing (no crash).

## VFX (Niagara)
Contact sparks · grasp "snap" ring · bin-correct green pulse / wrong-bin red pulse · zone shimmer + flashing boundary · reach-ring hologram (Lab) · welding sparks (neighbour cell) ·
steam vents · dust in skylight shafts · rain through dock door · beacon light cones · conveyor part-spawn puff · confetti/stars on 3★.
Budget: particles are GPU-cheap, pooled, and respect the Reduce-Motion setting.

## Juice & polish list
Score pop-ups with easing · combo meter pulse · star-fill animation · transition fades · camera micro-nudge on contact (toggleable) · satisfying UI sounds · idle animation for the operator NPC ·
cursor reticle changes (reachable green / unreachable red) · target ghost showing where the gripper will go · path preview line in IK mode.

## Localisation readiness
All UI strings in String Tables (`ST_UI`, `ST_Lessons`, `ST_Achievements`); no hard-coded text; number/time formatting via culture-aware APIs. Ship English; structure for more.

## Acceptance
- [ ] Every screen reachable and escapable by KB/M and gamepad; no dead ends
- [ ] Settings persist; rebind works; accessibility toggles take effect live
- [ ] HUD readable at 1280×720 and 4K, UI scale 75–150 %
- [ ] Audio sliders work; no audio = no crash
- [ ] Zero hard-coded UI strings (validator script)
