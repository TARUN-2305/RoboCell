// Pilot.cpp - scripted claw player: buy, pick the tool, line up, turn the jaws, descend, grip, carry
// gently to the box, release. Reads state only; every action goes through the same claw inputs as a player.
#include "RoboCell/game/Pilot.h"
#include "RoboCell/game/Contact.h"
#include "RoboCell/Simulation.h"
#include <algorithm>
#include <cmath>

namespace RoboCell {
namespace {
bool wanted(const App& a, int i) {
    if (i < 0 || i >= int(a.parts.size())) return false;
    const Part& p = a.parts[i];
    return p.kind >= 0 && p.state == PART_TABLE && orderNeeds(a, ToyKind(p.kind));
}
// The arm's base stands in the middle of the bench and the tip cannot pass within minReach of it. When the straight
// line to the goal cuts that close, head for a point further round the base instead, as a person would.
Vec3 aroundBase(const ClawState& c, const Vec3& goal) {
    const float px = c.target.x, pz = c.target.z, dx = goal.x - px, dz = goal.z - pz, len2 = dx * dx + dz * dz;
    if (len2 < 1e-6f) return goal;
    const float t = clampf(-(px * dx + pz * dz) / len2, 0, 1);
    const float cx = px + dx * t, cz = pz + dz * t, keep = c.minReach + .5f;
    if (cx * cx + cz * cz >= keep * keep) return goal;
    const float from = std::atan2(pz, px);
    float turn = std::atan2(goal.z, goal.x) - from;
    while (turn > PI_F) turn -= 2 * PI_F;
    while (turn < -PI_F) turn += 2 * PI_F;
    const float angle = from + clampf(turn, -.7f, .7f);
    const float r = std::max(keep + .1f, std::sqrt(px * px + pz * pz));
    return {r * std::cos(angle), goal.y, r * std::sin(angle)};
}
float signedFold(float d, float period) {
    d = std::fmod(d, period);
    if (d > period * .5f) d -= period;
    if (d < -period * .5f) d += period;
    return d;
}
}

PilotCommand pilotStep(const App& a, Pilot& pilot) {
    PilotCommand out;
    const auto& w = a.workshop;
    const auto& c = a.claw;
    if (!w.enabled || !c.enabled) return out;
    auto buy = [&]() {
        if (pilot.shop)
            for (int u = 0; u < int(Upgrade::Count); ++u)
                if (!w.owned[u] && upgradeAvailable(w, Upgrade(u)) && w.coins >= w.data.upgrades[u].cost) {
                    out.buy = true;
                    out.upgrade = Upgrade(u);
                    return true;
                }
        return false;
    };
    if (w.cycle.phase == DayPhase::Morning) {
        // Play-test 5, stage 3: wait for the lorry, read the mail one letter a step, then start the shift. A pilot that
        // watches the morning leaves the mail for the shift's start to open.
        if (!pilot.skipRitual || !w.post.arrived) return out;
        for (int i = 0; i < int(w.post.letters.size()); ++i)
            if (!w.post.letters[i].read) { out.read = i; return out; }
        out.advance = true;
        return out;
    }
    if (w.cycle.phase == DayPhase::Evening) { if (!buy()) out.advance = pilot.nextDay; return out; }
    auto steer = [&](const Vec3& goal) {
        const Vec3 e = aroundBase(c, goal) - c.target;
        out.move = {clampf(e.x * 4, -1, 1), clampf(e.y * 4, -1, 1), clampf(e.z * 4, -1, 1)};
        const float flat = std::sqrt((goal.x - c.target.x) * (goal.x - c.target.x) + (goal.z - c.target.z) * (goal.z - c.target.z));
        out.gentle = flat < .45f || a.arm.heldPart >= 0;
        return flat;
    };
    if (a.arm.heldPart >= 0) {
        // A free corner of the box, so toys sit side by side; the middle (on top) once the corners are full.
        const Part& held = a.parts[a.arm.heldPart];
        Vec3 spot = w.boxPos;
        for (const Vec3 d : {Vec3(-.22f, 0, -.22f), Vec3(.22f, 0, .22f), Vec3(-.22f, 0, .22f), Vec3(.22f, 0, -.22f)})
            if (toyFits(a, held.kind, w.boxPos + d, held.yaw, a.arm.heldPart, .02f)) { spot = w.boxPos + d; break; }
        if (steer({spot.x - held.holdOffset.x, c.carryHeight, spot.z - held.holdOffset.z}) < .04f && c.velocity.length() < .05f)
            out.grip = true;
        return out;
    }
    if (buy()) return out;
    if (a.arm.theta[J_GRIPPER] < .5f) { out.grip = true; return out; }   // reopen after a miss
    if (!wanted(a, pilot.toy)) {
        pilot.toy = -1;
        float best = 1e9f;
        for (int i = 0; i < int(a.parts.size()); ++i) {
            if (!wanted(a, i)) continue;
            const Vec3 d = a.parts[i].pos - c.target;
            const float dist = d.x * d.x + d.z * d.z;
            if (dist < best) { best = dist; pilot.toy = i; }
        }
    }
    if (pilot.toy < 0) { steer({(w.hopperMin.x + w.hopperMax.x) * .5f, c.carryHeight, 0}); return out; }
    const Part& p = a.parts[pilot.toy];
    const ToyKind kind = ToyKind(p.kind);
    const ToolKind want = kind == ToyKind::Ball && w.owned[int(Upgrade::VJaws)] ? ToolKind::VJaws : ToolKind::Jaws;
    if (want != w.tool) { out.switchTool = true; return out; }
    const ToySpec& spec = w.data.catalog.toy(kind);
    if (spec.yawPeriod > 0) {
        const float d = signedFold(p.yaw - jawYaw(a), spec.yawPeriod);
        if (std::fabs(d) > 2) out.roll = d > 0 ? 1 : -1;
    }
    const float grabY = p.pos.y + spec.height * .45f;
    const float flat = std::sqrt((p.pos.x - c.target.x) * (p.pos.x - c.target.x) + (p.pos.z - c.target.z) * (p.pos.z - c.target.z));
    if (flat > .015f || out.roll != 0) {
        // Travel at carry height; only refine at the current height once nearly above the toy.
        steer({p.pos.x, flat > .2f ? c.carryHeight : c.target.y, p.pos.z});
        return out;
    }
    steer({p.pos.x, grabY, p.pos.z});
    out.gentle = true;
    if (std::fabs(a.pose.tip.y - grabY) < .02f && c.velocity.length() < .05f) out.grip = true;
    return out;
}

void applyPilot(App& a, const PilotCommand& cmd) {
    if (cmd.buy) buyUpgrade(a, cmd.upgrade);
    if (cmd.switchTool) cycleTool(a);
    setClawInput(a, cmd.move, cmd.roll, cmd.gentle);
    if (cmd.grip) clawGrip(a);
    if (cmd.read >= 0) readLetter(a, cmd.read);
    if (cmd.advance) {
        if (a.workshop.cycle.phase == DayPhase::Morning) startShift(a);
        else if (a.workshop.cycle.phase == DayPhase::Evening) nextDay(a);
    }
}

} // namespace RoboCell
