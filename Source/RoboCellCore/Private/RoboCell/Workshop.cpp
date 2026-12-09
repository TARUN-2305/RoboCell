// Workshop.cpp - Order No. 1 grab prototype rules (docs/12 §6-§11). Deterministic: a seeded LCG
// places toys and writes orders; grip and slip follow evaluateGrip() and the claw's own acceleration.
#include "RoboCell/game/Workshop.h"
#include "RoboCell/game/Contact.h"
#include "RoboCell/Simulation.h"
#include "RoboCell/Frames.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace RoboCell {
namespace {
uint32_t nextRandom(uint32_t& s) { s = s * 1664525u + 1013904223u; return s >> 8; }
float unitRandom(uint32_t& s) { return float(nextRandom(s) & 0xFFFF) / 65535.f; }

const ToySpec& specOf(const App& a, const Part& p) { return a.workshop.data.catalog.toy(ToyKind(p.kind)); }

// A kind in stock today, chosen at random (toys arrive by day, docs/12 §9).
int randomKind(Workshop& w) {
    int kinds[TOY_KINDS], n = 0;
    for (int k = 0; k < TOY_KINDS; ++k) if (toyAvailable(w, ToyKind(k))) kinds[n++] = k;
    return n ? kinds[nextRandom(w.rng) % uint32_t(n)] : 0;
}

// The first order is always two blocks. After that an order holds minItems..maxItems toys of the kinds in stock,
// and a toy that arrives today shows up in the day's first order.
Order writeOrder(Workshop& w, int number, bool firstTonight) {
    Order o;
    o.number = number;
    const GameData& d = w.data;
    if (o.number == 1) o.need[int(ToyKind::Block)] = 2;
    else {
        const int span = std::max(0, d.maxItems - d.minItems);
        const int items = std::max(1, d.minItems) + int(nextRandom(w.rng) % uint32_t(span + 1));
        for (int i = 0; i < items; ++i) ++o.need[randomKind(w)];
        if (firstTonight)
            for (int k = 0; k < TOY_KINDS; ++k)
                if (w.cycle.day > 1 && d.catalog.toys[k].fromDay == w.cycle.day && !o.need[k]) o.need[k] = 1;
    }
    o.shop = int(nextRandom(w.rng) % uint32_t(std::max(1, d.shops)));
    return o;
}

bool hasFired(const Workshop& w, int beat) {
    return std::find(w.story.fired.begin(), w.story.fired.end(), beat) != w.story.fired.end();
}

void fire(Workshop& w, int beat) {
    if (hasFired(w, beat)) return;
    w.story.fired.push_back(beat);
    ++w.story.serial;
}

// M.'s notes for the start of a night come in the evening post (play-test 5, stage 3): they go up on the board when
// read. Cards (read on arrival) and every other beat fire at once.
void fireBeats(App& a, BeatWhen when) {
    auto& w = a.workshop;
    for (int i = 0; i < int(w.data.beats.size()); ++i) {
        const StoryBeat& b = w.data.beats[i];
        if (b.when != when || (b.day > 0 && b.day != w.cycle.day)) continue;
        if (when == BeatWhen::OrderPacked && b.count != w.cycle.ordersToday) continue;
        if (hasFired(w, i)) continue;
        if (when == BeatWhen::DayStart && b.kind == BeatKind::Note) w.post.letters.push_back({LetterKind::Note, i, false});
        else fire(w, i);
    }
}

void openLetter(Workshop& w, Letter& l) {
    if (l.read) return;
    l.read = true;
    if (l.kind == LetterKind::Note) fire(w, l.ref);
}

// At the dock (ClockPlan::lorry): the mail is in. When it leaves, it takes every box waiting at the dock.
void lorryArrives(App& a) {
    auto& w = a.workshop;
    w.post.arrived = true;
    if (w.cycle.phase == DayPhase::Morning && w.post.unread())
        a.showMessage("The lorry is at the dock. Tonight's mail is at the terminal", 5);
}

void lorryLeaves(App& a) {
    auto& w = a.workshop;
    w.post.loaded = true;
    if (w.dockBoxes && w.cycle.phase == DayPhase::Morning) {
        char text[64];
        std::snprintf(text, sizeof text, "The lorry has gone with %d box%s", w.dockBoxes, w.dockBoxes == 1 ? "" : "es");
        a.showMessage(text, 4);
    }
    w.shipped += w.dockBoxes;
    w.dockBoxes = 0;
}

// The hopper is a 3 x 5 grid of cells with a little jitter, so open fingers always fit between two neighbours
// (play-test 2: toys overlapped and the claw went through them). A cell is free when its toy keeps 2.5 cm clear of
// every resting toy; random spots are the fallback if every cell is taken.
Vec3 hopperSpot(App& a, int index, int kind, float yaw) {
    auto& w = a.workshop;
    constexpr int COLS = 3, ROWS = 5;
    const float cw = (w.hopperMax.x - w.hopperMin.x) / COLS, ch = (w.hopperMax.z - w.hopperMin.z) / ROWS;
    Vec3 spots[COLS * ROWS];
    int free[COLS * ROWS], n = 0;
    for (int c = 0; c < COLS * ROWS; ++c) {
        spots[c] = {w.hopperMin.x + cw * (float(c % COLS) + .5f) + (unitRandom(w.rng) - .5f) * .04f, 0,
                    w.hopperMin.z + ch * (float(c / COLS) + .5f) + (unitRandom(w.rng) - .5f) * .04f};
        if (toyFits(a, kind, spots[c], yaw, index, .05f)) free[n++] = c;
    }
    if (n) return spots[free[nextRandom(w.rng) % uint32_t(n)]];
    Vec3 p;
    for (int attempt = 0; attempt < 48; ++attempt) {
        p = {w.hopperMin.x + (w.hopperMax.x - w.hopperMin.x) * unitRandom(w.rng), 0,
             w.hopperMin.z + (w.hopperMax.z - w.hopperMin.z) * unitRandom(w.rng)};
        if (toyFits(a, kind, p, yaw, index, 0)) break;
    }
    return p;
}

// A toy the order does not need is set down in a free spot beside the box.
Vec3 besideBox(const App& a, int index) {
    const auto& w = a.workshop;
    const Part& p = a.parts[index];
    const Vec3 first{w.boxPos.x + w.boxHalf + .3f, 0, w.boxPos.z};
    for (int row = 0; row < 3; ++row)
        for (const float dz : {0.f, -.36f, .36f, -.72f, .72f}) {
            const Vec3 spot{first.x + .36f * float(row), 0, first.z + dz};
            if (toyFits(a, p.kind, spot, p.yaw, index, .02f)) return spot;
        }
    return first;
}

void placeToy(App& a, int index, ToyKind kind) {
    auto& w = a.workshop;
    Part& p = a.parts[index];
    p = Part{};
    p.kind = int(kind);
    p.colorIndex = int(nextRandom(w.rng) % 3);
    p.massKg = w.data.catalog.toy(kind).massKg;
    p.state = PART_TABLE;
    p.yaw = std::floor(unitRandom(w.rng) * 360.f);
    p.pos = hopperSpot(a, index, int(kind), p.yaw);
}

// Refill the given part slots so the table holds every toy the current order still needs.
void stockHopper(App& a, const std::vector<int>& slots) {
    auto& w = a.workshop;
    int deficit[TOY_KINDS]{};
    for (int k = 0; k < TOY_KINDS; ++k) deficit[k] = w.order.need[k] - w.order.have[k];
    for (const Part& p : a.parts)
        if (p.kind >= 0 && (p.state == PART_TABLE || p.state == PART_HELD)) --deficit[p.kind];
    for (int slot : slots) {
        int kind = -1;
        for (int k = 0; k < TOY_KINDS && kind < 0; ++k) if (deficit[k] > 0) kind = k;
        if (kind < 0) kind = randomKind(w);
        --deficit[kind];
        placeToy(a, slot, ToyKind(kind));
    }
    // Too few free slots (the last order used fewer toys than this one needs of a kind): toys this order has no use for
    // are swapped for ones it needs. Found by the 20-night pacing simulation: an order for three ducks with two in the
    // hopper could never be packed.
    for (int k = 0; k < TOY_KINDS; ++k)
        while (deficit[k] > 0) {
            int swap = -1;
            for (int i = 0; i < int(a.parts.size()) && swap < 0; ++i) {
                const Part& p = a.parts[i];
                if (p.kind >= 0 && p.kind != k && p.state == PART_TABLE && deficit[p.kind] < 0) swap = i;
            }
            if (swap < 0) break;
            ++deficit[a.parts[swap].kind];
            --deficit[k];
            placeToy(a, swap, ToyKind(k));
        }
}

void releaseHeld(App& a, bool slipped) {
    auto& w = a.workshop;
    const int index = a.arm.heldPart;
    if (index < 0) return;
    Part& p = a.parts[index];
    a.arm.heldPart = -1;
    a.arm.theta[J_GRIPPER] = 1;
    p.state = PART_FALLING;
    p.vy = 0;
    // Gravity is honest: a slipped toy that happens to be over the box still lands in it.
    const bool inBox = overOrderBox(a, p.pos);
    p.slipped = !inBox;   // updateSimulation lands slipped toys on the table, the rest in the box
    // Toys are solid (game/Contact.h): it falls inside the walls, slides off the edge of a toy, or stacks on top.
    const Vec3 spot = settleSpot(a, index, inBox);
    p.pos.x = spot.x;
    p.pos.z = spot.z;
    p.landY = restingHeight(a, index);
    if (!inBox) { w.order.dropped = true; ++w.drops; }
    if (slipped) { ++w.slips; w.lastSlip = SlipReason::TooFast; ++w.tagSerial; a.showMessage(slipReasonText(SlipReason::TooFast)); }
}

// Morning: a fresh hopper, the day's first order on the board, and the ritual (docs/12 §13.3).
void startDay(App& a) {
    auto& w = a.workshop;
    auto& c = w.cycle;
    c.phase = DayPhase::Morning;
    c.phaseTime = 0;
    c.minutes = 0;   // the keeper wakes
    c.ordersToday = 0;
    c.today = Receipt{};
    c.today.day = c.day;
    c.travelAtStart = a.claw.travel;
    c.slipsAtStart = w.slips;
    c.dropsAtStart = w.drops;
    a.messageTime = 0;   // last night's lines do not carry into the new morning
    a.claw.input = Vec3{};
    a.claw.rollInput = 0;
    a.claw.autoLift = false;
    a.arm.heldPart = -1;
    a.arm.theta[J_GRIPPER] = 1;
    pendantStop(a);
    // Tonight's orders are written now and come in the post with M.'s notes (play-test 5, stage 3).
    w.post = Post{};
    w.tonight.clear();
    const int last = w.order.number, orders = std::max(1, dayPlan(w).orders);
    for (int i = 0; i < orders; ++i) w.tonight.push_back(writeOrder(w, last + 1 + i, i == 0));
    w.order = w.tonight.front();
    std::vector<int> all;
    for (int i = 0; i < int(a.parts.size()); ++i) { a.parts[i].state = PART_QUEUED; all.push_back(i); }
    stockHopper(a, all);
    fireBeats(a, BeatWhen::DayStart);
    for (int i = 0; i < orders; ++i) w.post.letters.push_back({LetterKind::Order, i, false});
}

// Evening: the receipt prints. The bill follows how far the claw travelled and is capped at a share of the day's
// earnings and at the coins you hold, so it never puts you in debt.
void endDay(App& a) {
    auto& w = a.workshop;
    auto& c = w.cycle;
    Receipt& r = c.today;
    r.slips = w.slips - c.slipsAtStart;
    r.drops = w.drops - c.dropsAtStart;
    const int bill = int(std::floor((a.claw.travel - c.travelAtStart) * w.data.electricityPerUnit));
    r.electricity = std::max(0, std::min({bill, int(std::floor(float(r.earned) * w.data.electricityShare)), w.coins}));
    w.coins -= r.electricity;
    pendantStop(a);   // the program waits for the next shift
    c.phase = DayPhase::Evening;
    c.phaseTime = 0;
    char text[96];
    const int target = dayPlan(w).orders;
    if (r.orders < target)   // the clock ran out (play-test 5: the receipt prints anyway, no penalty)
        std::snprintf(text, sizeof text, "The shift is over: %d of %d boxes, +%d coins. The receipt is printing.", r.orders, target, r.net());
    else std::snprintf(text, sizeof text, "Shift done: %d orders, +%d coins. The receipt is printing.", r.orders, r.net());
    a.showMessage(text, 5);
    fireBeats(a, BeatWhen::DayEnd);
}

void completeOrder(App& a) {
    auto& w = a.workshop;
    const int stars = 1 + int(!w.order.dropped) + int(!w.order.dropped && w.order.neat);
    int payout = stars - 1;
    for (int k = 0; k < TOY_KINDS; ++k) payout += w.order.need[k] * w.data.catalog.toys[k].coins;
    w.coins += payout;
    w.lastPayout = payout;
    w.lastStars = stars;
    ++w.ordersDone;
    auto& c = w.cycle;
    ++c.ordersToday;
    ++c.today.orders;
    c.today.stars += stars;
    c.today.earned += payout;
    char text[96];
    std::snprintf(text, sizeof text, "Order #%d packed  %s  +%d coins", w.order.number,
                  stars == 3 ? "***" : stars == 2 ? "**" : "*", payout);
    a.showMessage(text, 4);
    if (payout > 0) fireBeats(a, BeatWhen::FirstCoin);
    fireBeats(a, BeatWhen::OrderPacked);
    // The full box rides the belt to the dock and waits there for the lorry; an empty one comes in.
    ++w.dockBoxes;
    std::vector<int> recycled;
    for (size_t i = 0; i < a.parts.size(); ++i) if (a.parts[i].kind >= 0 && a.parts[i].packed) recycled.push_back(int(i));
    if (c.ordersToday >= dayPlan(w).orders || c.ordersToday >= int(w.tonight.size())) { stockHopper(a, recycled); endDay(a); return; }
    w.order = w.tonight[c.ordersToday];
    stockHopper(a, recycled);
}
} // namespace

