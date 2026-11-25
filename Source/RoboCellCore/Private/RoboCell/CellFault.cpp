#include "RoboCell/CellFault.h"
#include "RoboCell/Simulation.h"

namespace RoboCell {
const char* faultName(CellFault fault) {
    switch (fault) {
    case CellFault::Slip: return "Gripper slip";
    case CellFault::Sensor: return "Colour sensor dropout";
    case CellFault::Jam: return "Conveyor jam";
    case CellFault::BinFull: return "Destination bin full";
    default: return "Clear";
    }
}
bool requestFault(App& state,CellFault fault) {
    if (!state.feed.enabled || fault==CellFault::None || state.feed.pending!=CellFault::None ||
        state.feed.active!=CellFault::None || (fault==CellFault::Sensor && !state.feed.scan)) return false;
    state.feed.pending=fault;
    return true;
}
void updateFault(App& state) {
    auto& feed=state.feed;
    auto& f=state.fsm;
    if (feed.pending==CellFault::None || !f.running || state.arm.halted) return;
    switch (feed.pending) {
    case CellFault::Slip: if (state.arm.heldPart<0) return; break;
    case CellFault::Sensor: if (f.state!=FSM_SCAN) return; break;
    case CellFault::BinFull: if (f.state!=FSM_RELEASE) return; break;
    default: break;
    }
    feed.active=feed.pending;
    feed.pending=CellFault::None;
    feed.interrupted=f.state;
    if (feed.active==CellFault::Slip) {
        auto& dropped=state.parts[state.arm.heldPart];
        dropped.state=PART_FALLING;
        dropped.vy=0;
        dropped.landY=0;
        dropped.slipped=true;
        state.arm.heldPart=-1;
        state.arm.moving=false;
    }
    if (feed.active==CellFault::Sensor) feed.scannedColour=-1;
    f.state=FSM_FAULT;
    state.showMessage(faultName(feed.active));
}
bool resolveFault(App& state) {
    auto& feed=state.feed;
    auto& f=state.fsm;
    if (feed.active==CellFault::None || state.arm.halted || f.state!=FSM_FAULT) return false;
    if (feed.active==CellFault::Slip) {
        auto& part=state.parts[f.part];
        if (part.state==PART_FALLING) return false;
        part.slipped=false;
        part.pos.x=feed.entryX;
        part.pos.y=0;
        part.state=PART_QUEUED;
        f.state=FSM_RETRACT;
        f.issued=false;
    } else f.state=feed.interrupted;
    feed.active=CellFault::None;
    state.showMessage("Fault cleared");
    return true;
}
}
