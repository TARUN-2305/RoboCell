// Pendant.cpp - the teach pendant (docs/12 §8, §12) and the keeper's names (§21). See game/Pendant.h.
#include "RoboCell/game/Pendant.h"
#include "RoboCell/game/Workshop.h"
#include "RoboCell/App.h"
#include "RoboCell/Simulation.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace RoboCell {
namespace {
// Speed 25% moves like Shift (gentle), 100% like the free claw; in between is a straight blend of both limits.
float blend(const App& a, float gentle, float full) {
    const float f = clampf((float(a.workshop.pendant.speedPercent) - 25.f) / 75.f, 0, 1);
    return gentle + (full - gentle) * f;
}
float angleTo(float from, float to) {
    float d = std::fmod(to - from + 540.f, 360.f) - 180.f;
    return d;
}
// Closed on a toy (the fingers stop at its faces, often more than half open) or on nothing.
bool jawsClosed(const App& a) { return a.arm.heldPart >= 0 || a.arm.theta[J_GRIPPER] < .5f; }
void touch(Pendant& p) { ++p.serial; }
void beginLeg(Pendant& p) { p.closest = 1e9f; p.stuck = 0; p.settle = 0; }
void advance(App& a) {
    Pendant& p = a.workshop.pendant;
    beginLeg(p);
    if (++p.next < int(p.points.size())) return;
    ++p.runs;
    if (--p.passesLeft > 0) { p.next = 0; touch(p); return; }
    char text[96];
    std::snprintf(text, sizeof text, "The program has run. %s waits for you",
                  a.workshop.armName.empty() ? "The arm" : a.workshop.armName.c_str());
    pendantStop(a, text);
}
} // namespace

bool pendantOwned(const App& a) { return a.workshop.enabled && a.workshop.cycle.day >= a.workshop.data.pendant.fromDay; }
bool pendantLoopsOwned(const App& a) { return a.workshop.enabled && a.workshop.cycle.day >= a.workshop.data.pendant.loopsFromDay; }

bool pendantRecord(App& a) {
    Pendant& p = a.workshop.pendant;
    if (!pendantOwned(a) || p.playing) return false;
    if (int(p.points.size()) >= a.workshop.data.pendant.maxPoints) {
        a.showMessage("The pendant is full. Backspace removes the last waypoint", 3);
        return false;
    }
    p.points.push_back({a.claw.target, a.claw.roll, jawsClosed(a)});
    touch(p);
    char text[80];
    std::snprintf(text, sizeof text, "Waypoint %d recorded, jaws %s", int(p.points.size()), jawsClosed(a) ? "closed" : "open");
    a.showMessage(text, 2.5f);
    return true;
}

bool pendantUndo(App& a) {
    Pendant& p = a.workshop.pendant;
    if (!pendantOwned(a) || p.playing || p.points.empty()) return false;
    p.points.pop_back();
    touch(p);
    char text[64];
    std::snprintf(text, sizeof text, "Waypoint %d removed", int(p.points.size()) + 1);
    a.showMessage(text, 2);
    return true;
}

bool pendantClear(App& a) {
    Pendant& p = a.workshop.pendant;
    if (!pendantOwned(a) || p.playing || p.points.empty()) return false;
    p.points.clear();
    touch(p);
    a.showMessage("The program is cleared", 2);
    return true;
}

bool pendantPlay(App& a) {
    auto& w = a.workshop;
    Pendant& p = w.pendant;
    if (!pendantOwned(a) || p.playing) return false;
    if (p.points.empty()) { a.showMessage("Record a waypoint first (P marks where the claw is)", 3); return false; }
    if (w.cycle.phase != DayPhase::Shift) { a.showMessage("Programs run during the shift", 2.5f); return false; }
    if (a.arm.halted) return false;
    p.playing = true;
    p.next = 0;
    p.passesLeft = std::max(1, p.loops);
    beginLeg(p);
    touch(p);
    a.claw.autoLift = false;
    char text[96];
    std::snprintf(text, sizeof text, "Playing the program: %d waypoint%s, %d time%s, %d%%", int(p.points.size()),
                  p.points.size() == 1 ? "" : "s", p.passesLeft, p.passesLeft == 1 ? "" : "s", p.speedPercent);
    a.showMessage(text, 3);
    return true;
}

void pendantStop(App& a, const char* why) {
    Pendant& p = a.workshop.pendant;
    if (!p.playing) return;
    p.playing = false;
    p.passesLeft = 0;
    p.settle = 0;
    touch(p);
    if (why) a.showMessage(why, 3);
}