float jawYaw(const App& a) { return a.arm.theta[J_BASE] + a.claw.roll; }

Vec3 toyGraspPoint(const App& a, int index) {
    const Part& p = a.parts[index];
    return p.pos + Vec3(0, specOf(a, p).height * .5f, 0);
}

bool orderNeeds(const App& a, ToyKind k) { return a.workshop.order.have[int(k)] < a.workshop.order.need[int(k)]; }

bool overOrderBox(const App& a, const Vec3& base) {
    const auto& w = a.workshop;
    return std::fabs(base.x - w.boxPos.x) <= w.boxHalf - .05f && std::fabs(base.z - w.boxPos.z) <= w.boxHalf - .05f;
}

GameData defaultGameData() {
    GameData d;
    d.days = {{1, 1, 5, 9}, {2, 1, 6, 9}, {3, 1, 7, 9}};
    using W = BeatWhen;
    using K = BeatKind;
    d.beats = {
        {"listing", 1, W::DayStart, 0, K::Card, ""},
        {"note_lamp", 1, W::DayStart, 0, K::Note, ""},
        {"note_first_coin", 0, W::FirstCoin, 0, K::Note, "line_east"},
        {"page_grips", 1, W::DayEnd, 0, K::Page, ""},
        {"note_balls", 2, W::DayStart, 0, K::Note, ""},
        {"note_west_line", 2, W::OrderPacked, 1, K::Note, "line_west"},
        {"note_tea", 2, W::OrderPacked, 3, K::Note, ""},
        {"page_round", 2, W::DayEnd, 0, K::Page, ""},
        {"note_truck", 3, W::DayStart, 0, K::Note, ""},
        {"note_pendant", 3, W::DayStart, 0, K::Note, "pendant"},
        {"note_stacker", 3, W::OrderPacked, 1, K::Note, "line_south"},
        {"page_rhythm", 3, W::DayEnd, 0, K::Page, ""},
        {"note_loops", 4, W::DayStart, 0, K::Note, ""},
    };
    return d;
}

