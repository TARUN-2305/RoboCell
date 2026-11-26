// Pilot.h - a scripted Order No. 1 player. It plays only through claw inputs, like a person, and is used
// by the Core tests, the runtime smoke check and (later) the headless pacing simulation (docs/12 §19).
#pragma once
#include "RoboCell/game/Workshop.h"

namespace RoboCell {

struct PilotCommand {
    Vec3 move{};
    int roll = 0;
    bool gentle = false;
    bool grip = false;
    bool switchTool = false;
    bool buy = false;
    bool advance = false;   // start the shift from the morning (the desk's Space), or the next day from the evening
    int read = -1;          // read this letter at the dock terminal
    Upgrade upgrade = Upgrade::RubberPads;
};
struct Pilot {
    int toy = -1;
    bool shop = true;         // buy upgrades as soon as they are affordable
    bool skipRitual = true;   // false: watch the morning ritual to its end
    bool nextDay = true;      // false: stay on the evening receipt
};

ROBOCELLCORE_API PilotCommand pilotStep(const App& a, Pilot& pilot);
// Core-side application of a pilot command (the runtime queues the equivalent ECellActions).
ROBOCELLCORE_API void applyPilot(App& a, const PilotCommand& cmd);

} // namespace RoboCell
