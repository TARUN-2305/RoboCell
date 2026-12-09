// StateHash.cpp - FNV-1a digest of the simulation state that a replay must reproduce bit for bit.
// Presentation-only fields (messages, mini-map window, view settings, telemetry) are excluded.
#include "RoboCell/Simulation.h"
#include <cstring>

namespace RoboCell {
namespace {
struct Digest {
    uint64_t value=1469598103934665603ull;
    void bytes(const void* data,size_t size) {
        const auto* p=static_cast<const unsigned char*>(data);
        for (size_t i=0;i<size;++i) { value^=p[i]; value*=1099511628211ull; }
    }
    template<class T> void add(const T& v) { bytes(&v,sizeof v); }
    void add(float v) { uint32_t bits; std::memcpy(&bits,&v,sizeof bits); add(bits); }
    void add(double v) { uint64_t bits; std::memcpy(&bits,&v,sizeof bits); add(bits); }
    void add(bool v) { add(uint8_t(v)); }
    void add(const Vec3& v) { add(v.x); add(v.y); add(v.z); }
};
}

uint64_t stateHash(const App& a) {
    Digest d;
    for (float v:a.arm.theta) d.add(v);
    d.add(a.arm.t); d.add(a.arm.duration); d.add(a.arm.moving); d.add(a.arm.halted);
    d.add(a.arm.mode); d.add(a.arm.heldPart); d.add(a.arm.elbowUp); d.add(a.arm.colliding);
    d.add(uint32_t(a.parts.size()));
    for (const auto& p:a.parts) { d.add(p.pos); d.add(p.state); d.add(p.colorIndex); d.add(p.vy); d.add(p.slipped); }
    for (const auto& b:a.bins) d.add(b.count);
    d.add(a.fsm.running); d.add(a.fsm.state); d.add(a.fsm.resumeState); d.add(a.fsm.part); d.add(a.fsm.bin);
    d.add(a.fsm.wait); d.add(a.fsm.recoverAttempts);
    d.add(a.collisionCount); d.add(a.wrongBinCount); d.add(a.physicalLandings);
    d.add(a.op.pos); d.add(a.op.patrolT);
    d.add(a.traffic.workers); d.add(a.traffic.elapsed);
    for (const auto& p:a.traffic.positions) d.add(p);
    d.add(a.traffic.forklift);
    d.add(a.feed.enabled); d.add(a.feed.scannedColour); d.add(int(a.feed.pending)); d.add(int(a.feed.active));
    d.add(a.guards.tick); d.add(int(a.guards.emergency)); d.add(int(a.guards.light)); d.add(a.guards.speed);
    d.add(a.guards.recorded);
    d.add(a.energy.total);
    d.add(a.force.smooth);
    d.add(uint32_t(a.teach.waypoints.size()));
    for (const auto& w:a.teach.waypoints) for (float v:w) d.add(v);
    d.add(a.teach.playing); d.add(a.teach.index);
    d.add(a.shiftScore.incidents); d.add(a.shiftScore.bypassCredited); d.add(a.shiftScore.bypassParts);
    if (a.claw.enabled) {
        d.add(a.claw.target); d.add(a.claw.velocity); d.add(a.claw.input); d.add(a.claw.roll);
        d.add(a.claw.rollInput); d.add(a.claw.gentle); d.add(a.claw.autoLift); d.add(a.claw.travel);
    }
    if (a.workshop.enabled) {
        const auto& w=a.workshop;
        d.add(w.rng); d.add(w.coins); d.add(w.ordersDone); d.add(w.padLevel); d.add(int(w.tool));
        d.add(w.grips); d.add(w.slips); d.add(w.drops);
        for (bool owned:w.owned) d.add(owned);
        d.add(w.order.number); d.add(w.order.shop); d.add(w.order.dropped); d.add(w.order.neat);
        const auto& c=w.cycle;
        d.add(c.day); d.add(int(c.phase)); d.add(c.phaseTime); d.add(c.minutes); d.add(c.ordersToday);
        d.add(c.today.orders); d.add(c.today.stars); d.add(c.today.earned); d.add(c.today.electricity);
        d.add(uint32_t(w.story.fired.size()));
        for (int beat:w.story.fired) d.add(beat);
        for (int k=0;k<TOY_KINDS;++k) { d.add(w.order.need[k]); d.add(w.order.have[k]); }
        // The night's post and the dock (play-test 5, stage 3).
        d.add(uint32_t(w.tonight.size()));
        for (const auto& o:w.tonight) { d.add(o.number); d.add(o.shop); for (int k=0;k<TOY_KINDS;++k) d.add(o.need[k]); }
        d.add(uint32_t(w.post.letters.size())); d.add(w.post.arrived); d.add(w.post.loaded);
        for (const auto& l:w.post.letters) { d.add(int(l.kind)); d.add(l.ref); d.add(l.read); }
        d.add(w.dockBoxes); d.add(w.shipped);
        // The teach pendant and the names (Gate 07).
        const auto& t=w.pendant;
        d.add(uint32_t(t.points.size()));
        for (const auto& p:t.points) { d.add(p.at); d.add(p.roll); d.add(p.closed); }
        d.add(t.playing); d.add(t.next); d.add(t.loops); d.add(t.passesLeft); d.add(t.speedPercent);
        d.add(t.settle); d.add(t.stuck); d.add(t.runs);
        for (const std::string* name:{&w.keeperName,&w.armName}) {
            d.add(uint32_t(name->size()));
            for (char ch:*name) d.add(ch);
        }
        for (const auto& p:a.parts) { d.add(p.kind); d.add(p.yaw); d.add(p.gripLimit); d.add(p.packed); }
    }
    if (a.puzzle.level) {
        d.add(a.puzzle.level); d.add(a.puzzle.reached); d.add(a.puzzle.complete);
        d.add(a.puzzle.failed); d.add(a.puzzle.awaitingArrival);
        for (float value:a.puzzle.draft) d.add(value);
        for (float target:a.puzzle.targets) d.add(target);
    }
    return d.value;
}
}