namespace {
void applyClawPlan(ClawState& c, const ClawPlan& p) {
    c.speed = p.speed; c.gentleSpeed = p.gentleSpeed; c.accel = p.accel; c.gentleAccel = p.gentleAccel; c.rollSpeed = p.rollSpeed;
    c.minReach = p.minReach; c.maxReach = p.maxReach; c.minHeight = p.minHeight; c.maxHeight = p.maxHeight;
    c.carryHeight = p.carryHeight; c.captureRadius = p.captureRadius;
}
}

void configureGame(App& a, const GameData& data) {
    a.workshop.data = data;
    applyClawPlan(a.claw, data.claw);
    auto& days = a.workshop.data.days;
    std::stable_sort(days.begin(), days.end(), [](const DayPlan& x, const DayPlan& y) { return x.day < y.day; });
}

const DayPlan& dayPlan(const Workshop& w) {
    static const DayPlan fallback;
    if (w.data.days.empty()) return fallback;
    const DayPlan* plan = &w.data.days.front();
    for (const DayPlan& p : w.data.days) if (p.day <= w.cycle.day) plan = &p;
    return *plan;
}

bool toyAvailable(const Workshop& w, ToyKind k) { return w.data.catalog.toy(k).fromDay <= w.cycle.day; }
bool upgradeAvailable(const Workshop& w, Upgrade u) { return w.data.upgrades[int(u)].fromDay <= w.cycle.day; }

