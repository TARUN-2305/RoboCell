#include "ArmConfigAsset.h"

UArmConfigAsset::UArmConfigAsset() {
    Minimum.Append(RoboCell::JOINT_MIN,RoboCell::J_COUNT);
    Maximum.Append(RoboCell::JOINT_MAX,RoboCell::J_COUNT);
}
bool UArmConfigAsset::Apply(RoboCell::ArmState& Arm) const {
    using namespace RoboCell;
    if (!FMath::IsFinite(VelocityLimit) || !FMath::IsFinite(AccelerationLimit) ||
        VelocityLimit<=0 || AccelerationLimit<=0 || !FMath::IsFinite(WarningDegrees) || WarningDegrees<0 || WarningDegrees>90) return false;
    if (Minimum.Num()!=J_COUNT || Maximum.Num()!=J_COUNT) return false;
    for (int I=0;I<J_COUNT;++I) {
        if (!FMath::IsFinite(Minimum[I]) || !FMath::IsFinite(Maximum[I]) ||
            Minimum[I]<JOINT_MIN[I] || Maximum[I]>JOINT_MAX[I] ||
            Minimum[I]>HOME_POSE[I] || Maximum[I]<HOME_POSE[I] ||
            Minimum[I]>Arm.theta[I] || Maximum[I]<Arm.theta[I]) return false;
    }
    for (int I=0;I<J_COUNT;++I) {
        Arm.lower[I]=Minimum[I];
        Arm.upper[I]=Maximum[I];
    }
    Arm.warningDegrees=WarningDegrees;
    Arm.velocityLimit=VelocityLimit;
    Arm.accelerationLimit=AccelerationLimit;
    Arm.useConfiguredLimits=true;
    return true;
}
