#include "RoboCell/arm/PoseDiagnostics.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace RoboCell {
std::string poseWarning(const ArmState& arm,float warningDegrees) {
    const float bend=std::abs(arm.theta[J_ELBOW]);
    if (bend<=warningDegrees || 180-bend<=warningDegrees) return "Near elbow singularity";
    for (int i=0;i<J_GRIPPER;++i) {
        const float minimum=arm.useConfiguredLimits ? arm.lower[i] : JOINT_MIN[i];
        const float maximum=arm.useConfiguredLimits ? arm.upper[i] : JOINT_MAX[i];
        if (arm.theta[i]-minimum<=warningDegrees || maximum-arm.theta[i]<=warningDegrees)
            return std::string(JOINT_NAMES[i])+" near limit";
    }
    return {};
}

IKResult chooseElbow(const App& state,const Vec3& target,float out[J_COUNT],
                     float& usedApproach,int& rejected,std::string& collision) {
    bool limited=false;
    // Prefer the standard vertical approach. Try a tilt only when both elbows fail.
    for (float pitch:{-90.f,-75.f,-60.f,-45.f,-30.f,-15.f,0.f}) {
        float best=std::numeric_limits<float>::infinity();
        for (bool elbow:{state.arm.elbowUp,!state.arm.elbowUp}) {
            float candidate[J_COUNT];
            const auto result=solveIK(state.arm,target,pitch,elbow,candidate,&rejected);
            if (result!=IK_OK) { limited|=result==IK_JOINT_LIMIT; continue; }
            bool hits[3]; std::string why;
            if (armPoseCollides(state,candidate,hits,&why)) { collision=why; continue; }
            float travel=0;
            for (int i=0;i<J_GRIPPER;++i) travel+=std::abs(candidate[i]-state.arm.theta[i]);
            if (travel<best) {
                std::copy_n(candidate,J_COUNT,out);
                best=travel;
            }
        }
        if (std::isfinite(best)) { usedApproach=pitch; return IK_OK; }
    }
    if (!collision.empty()) return IK_COLLISION;
    return limited ? IK_JOINT_LIMIT : IK_UNREACHABLE;
}
}