bool beatFired(const Workshop& w, const std::string& id) {
    for (int i : w.story.fired) if (w.data.beats[i].id == id) return true;
    return false;
}

bool storyWorld(const Workshop& w, const std::string& world) {
    for (int i : w.story.fired) if (!world.empty() && w.data.beats[i].world == world) return true;
    return false;
}

void skipRitual(App& a) {
    auto& w = a.workshop;
    auto& c = w.cycle;
    if (!w.enabled || c.phase != DayPhase::Morning) return;
    for (Letter& l : w.post.letters) openLetter(w, l);   // the desk prints whatever is still unread
    c.phase = DayPhase::Shift;
    c.phaseTime = 0;
}

bool startShift(App& a) {
    auto& w = a.workshop;
    if (!w.enabled || w.cycle.phase != DayPhase::Morning) return false;
    char text[96];
    if (!w.post.arrived) {
        const float h = w.data.clock.lorry;
        std::snprintf(text, sizeof text, "Tonight's orders come with the lorry at %02d:%02d", int(h), int(std::round((h - int(h)) * 60)) % 60);
        a.showMessage(text, 3.5f);
        return false;
    }
    if (const int unread = w.post.unread()) {
        std::snprintf(text, sizeof text, "Read tonight's mail at the dock terminal first (%d unread)", unread);
        a.showMessage(text, 3.5f);
        return false;
    }
    skipRitual(a);
    return true;
}

