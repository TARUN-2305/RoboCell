#include "RoboCell/Simulation.h"
#include <algorithm>
#include <cmath>

namespace RoboCell {
bool sweptPoseCollides(const App& state,const float target[J_COUNT],bool hits[3],std::string& reason) {
    float distance=0;
    for (int joint=0;joint<J_GRIPPER;++joint)
        distance=std::max(distance,std::abs(target[joint]-state.arm.theta[joint]));
    const int steps=std::max(1,int(std::ceil(distance/state.sweepDegrees)));
    for (int step=1;step<steps;++step) {
        const float u=float(step)/steps;
        float pose[J_COUNT];
        for (int joint=0;joint<J_COUNT;++joint)
            pose[joint]=state.arm.theta[joint]+u*(target[joint]-state.arm.theta[joint]);
        if (armPoseCollides(state,pose,hits,&reason)) return true;
    }
    return armPoseCollides(state,target,hits,&reason);
}
}
