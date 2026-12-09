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
    int pendant = -1;       // a PendantOp for the teach pendant (game/Pendant.h)
    int pendantValue = 0;   // its loop count or speed percent
    Upgrade upgrade = Upgrade::RubberPads;
};
struct Pilot {
    int toy = -1;
    bool shop = true;         // buy upgrades as soon as they are affordable
    bool skipRitual = true;   // false: watch the morning ritual to its end
    bool nextDay = true;      // false: stay on the evening receipt
    // A person is slower than a script: seconds of thought before each grip, release and letter (the pacing
    // simulation's "careful" player).
    float pause = 0;
    // Use the teach pendant once it comes (night 3): record a carry (over the box, let go, back over the hopper) with
    // the first toy, then grab by hand and let the program carry each toy after it.
    bool teach = false;
    int waited = 0;           // steps waited towards the next pause
    int runsAtPlay = -1;      // the program's runs when the pilot last pressed Play (-1: not playing one)
    int byHand = -1;          // a toy the program could not carry: the pilot carries it itself
    int dropFor = -1;         // the held toy the drop spot was chosen for (chosen once: a held toy's angle follows the
    Vec3 dropSpot{};          // arm's, so re-choosing every step rocked a duck between two corners all night)
};

ROBOCELLCORE_API PilotCommand pilotStep(const App& a, Pilot& pilot);
// Core-side application of a pilot command (the runtime queues the equivalent ECellActions).
ROBOCELLCORE_API void applyPilot(App& a, const PilotCommand& cmd);

} // namespace RoboCell