bool readLetter(App& a, int index) {
    auto& w = a.workshop;
    if (!w.enabled || !w.post.arrived || index < 0 || index >= int(w.post.letters.size()) || w.post.letters[index].read)
        return false;
    openLetter(w, w.post.letters[index]);
    return true;
}

void restartNight(App& a) { startDay(a); }

void resumeNight(App& a) {
    a.messageTime = 0;
    a.claw.input = Vec3{};
    a.claw.velocity = Vec3{};
    a.claw.rollInput = 0;
    a.claw.autoLift = false;
    a.arm.heldPart = -1;
    a.arm.theta[J_GRIPPER] = 1;
    std::vector<int> all;
    for (int i = 0; i < int(a.parts.size()); ++i) { a.parts[i].state = PART_QUEUED; all.push_back(i); }
    stockHopper(a, all);
}

void nextDay(App& a) {
    auto& c = a.workshop.cycle;
    if (!a.workshop.enabled || c.phase != DayPhase::Evening) return;
    ++c.day;
    startDay(a);
}

float clockHour(const Workshop& w) {
    float h = w.data.clock.wake + w.cycle.minutes / 60.f;
    while (h >= 24) h -= 24;
    return h;
}

void startWorkshop(App& a) {
    auto& w = a.workshop;
    w.enabled = true;
    w.rng = w.seed;
    w.coins = w.ordersDone = w.lastPayout = w.lastStars = w.grips = w.slips = w.drops = 0;
    std::fill(std::begin(w.owned), std::end(w.owned), false);
    w.padLevel = 0;
    w.tool = ToolKind::Jaws;
    w.lastSlip = SlipReason::None;
    w.lastGrip = GripResult{};
    w.order = Order{};
    w.tonight.clear();
    w.post = Post{};
    w.dockBoxes = w.shipped = 0;
    w.cycle = DayCycle{};
    w.story = StoryState{};
    w.pendant = Pendant{};
    w.keeperName.clear();
    w.armName.clear();
    a.fsm = Behaviour();
    a.feed.enabled = false;
    a.physicalDrops = false;
    a.teach.playing = false;
    a.bins.clear();
    a.obstacles.clear();
    // Act I (docs/12 §15): nobody else is in the hall yet, so the extra safety kit (outer slow zone, light
    // curtain, event log) is not installed and the operator does not patrol; the basic stop zone still halts the
    // arm if someone walks in.
    a.guards.twoTier = a.guards.interlocks = a.guards.logging = false;
    a.op.patrol = false;
    a.parts.assign(size_t(std::max(1, w.data.hopperToys)), Part{});
    auto& c = a.claw;
    applyClawPlan(c, w.data.claw);
    c.enabled = true;
    c.target = {2.2f, c.carryHeight, 0};
    c.velocity = c.input = Vec3{};
    c.rollInput = 0;
    c.roll = 0;
    c.gentle = c.autoLift = false;
    c.acceleration = 0;
    c.travel = 0;
    a.arm.mode = MODE_MANUAL;
    a.arm.moving = false;
    a.arm.heldPart = -1;
    a.arm.theta[J_GRIPPER] = 1;
    float sol[J_COUNT];
    if (solveIK(a.arm, c.target, -90, a.arm.elbowUp, sol) == IK_OK)
        for (int i = 0; i < J_COUNT; ++i) a.arm.theta[i] = sol[i];
    a.pose = computeFK(a.arm);
    a.hasTarget = false;
    startDay(a);
    a.showMessage("Night 1. One lamp, one arm, one hopper of toys.", 5);
}

