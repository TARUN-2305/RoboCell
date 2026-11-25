# 07: GAMEPLAY & GAMIFICATION (Phase 7)

> **Under review (2026-11-25):** the user is weighing a cozy toy-factory redesign in `docs/12_GAME_DESIGN.md` that would replace this plan. Do not start Phase 7 code from this file until the user decides (docs/12 §19).

Fantasy: you are a trainee at **Meridian Works**, working up from Trainee to Cell Master by running the robot cell
productively **and safely**. Tone: friendly, slightly humorous, never mocking. Everything below is data-driven (DataAssets) and tunable.

## Modes
| Mode | What it is | Purpose |
|---|---|---|
| **Academy** | 10 guided lessons with checklists, overlays, and a mini-quiz each | Teaches controls + concepts |
| **Shift Mode (campaign)** | 12 shifts in 4 zones with order tickets, timers, incidents, star ratings | Core progression |
| **Safety Inspector** | Walk the factory as the operator; find & tag hazards before time runs out; then survive a live-arm walkthrough | Safety training |
| **Daily Shift** | One seeded shift per day (local date seed), compare with your own history | Replayability |
| **Sandbox Lab** | Original RoboCell with all toggles, theory overlays, algorithm switches, stress test | Syllabus demos, free play |
Optional **Program Puzzles** (teach-mode challenges) sit inside Academy/Shift menus.

## Roles (dual perspective)
- **Supervisor/Controller view**: orbit/top/gripper cameras; run Manual/IK/Auto; respond to alarms; press E-stop; acknowledge restarts.
- **Operator view**: first-person walk on the floor (inspect, reset jams, open fence door, reach E-stops). Walking into the zone *feels* the stop.
Switching roles is a hotkey inside Shift Mode when allowed by the shift definition.

## Academy lessons (each maps to a legacy syllabus unit; each ends with 3-question quiz + demo task)
1. Meet the cell: camera orbit/zoom, modes (Manual/IK/Auto)  2. Joints & forward kinematics (matrices overlay)
3. Inverse kinematics: click targets, reach rings, "unreachable"  4. Grasp & place (G, bins, colour matching)
5. Smooth motion & timing (profiles)  6. Collisions & contact force  7. Safety zones, E-stop & restart procedure
8. The mini-map: lines, circles, fills (Bresenham/DDA, midpoint)  9. Clipping & viewports (CS/LB/SH)
10. Teach mode: record, play, loop. Final: "Graduation shift".

## Shift campaign (default list; data in `UShiftDefinition`)
- **Zone 1 Orientation (1-3):** small order, no operator traffic, generous time; teaches Manual → IK → Auto.
- **Zone 2 Floor Operations (4-6):** conveyor feed, bigger orders, bin-full events, first NPC operator.
- **Zone 3 Hazard Season (7-9):** forklift, distracted operators, sensor dropout, E-stop drills, rain theme.
- **Zone 4 Night Shift (10-12):** night theme, rush orders, energy budget, simultaneous incidents; shift 12 = **Audit Day** (inspector NPC tallies violations).
Each shift: briefing (order ticket) → countdown → run → debrief (score breakdown, safety log, tips, unlocks).

## Scoring (defaults, all in a `UScoreRulesAsset`; rules evaluated in `RoboCellCore`, unit-tested)
`Score = Σ parts(correct × 100) + Speed bonus + Precision (0-200) + Combo bonus + Efficiency bonus − Penalties`
- **Combo:** consecutive correct placements without penalty raise multiplier ×1.0 → ×2.5 (+0.25 each); any penalty drops it to ×1.0.
- **Speed bonus:** time under par, scaled to shift par.
- **Precision:** how close the release was to bin centre.
- **Efficiency:** inverse of energy used vs. par.
- **Penalties:** wrong bin −150 · dropped part −75 · collision/blocked-move event −200 (max once per 2 s) · safety bypass used while a person is in zone −500 and *shift fail* in hard difficulty · unacknowledged alarm for >10 s −100 · idle while parts waiting (soft) · E-stop misuse (spamming) −50.
- **Stars:** 1★ complete order · 2★ meets score par · 3★ meets par with **zero safety events**.
Always show a live score feed ("+100 Correct bin ×1.5", "−200 Collision") so the player knows why.

