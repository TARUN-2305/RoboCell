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
// How high to carry the held toy so it clears everything resting in and around the box (two ducks stacked stand
// 94 cm; found by the 20-night pacing simulation, where the pilot pushed a block against such a stack all night).
float carryClearance(const App& a, float hang) {
    const auto& w = a.workshop;
    float top = 0;
    for (int i = 0; i < int(a.parts.size()); ++i) {
        const Part& p = a.parts[i];
        if (i == a.arm.heldPart || p.kind < 0 || (p.state != PART_BIN && p.state != PART_TABLE)) continue;
        if (std::fabs(p.pos.x - w.boxPos.x) > w.boxHalf + .5f || std::fabs(p.pos.z - w.boxPos.z) > w.boxHalf + .5f) continue;
        top = std::max(top, p.pos.y + w.data.catalog.toy(ToyKind(p.kind)).height);
    }
    return std::min(a.claw.maxHeight, std::max(a.claw.carryHeight, top + hang + .08f));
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
    // Waits out the pilot's pause before an action; true when it may act now.
    auto ready = [&]() {
        if (pilot.waited < int(pilot.pause * 60.f)) { ++pilot.waited; return false; }
        pilot.waited = 0;
        return true;
    };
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
            if (!w.post.letters[i].read) { if (ready()) out.read = i; return out; }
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
    // The teach pendant: hands off while a program plays; record the carry once with the first toy, then play it.
    const Pendant& pd = w.pendant;
    const bool teaching = pilot.teach && pendantOwned(a);
    const Vec3 hopperMiddle{(w.hopperMin.x + w.hopperMax.x) * .5f, c.carryHeight, 0};
    // The program is taught high over the box, so toys stacked in it never stand in the way (an approach height).
    const float teachHeight = std::min(c.maxHeight, c.carryHeight + .6f);
    if (teaching && pd.playing) return out;
    if (a.arm.heldPart < 0) { pilot.byHand = -1; pilot.runsAtPlay = -1; pilot.dropFor = -1; }
    if (teaching && a.arm.heldPart >= 0 && pilot.runsAtPlay >= 0) {
        // The program stopped (the keeper's pilot never touches it while it plays): if it did not finish with this toy
        // still held, carry this one by hand.
        if (pd.runs == pilot.runsAtPlay) pilot.byHand = a.arm.heldPart;
        pilot.runsAtPlay = -1;
    }
    if (teaching && a.arm.heldPart >= 0 && pilot.byHand != a.arm.heldPart) {
        if (pd.points.size() >= 3) {
            // M.'s night-4 note: a wobbly toy likes it slow.
            const int want = w.lastGrip.outcome == GripOutcome::Wobbly ? 25 : 100;
            if (pendantLoopsOwned(a) && pd.speedPercent != want) { out.pendant = int(PendantOp::Speed); out.pendantValue = want; return out; }
            if (ready()) { out.pendant = int(PendantOp::Play); pilot.runsAtPlay = pd.runs; }
            return out;
        }
        if (pd.points.empty()) {
            const Part& held = a.parts[a.arm.heldPart];
            if (steer({w.boxPos.x - held.holdOffset.x, teachHeight, w.boxPos.z - held.holdOffset.z}) < .01f &&
                c.velocity.length() < .03f) out.pendant = int(PendantOp::Record);
            return out;
        }
        if (pd.points.size() == 1) { if (ready()) out.grip = true; return out; }
    }
    if (teaching && a.arm.heldPart < 0 && a.arm.theta[J_GRIPPER] >= .5f && (pd.points.size() == 1 || pd.points.size() == 2)) {
        if (pd.points.size() == 1) out.pendant = int(PendantOp::Record);   // let go over the box: jaws open
        else if (steer({hopperMiddle.x, teachHeight, hopperMiddle.z}) < .01f && c.velocity.length() < .03f) out.pendant = int(PendantOp::Record);
        return out;
    }
    if (a.arm.heldPart >= 0) {
        // A free corner of the box, so toys sit side by side; the middle (on top) once the corners are full.
        const Part& held = a.parts[a.arm.heldPart];
        if (pilot.dropFor != a.arm.heldPart) {
            pilot.dropFor = a.arm.heldPart;
            pilot.dropSpot = w.boxPos;
            for (const Vec3 d : {Vec3(-.22f, 0, -.22f), Vec3(.22f, 0, .22f), Vec3(-.22f, 0, .22f), Vec3(.22f, 0, -.22f)})
                if (toyFits(a, held.kind, w.boxPos + d, held.yaw, a.arm.heldPart, .02f)) { pilot.dropSpot = w.boxPos + d; break; }
        }
        const Vec3 spot = pilot.dropSpot;
        if (steer({spot.x - held.holdOffset.x, carryClearance(a, -held.holdOffset.y), spot.z - held.holdOffset.z}) < .04f &&
            c.velocity.length() < .05f &&
            ready())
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
    // A tall toy (a plush bear) stops the palm before the fingertips reach grabY: grip where the claw comes to rest, as a
    // person would, as long as the fingers straddle it (clawGrip's rule: below 80% of its height).
    const bool low = std::fabs(a.pose.tip.y - grabY) < .02f || (clawResting(a) && a.pose.tip.y < p.pos.y + spec.height * .75f);
    if (low && c.velocity.length() < .05f && ready()) out.grip = true;
    return out;
}

void applyPilot(App& a, const PilotCommand& cmd) {
    if (cmd.buy) buyUpgrade(a, cmd.upgrade);
    if (cmd.switchTool) cycleTool(a);
    setClawInput(a, cmd.move, cmd.roll, cmd.gentle);
    if (cmd.grip) clawGrip(a);
    if (cmd.read >= 0) readLetter(a, cmd.read);
    if (cmd.pendant >= 0) pendantCommand(a, PendantOp(cmd.pendant), cmd.pendantValue);
    if (cmd.advance) {
        if (a.workshop.cycle.phase == DayPhase::Morning) startShift(a);
        else if (a.workshop.cycle.phase == DayPhase::Evening) nextDay(a);
    }
}

} // namespace RoboCell