void setClawInput(App& a, const Vec3& move, int roll, bool gentle) {
    auto& c = a.claw;
    c.input = {clampf(move.x, -1, 1), clampf(move.y, -1, 1), clampf(move.z, -1, 1)};
    // Touching the stick or the jaw turn takes over from a playing program (the keeper always has the last word).
    if (a.workshop.pendant.playing && (c.input.length() > 0 || roll != 0))
        pendantStop(a, "You took the controls. The program stopped");
    if (c.input.y != 0) c.autoLift = false;
    c.rollInput = roll < 0 ? -1 : roll > 0 ? 1 : 0;
    c.gentle = gentle;
}

void clawStep(App& a, float dt) {
    auto& c = a.claw;
    if (!c.enabled || dt <= 0) return;
    Vec3 goal{};
    // Outside the shift (the morning ritual, the evening receipt) the claw holds still.
    const bool working = !a.workshop.enabled || a.workshop.cycle.phase == DayPhase::Shift;
    if (!a.arm.halted) {
        Vec3 in = working ? c.input : Vec3{};
        if (c.autoLift) {
            // Lift to carry height and brake gently, so a wobbly grip survives the stop without Shift.
            const float brake = c.velocity.y > 0 ? c.velocity.y * c.velocity.y / (2 * c.gentleAccel) : 0.f;
            in.y = c.target.y + brake < c.carryHeight ? 1.f : 0.f;
            if (in.y == 0 && c.velocity.y <= 0) c.autoLift = false;
        }
        const float flat = std::sqrt(in.x * in.x + in.z * in.z);
        if (flat > 1) { in.x /= flat; in.z /= flat; }
        goal = in * ((c.gentle || c.autoLift) ? c.gentleSpeed : c.speed);
    }
    float accel = (c.gentle || c.autoLift) ? c.gentleAccel : c.accel;
    // A playing teach program (game/Pendant.h) steers instead of the stick.
    const bool program = a.workshop.enabled && a.workshop.pendant.playing && working && !a.arm.halted;
    float rollGoal = 0;
    bool steerRoll = false;
    if (program) { c.autoLift = false; pendantSteer(a, goal, accel, rollGoal, steerRoll); }
    Vec3 dv = goal - c.velocity;
    const float change = dv.length(), most = accel * dt;
    if (change > most) dv = dv * (most / change);
    c.velocity += dv;
    c.acceleration = dv.length() / dt;
    Vec3 next = c.target + c.velocity * dt;
    next.y = clampf(next.y, c.minHeight, c.maxHeight);
    const float r = std::sqrt(next.x * next.x + next.z * next.z);
    if (r > c.maxReach) { next.x *= c.maxReach / r; next.z *= c.maxReach / r; }
    else if (r < c.minReach) {
        if (r < 1e-4f) next = {c.minReach, next.y, 0};
        else { next.x *= c.minReach / r; next.z *= c.minReach / r; }
    }
    // Fingers, palm, wrist and the held toy are solid: they slide along or come to rest on toys, the box and the table.
    bool resting = false;
    if (a.workshop.enabled) next = resolveClawMove(a, c.target, next, c.velocity, resting);
    // The tool flange turns continuously (like a real J6); keep the angle in [-180, 180).
    if (!a.arm.halted && working) {
        if (steerRoll) {
            const float d = std::fmod(rollGoal - c.roll + 540.f, 360.f) - 180.f, turn = c.rollSpeed * dt;
            c.roll = std::fmod(c.roll + clampf(d, -turn, turn) + 540.f, 360.f) - 180.f;
        } else c.roll = std::fmod(c.roll + float(c.rollInput) * c.rollSpeed * dt + 540.f, 360.f) - 180.f;
    }
    float sol[J_COUNT];
    if (solveIK(a.arm, next, -90, a.arm.elbowUp, sol) == IK_OK && tryApplyAngles(a, sol)) {
        c.travel += (next - c.target).length();
        c.target = next;
    }
    else { c.velocity = Vec3{}; c.acceleration = 0; }
    if (a.arm.heldPart >= 0) {
        Part& p = a.parts[a.arm.heldPart];
        p.yaw = jawYaw(a) + p.gripYaw;
        if (c.acceleration > p.gripLimit) releaseHeld(a, true);
    }
    if (program) pendantAfterMove(a, dt);
}

