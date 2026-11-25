#include "RoboCell/Conveyor.h"
#include "RoboCell/App.h"
#include <algorithm>

namespace RoboCell {
void prepareFeed(App& state) {
    auto random=state.feed.seed;
    for (auto& part:state.parts) {
        random=1664525u*random+1013904223u;
        const float offset=float(random>>8)/16777216.f*2-1;
        part.pos={state.feed.entryX,0,offset*state.feed.laneVariation};
        part.state=PART_QUEUED;
    }
    state.feed.scannedColour=-1;
}

void advanceFeed(App& state,float dt) {
    if (state.arm.halted) return;
    Part* next=nullptr;
    for (auto& part:state.parts) {
        if (part.state==PART_TABLE && !part.unreachable) return;
        if (part.state==PART_ON_BELT || (!next && part.state==PART_QUEUED)) next=&part;
    }
    if (!next) return;
    next->state=PART_ON_BELT;
    next->pos.x=std::max(state.feed.pickupX,next->pos.x-state.feed.beltSpeed*dt);
    if (next->pos.x<=state.feed.pickupX) next->state=PART_TABLE;
}
}
