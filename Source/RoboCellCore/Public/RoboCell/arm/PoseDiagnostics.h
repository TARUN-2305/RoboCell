#pragma once
#include "RoboCell/Simulation.h"

namespace RoboCell {
ROBOCELLCORE_API std::string poseWarning(const ArmState& arm,float warningDegrees);
ROBOCELLCORE_API IKResult chooseElbow(const App& state,const Vec3& target,float out[J_COUNT],
    float& usedApproach,int& rejected,std::string& collision);
}