GripResult previewGrip(const App& a, int& toy) {
    toy = -1;
    if (!a.claw.enabled || a.arm.heldPart >= 0) return {};
    const Vec3 tip = a.pose.tip;
    float best = a.claw.captureRadius;
    for (size_t i = 0; i < a.parts.size(); ++i) {
        const Part& p = a.parts[i];
        if (p.kind < 0 || p.state != PART_TABLE) continue;
        const float dx = tip.x - p.pos.x, dz = tip.z - p.pos.z;
        const float d = std::sqrt(dx * dx + dz * dz);
        if (d < best) { best = d; toy = int(i); }
    }
    if (toy < 0) return {};
    const Part& p = a.parts[toy];
    const ToySpec& spec = specOf(a, p);
    GripInput in;
    in.toy = ToyKind(p.kind);
    in.tool = a.workshop.tool;
    in.padLevel = a.workshop.padLevel;
    in.offset = best;
    in.yawError = foldedYawError(jawYaw(a), p.yaw, spec.yawPeriod);
    return evaluateGrip(a.workshop.data.catalog, in);
}

void clawGrip(App& a) {
    auto& w = a.workshop;
    if (!a.claw.enabled) return;
    if (w.enabled && w.cycle.phase != DayPhase::Shift) return;
    if (a.arm.heldPart >= 0) { releaseHeld(a, false); return; }
    if (a.arm.theta[J_GRIPPER] < .5f) { a.arm.theta[J_GRIPPER] = 1; return; }   // reopen after a miss
    int toy;
    const GripResult g = previewGrip(a, toy);
    ++w.tagSerial;
    w.lastGrip = g;
    // The jaws must straddle the toy: the fingertips sit below 80% of its height.
    if (toy < 0 || a.pose.tip.y > a.parts[toy].pos.y + specOf(a, a.parts[toy]).height * .8f) {
        const bool perched = clawResting(a);   // a finger is sitting on top of a toy
        a.arm.theta[J_GRIPPER] = .15f;
        w.lastSlip = SlipReason::NothingThere;
        w.lastGrip = GripResult{};
        a.showMessage(perched ? "The jaws are sitting on top of a toy. Lift, line them up, lower again"
                              : slipReasonText(SlipReason::NothingThere), 2.5f);
        return;
    }
    ++w.grips;
    Part& p = a.parts[toy];
    const ToySpec& spec = specOf(a, p);
    if (g.outcome == GripOutcome::SlipLift) {
        // The jaws close and the toy pops out sideways, away from the jaw centre.
        a.arm.theta[J_GRIPPER] = .15f;
        ++w.slips;
        w.lastSlip = g.reason;
        Vec3 away(p.pos.x - a.pose.tip.x, 0, p.pos.z - a.pose.tip.z);
        if (away.length() < 1e-3f) away = yawAxis(jawYaw(a) + 90);
        const Vec3 popped = p.pos + away.normalized() * .06f;
        if (toyFits(a, p.kind, popped, p.yaw + 15, toy, 0)) { p.pos = popped; p.yaw += 15; }
        a.showMessage(g.reason == SlipReason::OffCentre ? std::string(slipReasonText(g.reason)) + " (hold Shift for fine moves)"
                                                         : std::string(slipReasonText(g.reason)), 2.5f);
        return;
    }
    p.state = PART_HELD;
    // Closing jaws square the toy up and pull it to the middle between the fingers (play-test 2: twisted toys sat
    // through the fingers). The grip keeps the quality it was rated at.
    const Vec3 j = yawAxis(jawYaw(a));
    const float along = (p.pos.x - a.pose.tip.x) * j.x + (p.pos.z - a.pose.tip.z) * j.z;
    p.pos.x -= j.x * along;
    p.pos.z -= j.z * along;
    if (spec.yawPeriod > 0) p.yaw = jawYaw(a) + spec.yawPeriod * std::round((p.yaw - jawYaw(a)) / spec.yawPeriod);
    p.holdOffset = p.pos - a.pose.tip;
    p.gripLimit = g.transitLimit;
    p.gripYaw = p.yaw - jawYaw(a);
    a.arm.heldPart = toy;
    // The fingers close until their inner faces touch the toy.
    const auto& c = a.claw;
    a.arm.theta[J_GRIPPER] = clampf((spec.halfWidth + c.fingerHalf - c.fingerClosed) / c.fingerStroke, .05f, 1);
    w.lastSlip = SlipReason::None;
    a.claw.autoLift = true;
    a.showMessage(g.outcome == GripOutcome::Secure ? "Secure grip" :
        (std::string("Wobbly grip. ") + slipReasonText(g.reason) + ". Hold Shift to carry it"), 3);
}

