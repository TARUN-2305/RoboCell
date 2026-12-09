// Save.h - Order No. 1 saves (Gate 07, docs/12 §19): the keeper's progress as JSON text, with migration.
//
// A save holds the career (the night, coins, upgrades, the tool, M.'s notes by id, the boxes made and shipped) and the
// night as it stands (the clock, tonight's orders, the post, the boxes at the dock, the receipt so far). It does not hold
// toys: loading stocks a fresh hopper for the order on the bench, which starts again empty. Beats and toys are saved by
// id, so a save survives the game data changing; beats from nights already past that the save never saw (new content)
// fire quietly when it loads.
//
// Versions: 3 is written now: version 2 plus the keeper's names (badge and arm) and the teach pendant's program; a
// version 2 save loads with no names chosen and an empty program. 1 is the shape of a save from before the lorry and the clock (the nights 1-3 game of
// commit 420c22a: no post, no dock, no clock): it resumes at the next night's waking with nothing at the dock.
#pragma once
#include <string>

namespace RoboCell {
struct App;

constexpr int SAVE_VERSION = 3;

ROBOCELLCORE_API std::string saveGame(const App& a);
// Replaces the workshop with the saved one (a must already hold the game data, configureGame). On any problem
// (not a save, a newer version, broken text) it returns false, leaves a as it was and says why in error.
ROBOCELLCORE_API bool loadGame(App& a, const std::string& text, std::string* error = nullptr);
// The version a text claims, or 0 if it is not an Order No. 1 save.
ROBOCELLCORE_API int saveVersion(const std::string& text);

} // namespace RoboCell
