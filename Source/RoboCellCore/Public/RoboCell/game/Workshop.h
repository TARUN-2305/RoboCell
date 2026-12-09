// Workshop.h - Order No. 1 (docs/12 §6-§13): claw control, the hopper, the order box, coins, upgrades, the day cycle
// and story beats. All state lives in App so replays and the state hash cover it.
#pragma once
#include <string>
#include <vector>
#include "RoboCell/game/Toys.h"
#include "RoboCell/game/Day.h"
#include "RoboCell/game/Pendant.h"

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
    float travel = 0;               // total tool-tip travel (units); the evening electricity line
    // Tunables (docs/12 §7): speeds in units/s, accelerations in units/s^2. Copied from GameData::claw (ClawPlan, a
    // DataAsset since Gate 07) when the game is configured; these defaults equal it.
    float speed = 2.6f, gentleSpeed = 1.1f, accel = 14, gentleAccel = 4.5f, rollSpeed = 90;
    float minReach = .9f, maxReach = 3.55f, minHeight = .12f, maxHeight = 2.2f, carryHeight = 1.0f;
    float captureRadius = .3f;
    // Claw geometry (units), the same numbers the visual chain draws (game/Contact.h): each finger sits
    // fingerClosed + fingerStroke * opening from the jaw centre and rises palmDrop to the palm bar (half length at
    // least palmHalf); the wrist link stands above the palm.
    float fingerClosed = .05f, fingerStroke = .2f, fingerHalf = .02f, fingerDepth = .04f;
    float palmDrop = .25f, palmHalf = .2f, wristHalf = .1f;
};

struct Order {
    int number = 0;
    int shop = 0;           // which toy shop sent it (names live in the DataAsset)
    int need[TOY_KINDS]{};
    int have[TOY_KINDS]{};
    bool dropped = false;   // a toy slipped or was dropped outside the box during this order
    bool neat = true;       // every packed toy landed inside the inner footprint
    int items() const { int n = 0; for (int v : need) n += v; return n; }
    int packed() const { int n = 0; for (int v : have) n += v; return n; }
};

// The night's post (play-test 5, stage 3). The lorry brings it at ClockPlan::lorry: M.'s notes for the night and one
// letter per order from the shops. Reading a letter at the dock terminal turns it into a task: a note goes up on the
// board, an order joins tonight's list. The desk starts the shift early only once everything is read; at the shift's
// start anything still unread is opened for you.
enum class LetterKind : uint8_t { Note, Order };
struct Letter {
    LetterKind kind = LetterKind::Order;
    int ref = 0;        // Note: the beat's index; Order: its place in tonight's list
    bool read = false;
};
struct Post {
    std::vector<Letter> letters;
    bool arrived = false;   // the lorry has been tonight and left the mail
    bool loaded = false;    // ...and has gone again, with the boxes from the dock
    int unread() const { int n = 0; for (const Letter& l : letters) n += !l.read; return n; }
};

enum class Upgrade : uint8_t { RubberPads, VJaws, Count };
struct UpgradeSpec { std::string id; std::string name; int cost = 0; int fromDay = 1; };

// Everything a designer tunes (docs/12 §9-§13). The runtime fills it from the DA_OrderNo1 DataAssets
// (Tools/game_data.py); Core tests use these defaults, and RoboCell.Sim.GameData fails if the two drift apart.
struct GameData {
    ToyCatalog catalog = defaultToyCatalog();
    UpgradeSpec upgrades[int(Upgrade::Count)] = {{"pads", "Rubber pads", 8, 1}, {"vjaws", "V-jaws", 20, 2}};
    int minItems = 2, maxItems = 4;    // toys per order after the first
    int hopperToys = 10;
    float electricityPerUnit = .02f;   // coins per unit of claw travel
    float electricityShare = .2f;      // the bill never exceeds this share of the day's earnings
    int shops = 5;                     // toy shops that send orders
    ClockPlan clock;
    ClawPlan claw;                     // the claw's feel (Gate 07: in data)
    PendantPlan pendant;               // the teach pendant (night 3; loops and speed night 4)
    std::vector<DayPlan> days;         // sorted by day
    std::vector<StoryBeat> beats;      // in authoring order
};
ROBOCELLCORE_API GameData defaultGameData();

struct Workshop {
    bool enabled = false;
    uint32_t seed = 7, rng = 7;
    GameData data = defaultGameData();
    bool owned[int(Upgrade::Count)]{};
    int padLevel = 0;
    ToolKind tool = ToolKind::Jaws;
    int coins = 0, ordersDone = 0, lastPayout = 0, lastStars = 0;
    int grips = 0, slips = 0, drops = 0;
    Order order;                 // the order on the bench: tonight[cycle.ordersToday] while the shift runs
    std::vector<Order> tonight;  // the night's orders, written at waking and delivered in the post
    Post post;
    int dockBoxes = 0;           // packed boxes waiting at the dock for the lorry
    int shipped = 0;             // boxes the lorry has taken
    DayCycle cycle;
    StoryState story;
    Vec3 boxPos{-1.6f, 0, -2.0f};
    float boxHalf = .5f, boxFloor = .04f, boxWall = .04f, boxHeight = .38f;
    Vec3 hopperMin{1.5f, 0, -1.35f}, hopperMax{3.1f, 0, 1.35f};   // every spot within claw reach
    // Last grab for the HUD tag (presentation reads it; replay-relevant parts are hashed).
    GripResult lastGrip;
    SlipReason lastSlip = SlipReason::None;
    unsigned tagSerial = 0;
    Pendant pendant;             // the teach pendant's program (game/Pendant.h)
    std::string keeperName;      // the badge; empty until the keeper writes it (docs/12 §21)
    std::string armName;         // the arm's name; empty until the keeper chooses one (night 3)
    int resumes = 0;             // bumps when a save is loaded (game/Save.h), so the presentation looks afresh
    int resumedNight = 0;        // the night it was loaded on: its morning ritual does not play again
};

ROBOCELLCORE_API void configureGame(App& a, const GameData& data);   // before startWorkshop
ROBOCELLCORE_API void startWorkshop(App& a);                          // night 1, morning
ROBOCELLCORE_API void skipRitual(App& a);                             // morning -> shift now, opening any unread mail
ROBOCELLCORE_API bool startShift(App& a);                             // the desk's Space: once the mail is read
ROBOCELLCORE_API bool readLetter(App& a, int index);                  // the dock terminal: a letter becomes a task
ROBOCELLCORE_API void nextDay(App& a);                                // evening -> the next morning (sleeping)
ROBOCELLCORE_API void restartNight(App& a);   // a fresh waking for cycle.day: tonight's orders and post (game/Save.h)
ROBOCELLCORE_API void resumeNight(App& a);    // after a load: a fresh hopper for the order on the bench, the claw at rest
ROBOCELLCORE_API float clockHour(const Workshop& w);                  // the time of day, 0-24
ROBOCELLCORE_API const DayPlan& dayPlan(const Workshop& w);
ROBOCELLCORE_API bool toyAvailable(const Workshop& w, ToyKind k);
ROBOCELLCORE_API bool upgradeAvailable(const Workshop& w, Upgrade u);
ROBOCELLCORE_API bool beatFired(const Workshop& w, const std::string& id);
ROBOCELLCORE_API bool storyWorld(const Workshop& w, const std::string& world);   // has a fired beat made this change?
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
// A toy released with its base centre here falls into the order box.
ROBOCELLCORE_API bool overOrderBox(const App& a, const Vec3& base);

} // namespace RoboCell