bool buyUpgrade(App& a, Upgrade u) {
    auto& w = a.workshop;
    const int i = int(u);
    if (!w.enabled || i < 0 || i >= int(Upgrade::Count) || w.owned[i]) return false;
    if (!upgradeAvailable(w, u)) {
        a.showMessage(w.data.upgrades[i].name + " are not in stock yet");
        return false;
    }
    if (w.coins < w.data.upgrades[i].cost) {
        char text[64];
        std::snprintf(text, sizeof text, "%s needs %d coins", w.data.upgrades[i].name.c_str(), w.data.upgrades[i].cost);
        a.showMessage(text);
        return false;
    }
    w.coins -= w.data.upgrades[i].cost;
    w.owned[i] = true;
    if (u == Upgrade::RubberPads) w.padLevel = 1;
    if (u == Upgrade::VJaws && a.arm.heldPart < 0) w.tool = ToolKind::VJaws;
    a.showMessage(std::string("Bought ") + w.data.upgrades[i].name);
    return true;
}

bool cycleTool(App& a) {
    auto& w = a.workshop;
    if (!w.enabled || a.arm.heldPart >= 0) return false;
    const ToolKind next = w.tool == ToolKind::Jaws && w.owned[int(Upgrade::VJaws)] ? ToolKind::VJaws : ToolKind::Jaws;
    if (next == w.tool) return false;
    w.tool = next;
    a.showMessage(std::string("Tool: ") + w.data.catalog.tool(next).name);
    return true;
}

void workshopStep(App& a, float dt) {
    auto& w = a.workshop;
    if (!w.enabled) return;
    // The clock (play-test 5): the shift starts and ends on time, and a night you stay up through rolls into the next.
    auto& c = w.cycle;
    const ClockPlan& clock = w.data.clock;
    c.phaseTime += dt;
    c.minutes += dt * clock.minutesPerSecond();
    const float hours = c.minutes / 60.f;
    // The lorry (play-test 5, stage 3): the mail at ClockPlan::lorry, then away with the dock's boxes.
    const float lorry = clock.sinceWake(clock.lorry);
    if (!w.post.arrived && hours >= lorry) lorryArrives(a);
    if (w.post.arrived && !w.post.loaded && hours >= lorry + clock.lorryWait / 60.f) lorryLeaves(a);
    if (c.phase == DayPhase::Morning && hours >= clock.sinceWake(clock.shiftStart)) skipRitual(a);
    else if (c.phase == DayPhase::Shift && hours >= clock.sinceWake(clock.shiftEnd)) endDay(a);
    else if (c.phase == DayPhase::Evening && hours >= 24) nextDay(a);   // stayed up: the next night begins
    for (size_t i = 0; i < a.parts.size(); ++i) {
        Part& p = a.parts[i];
        if (p.kind < 0 || p.state != PART_BIN || p.packed) continue;
        const ToyKind k = ToyKind(p.kind);
        if (orderNeeds(a, k)) {
            ++w.order.have[int(k)];
            p.packed = true;
            if (std::fabs(p.pos.x - w.boxPos.x) > w.boxHalf * .6f || std::fabs(p.pos.z - w.boxPos.z) > w.boxHalf * .6f)
                w.order.neat = false;
        } else {
            // Not on this order: set it down beside the box.
            p.state = PART_TABLE;
            p.pos = besideBox(a, int(i));
            a.showMessage(std::string(w.data.catalog.toy(k).name) + " is not on this order", 2.5f);
        }
    }
    // Only the shift packs orders: after the night's last box the bench's order stays full through the evening, and it
    // was paid again every step (found by RoboCell.Core.Game.Save: 245 boxes in four seconds of evening).
    if (c.phase == DayPhase::Shift && w.order.items() > 0 && w.order.packed() == w.order.items()) completeOrder(a);
    // Toys rest on what is under them: one whose support was taken away falls onto the next thing down.
    for (int i = 0; i < int(a.parts.size()); ++i) {
        Part& p = a.parts[i];
        if (p.kind < 0 || (p.state != PART_TABLE && p.state != PART_BIN)) continue;
        const float rest = restingHeight(a, i);
        if (p.pos.y <= rest + .005f) continue;
        p.slipped = p.state == PART_TABLE;
        p.state = PART_FALLING;
        p.vy = 0;
        p.landY = rest;
    }
}

} // namespace RoboCell