## Progression
- **XP** from score, stars, lessons, achievements, daily shift. Ranks (`URankDefinition`): Trainee → Operator → Technician → Engineer → **Cell Master** (thresholds data-driven, roughly 0 / 1k / 3.5k / 8k / 15k XP).
- **Unlocks:** gripper skins, part colour palettes (colour-blind safe included), cell themes (Night, Rain), Lab tools, bin sets, arm paint jobs, HUD themes, title/badges.
- **Skill tree-lite:** 6 perks (e.g. "Smoother Moves: +5 % speed cap", "Eagle Eye: bigger grasp ghost") bought with XP-earned **Cert Points**. Perks never remove safety requirements.

## Achievements (≥ 25, in `UAchievementDefinition`; examples)
First Pick · Perfect Nine (9/9 no penalty) · Zero Harm Week (5 shifts 3★ safety) · Slow Is Smooth (finish within energy budget) ·
Near Miss (halt triggered with <0.2 m margin and no penalty) · E-Stop Hero (correct E-stop in forklift incident) · Reach Master (IK target at ≥ 98 % reach) ·
Unbreakable (shift without collision) · Teach Me (program 8 waypoints) · Geometry Nerd (use every clipping algorithm) · Pixel Pusher (Bresenham vs DDA compare) ·
Inspector Gadget (find all hazards) · Night Owl · Rainmaker · Combo ×2.5 · Daily Streak 7 · Bypass Regret (cause a bypass incident, learn) · Speed Run (Shift 1 under par/2) ·
Completionist (all Academy lessons) · … fill to ≥ 25. Hidden ones allowed. Show progress bars.

## Incident Director (seeded, difficulty-scaled; `URoboCellIncidentDirector`)
Operator wanders into zone · forklift crossing · fence door opened · light-curtain break · conveyor jam · sensor dropout · gripper slip · bin full ·
power sag (speed cap) · inspector visit. Each has telegraphing (alarm/voiced text/light), a correct response, and score/learning feedback.

## Difficulty
Relaxed (no fail states, hints on) · Standard · Hard (fail on safety bypass breach, fewer hints, tighter par) · custom assist toggles (auto-IK elbow, grasp assist, slower incidents).

## Replays & ghosts
Record seed + commands for each shift. After a shift: watch replay (free camera), race your **ghost arm** on replay, export a short replay file.

## Persistence
`URoboCellSaveGame` (versioned, with migration): profile, XP, unlocks, stats, achievements, shift results (stars/best score/best time), settings, taught programs, input bindings. Atomic write + backup. Test: round-trip + version migration.

## Local leaderboards
Per shift and Daily: top 10 local runs (name, score, date, seed). Export/import as JSON (for classroom comparison). No online service in Phases 1-8.

## Onboarding & anti-frustration
First-run tutorial skip option · contextual hint system (cooldown + "don't show again") · retry-from-checkpoint in lessons · clear fail reasons · never lose progress on crash (autosave at debrief and mid-lesson).

## Accessibility
Colour-blind palettes (parts also differ by **pattern/icon**, not colour alone) · scalable UI text · reduce-motion/shake · subtitles for any speech · full key rebinding · hold-vs-toggle options · gamepad support · audio cues have visual twins.

## Acceptance
- [ ] All 5 modes reachable from the menu and completable
- [ ] Score rules covered by ≥ 40 unit tests incl. combo/penalty edge cases
- [ ] ≥ 25 achievements wired to real events; ≥ 12 shifts + 10 lessons defined in data
- [ ] Save round-trip and migration tests pass; replay determinism test passes
- [ ] Scripted bot plays Academy 1 + Shift 1 end-to-end headlessly