bool pendantSetLoops(App& a, int loops) {
    Pendant& p = a.workshop.pendant;
    if (!pendantLoopsOwned(a) || p.playing || loops < 1 || loops > 9) return false;
    p.loops = loops;
    touch(p);
    char text[48];
    std::snprintf(text, sizeof text, "Loops: %d", loops);
    a.showMessage(text, 2);
    return true;
}

bool pendantSetSpeed(App& a, int percent) {
    Pendant& p = a.workshop.pendant;
    if (!pendantLoopsOwned(a) || p.playing || percent < 25 || percent > 100 || percent % 25) return false;
    p.speedPercent = percent;
    touch(p);
    char text[64];
    std::snprintf(text, sizeof text, percent == 25 ? "Speed: %d%% (as gentle as Shift)" : "Speed: %d%%", percent);
    a.showMessage(text, 2);
    return true;
}

bool pendantCommand(App& a, PendantOp op, int value) {
    switch (op) {
    case PendantOp::Record: return pendantRecord(a);
    case PendantOp::Undo: return pendantUndo(a);
    case PendantOp::Clear: return pendantClear(a);
    case PendantOp::Play: return pendantPlay(a);
    case PendantOp::Stop: { const bool was = a.workshop.pendant.playing; pendantStop(a, "The program stopped"); return was; }
    case PendantOp::Loops: return pendantSetLoops(a, value);
    case PendantOp::Speed: return pendantSetSpeed(a, value);
    }
    return false;
}

void pendantSteer(App& a, Vec3& goal, float& accel, float& rollGoal, bool& hasRoll) {
    const Pendant& p = a.workshop.pendant;
    const ClawState& c = a.claw;
    hasRoll = false;
    goal = Vec3{};
    accel = blend(a, c.gentleAccel, c.accel);
    if (p.settle > 0 || p.next < 0 || p.next >= int(p.points.size())) return;   // hold still while the jaws work
    const ClawWaypoint& wp = p.points[p.next];
    const Vec3 e = wp.at - c.target;
    const float d = e.length();
    // Brake to arrive: never faster than the speed that can still stop in the distance left.
    const float v = std::min(blend(a, c.gentleSpeed, c.speed), std::sqrt(2.f * accel * std::max(0.f, d - .002f)) * .9f);
    if (d > 1e-5f) goal = e * (v / d);
    rollGoal = wp.roll;
    hasRoll = true;
}

void pendantAfterMove(App& a, float dt) {
    Pendant& p = a.workshop.pendant;
    if (!p.playing) return;
    if (p.next < 0 || p.next >= int(p.points.size())) { pendantStop(a); return; }
    if (p.settle > 0) {
        p.settle -= dt;
        if (p.settle <= 0) advance(a);
        return;
    }
    const ClawWaypoint& wp = p.points[p.next];
    const ClawState& c = a.claw;
    const float d = (wp.at - c.target).length();
    if (d < .012f && std::fabs(angleTo(c.roll, wp.roll)) < 1.5f && c.velocity.length() < .06f) {
        if (wp.closed != jawsClosed(a)) {
            clawGrip(a);
            a.claw.autoLift = false;
            p.settle = std::max(dt, a.workshop.data.pendant.settleSeconds);
        } else advance(a);
        return;
    }
    // Something solid in the way (a toy, the box wall): the claw slides along it and stops getting closer.
    if (d < p.closest - .005f) { p.closest = d; p.stuck = 0; }
    else if ((p.stuck += dt) > 2.5f) {
        char text[96];
        std::snprintf(text, sizeof text, "Something is in the way of waypoint %d. The program stopped", p.next + 1);
        pendantStop(a, text);
    }
}

std::string cleanName(const std::string& name) {
    std::string out;
    bool space = false;
    for (char ch : name) {
        const unsigned char u = static_cast<unsigned char>(ch);
        const bool ok = (u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z') || (u >= '0' && u <= '9') || ch == '-' || ch == '\'' || ch == '.';
        if (ch == ' ' || ch == '\t') { space = !out.empty(); continue; }
        if (!ok) return {};
        if (space) { out += ' '; space = false; }
        out += ch;
    }
    if (out.empty() || out.size() > 16) return {};
    return out;
}

bool setName(App& a, NameKind which, const std::string& name) {
    auto& w = a.workshop;
    const std::string clean = cleanName(name);
    if (!w.enabled || clean.empty()) return false;
    (which == NameKind::Keeper ? w.keeperName : w.armName) = clean;
    return true;
}

} // namespace RoboCell
