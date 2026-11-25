# 07: GAMEPLAY & GAMIFICATION (Phase 7): superseded

The game design now lives in **`docs/12_GAME_DESIGN.md`** (*Order No. 1*, locked 2026-11-25). The earlier plan
covered five modes, the shift campaign, safety-penalty scoring, XP and ranks, and leaderboards. It remains in git
history at tag `gate-06` and is not to be built. docs/12 §18 maps each old item to its replacement.

These requirements from the earlier plan still apply and are restated in docs/12:
- **Persistence:** `URoboCellSaveGame` is versioned with migration and holds profile, progress (day, unlocks, coins), stats, settings, taught programs and input bindings. Writes are atomic with a backup, and round-trip and version-migration tests exist.
- **Replays:** record the seed and commands per day. Replay a day, ghost the arm, and keep replay determinism tested.
- **Accessibility:** toys differ by shape and pattern, not colour alone. UI text scales, motion and shake can be reduced, any text or speech is subtitled, every key can be rebound, holds can be toggles, gamepads are supported, and every audio cue has a visual twin.
- **Onboarding and anti-frustration:** contextual hints with a cooldown and "don't show again", clear reasons for every slip, and autosave at the end of each day.
- **Tone:** friendly, slightly humorous, never mocking. Everything is data-driven (DataAssets) and tunable.
