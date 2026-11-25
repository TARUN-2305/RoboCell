#include "RoboCell/Simulation.h"
#include <cmath>
#include <algorithm>

namespace RoboCell {
bool graspAligned(const App& state,const Part& part) {
    const Vec3 end=state.pose.tip;
    const Vec3 target=partGraspPoint(part);
    const float y=end.y-target.y;
    const float dx=end.x-target.x, dz=end.z-target.z;
    const float radius=state.graspRadius+std::max(0.f,y)*std::tan(deg2rad(state.graspHalfAngle));
    return y>=-state.graspRadius && y<=state.graspHeight && dx*dx+dz*dz<=radius*radius &&
        std::abs(state.pose.pitch+90)<=state.graspAngleTolerance;
}

void observeDrop(App& state,int index,const Vec3& position,bool settled) {
    if (!state.physicalDrops || index<0 || index>=int(state.parts.size())) return;
    auto& part=state.parts[index];
    if (part.state!=PART_FALLING) return;
    part.pos=position;
    if (!settled) return;
    ++state.physicalLandings;
    if (part.slipped) { part.state=PART_TABLE; return; }
    for (auto& bin:state.bins) {
        if (std::abs(position.x-bin.pos.x)>.42f || std::abs(position.z-bin.pos.z)>.42f ||
            position.y<bin.pos.y-.05f || position.y>bin.pos.y+1.f) continue;
        ++bin.count;
        part.state=PART_BIN;
        if (bin.colorIndex!=part.colorIndex) {
            ++state.wrongBinCount;
            state.showMessage("Dropped in the wrong bin");
        }
        return;
    }
    part.state=PART_TABLE;
    state.showMessage("Dropped outside the bin");
}
}
