// Pendant.h - Order No. 1's teach pendant (docs/12 §8, §12): from night 3 the keeper records claw poses and plays them
// back; from night 4 the pendant also loops a program and sets its speed. It is the Lab's TeachState idea with a
// friendlier front end: a waypoint is where the tool tip is, how the jaws are turned and whether they are closed, so
// a program can carry a held toy to the box and let it go, then come back. All state lives in App::workshop, so
// replays and saves cover it; every change goes through these calls (the runtime's ECellAction::Pendant).
#pragma once
#include <string>
#include <vector>
#include "RoboCell/math/Vec3.h"

namespace RoboCell {
struct App;

// The claw's feel (docs/12 §7), in data since Gate 07: speeds in units/s, accelerations in units/s^2, reach and
// heights in units (1 = 50 cm), the turn rate in degrees/s.
struct ClawPlan {
    float speed = 2.6f, gentleSpeed = 1.1f, accel = 14, gentleAccel = 4.5f, rollSpeed = 90;
    float minReach = .9f, maxReach = 3.55f, minHeight = .12f, maxHeight = 2.2f, carryHeight = 1.0f;
    float captureRadius = .3f;
};

struct PendantPlan {
    int fromDay = 3;            // the night M.'s note leaves it in the drawer
    int loopsFromDay = 4;       // loops and speed (docs/12 §12: cycle time)
    int maxPoints = 12;
    float settleSeconds = .4f;  // a pause at a waypoint where the jaws open or close
};

struct ClawWaypoint {
    Vec3 at{};
    float roll = 0;      // jaw turn (deg) on top of the base yaw
    bool closed = false; // the jaws are closed (on a toy, or on nothing)
};

struct Pendant {
    std::vector<ClawWaypoint> points;
    bool playing = false;
    int next = 0;            // the waypoint the claw is heading for
    int loops = 1;           // passes per play
    int passesLeft = 0;
    int speedPercent = 100;  // 25, 50, 75 or 100: 25 moves like Shift (gentle), 100 like the free claw
    float settle = 0;        // seconds left at the current waypoint while the jaws work
    float stuck = 0;         // seconds without getting closer to the waypoint
    float closest = 0;       // the nearest it has been to the waypoint since leaving the last one
    int runs = 0;            // passes completed
    unsigned serial = 0;     // bumps on every change, so the presentation can refresh
};

enum class PendantOp : uint8_t { Record, Undo, Clear, Play, Stop, Loops, Speed };

ROBOCELLCORE_API bool pendantOwned(const App& a);    // night >= PendantPlan::fromDay
ROBOCELLCORE_API bool pendantLoopsOwned(const App& a);
ROBOCELLCORE_API bool pendantRecord(App& a);         // the claw's pose now; false if full, playing or not owned
ROBOCELLCORE_API bool pendantUndo(App& a);           // the last waypoint
ROBOCELLCORE_API bool pendantClear(App& a);
ROBOCELLCORE_API bool pendantPlay(App& a);           // during the shift, with at least one waypoint
ROBOCELLCORE_API void pendantStop(App& a, const char* why = nullptr);
ROBOCELLCORE_API bool pendantSetLoops(App& a, int loops);     // 1-9, from loopsFromDay
ROBOCELLCORE_API bool pendantSetSpeed(App& a, int percent);   // 25-100 in steps of 25, from loopsFromDay
// One entry for the runtime's single ECellAction: value is the loop count or speed percent where they apply.
ROBOCELLCORE_API bool pendantCommand(App& a, PendantOp op, int value = 0);

// Names the keeper chooses (docs/12 §21): the badge, and the arm. 1-16 characters of letters, digits, spaces and
// - ' . ; surrounding spaces are trimmed and inner runs collapse. False (and nothing changes) for anything else.
enum class NameKind : uint8_t { Keeper, Arm };
ROBOCELLCORE_API bool setName(App& a, NameKind which, const std::string& name);
ROBOCELLCORE_API std::string cleanName(const std::string& name);   // "" if it is not a valid name

// Used by clawStep: while a program plays it steers the claw (goal velocity and acceleration limit), and after the
// move it handles arriving at a waypoint. Not for other callers.
void pendantSteer(App& a, Vec3& goal, float& accel, float& rollGoal, bool& hasRoll);
void pendantAfterMove(App& a, float dt);

} // namespace RoboCell
