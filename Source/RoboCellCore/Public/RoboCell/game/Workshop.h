// Workshop.h - Order No. 1 grab prototype (docs/12 §6-§11): claw control, the hopper, the order box,
// coins and the first upgrades. All state lives in App so replays and the state hash cover it.
#pragma once
#include <string>
#include "RoboCell/game/Toys.h"

namespace RoboCell {
struct App;

// Claw mode: the player moves the tool tip; the arm follows through IK with the gripper pointing down.
struct ClawState {
    bool enabled = false;
    Vec3 target{2.2f, 1.0f, 0};     // tool-tip goal (Core frame)
    Vec3 velocity{};
    Vec3 input{};                   // x/z: horizontal stick, y: lower(-1)/raise(+1); each in -1..1
    int rollInput = 0;              // -1, 0, +1 turns the tool flange
    bool gentle = false;            // Shift: slow, low-acceleration moves
    bool autoLift = false;          // raises gently after a grip until carry height or new vertical input
    float roll = 0;                 // tool-flange roll (deg) on top of the base yaw
    float acceleration = 0;         // last step's acceleration magnitude (transit-slip check)
    // Tunables (docs/12 §7): speeds in units/s, accelerations in units/s^2.
    float speed = 2.6f, gentleSpeed = 1.1f, accel = 14, gentleAccel = 4.5f, rollSpeed = 90;
    float minReach = .9f, maxReach = 3.55f, minHeight = .12f, maxHeight = 2.2f, carryHeight = 1.0f;
    float captureRadius = .3f;
};

struct Order {
    int number = 0;
    int need[TOY_KINDS]{};
    int have[TOY_KINDS]{};
    bool dropped = false;   // a toy slipped or was dropped outside the box during this order
    bool neat = true;       // every packed toy landed inside the inner footprint
    int items() const { int n = 0; for (int v : need) n += v; return n; }
    int packed() const { int n = 0; for (int v : have) n += v; return n; }
};

enum class Upgrade : uint8_t { RubberPads, VJaws, Count };
struct UpgradeSpec { const char* id; const char* name; int cost; };

struct Workshop {
    bool enabled = false;
    uint32_t seed = 7, rng = 7;
    ToyCatalog catalog = defaultToyCatalog();
    UpgradeSpec upgrades[int(Upgrade::Count)] = {{"pads", "Rubber pads", 8}, {"vjaws", "V-jaws", 20}};
    bool owned[int(Upgrade::Count)]{};
    int padLevel = 0;
    ToolKind tool = ToolKind::Jaws;
    int coins = 0, ordersDone = 0, lastPayout = 0, lastStars = 0;
    int grips = 0, slips = 0, drops = 0;
    Order order;
    int hopperToys = 10;
    Vec3 boxPos{-1.6f, 0, -2.0f};
    float boxHalf = .5f, boxFloor = .04f;
    Vec3 hopperMin{1.5f, 0, -1.35f}, hopperMax{3.1f, 0, 1.35f};   // every spot within claw reach
    // Last grab for the HUD tag (presentation reads it; replay-relevant parts are hashed).
    GripResult lastGrip;
    SlipReason lastSlip = SlipReason::None;
    unsigned tagSerial = 0;
};

ROBOCELLCORE_API void startWorkshop(App& a);
ROBOCELLCORE_API void setClawInput(App& a, const Vec3& move, int roll, bool gentle);
ROBOCELLCORE_API void clawGrip(App& a);                 // close on the toy below, or open and release
ROBOCELLCORE_API bool buyUpgrade(App& a, Upgrade u);
ROBOCELLCORE_API bool cycleTool(App& a);
ROBOCELLCORE_API void clawStep(App& a, float dt);       // updateSimulation, before arm motion
ROBOCELLCORE_API void workshopStep(App& a, float dt);   // updateSimulation, after parts land
// Grip the player would get right now (ring colour); toy index or -1.
ROBOCELLCORE_API GripResult previewGrip(const App& a, int& toy);
ROBOCELLCORE_API float jawYaw(const App& a);
ROBOCELLCORE_API Vec3 toyGraspPoint(const App& a, int index);
ROBOCELLCORE_API bool orderNeeds(const App& a, ToyKind k);

} // namespace RoboCell
