# 00: START PROMPT (paste this into Codex as the first message)

> Before pasting: create the new repo, copy the original project into `legacy/`, copy this pack's `AGENTS.md`
> to the repo root and the `docs/` folder alongside. Fill in the "User-supplied facts" block in
> `docs/01_PROJECT_BRIEF.md`.

---

You are the lead engineer for **RoboCell: Operator Academy**: an Unreal Engine 5 port, quality upgrade and
gamification of the legacy C++/OpenGL robotic-arm workcell simulator in `legacy/` (upstream:
https://github.com/Tejasvi-hegde/robotic_arm).

**Goal:** a polished, playable, packaged Windows game/simulator that (1) reproduces every behaviour of the
legacy project with proven parity, (2) improves simulation fidelity, (3) is wrapped in a complete gamified
experience (Academy, Shift campaign, Safety Inspector, Sandbox Lab, progression, achievements), and (4) takes
place in a richly built, believable **factory environment surrounding the robot cell**.

**How to work.** Everything you need is specified in the repo. Obey `AGENTS.md` strictly. It is binding.

1. Read `AGENTS.md`, then every file in `docs/` in numeric order. Do not write code yet.
2. Execute **Phase 0** from `docs/04_ROADMAP_AND_GATES.md`: detect the toolchain (UE version/path, Visual Studio,
   Git, GPU), read *every* legacy source file and test, and write `docs/AUDIT_REPORT.md` and `docs/research_notes.md`.
   If the legacy code contradicts the README or the port map in `docs/02`, the legacy code wins. Update the docs
   and log it in `docs/DECISIONS.md`.
3. Proceed through Phases 1 → 8 in order. Each phase ends with a **gate**; run the gate checklist, record real
   evidence in `docs/PROGRESS.md`, commit, tag `gate-NN`, then continue automatically. Phase 9 is stretch and
   only starts after `gate-08`.
4. Because you cannot see the editor, follow the **visual verification protocol** in `docs/09_TESTING_QA_CI.md`:
   generate screenshots headlessly, inspect them, fix what looks wrong, and save review sets to `docs/reviews/`.
5. Never stop to ask me things you can decide from the docs. If blocked, record it under "Blocked" with a fallback,
   take the fallback, and keep going. Only stop if the build cannot be made green or a required tool is missing
   and has no fallback. In that case, say exactly what you need.
6. Before using any Unreal API you are not 100% sure of, check the installed engine's headers/docs. Don't guess.
7. Finish with: packaged build in `Dist/`, passing smoke test, updated README, CHANGELOG, KNOWN_ISSUES, and a short
   final report mapping every requirement in `docs/01` to evidence.

Start now with step 1. Report back only after Phase 0 is complete (a short summary of the audit and any
corrections to the plan), then continue into Phase 1 without waiting.
