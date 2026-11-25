#include "RoboCell/arm/EnergyMeter.h"

namespace RoboCell {
void EnergyMeter::sample(const ArmState& arm,float dt) {
    if (!enabled || dt<=0) { sampled=false; return; }
    for (int i=0;i<J_GRIPPER;++i) {
        if (sampled) {
            const double velocity=deg2rad(arm.theta[i]-previous[i])/dt;
            const double increment=gain*velocity*velocity*dt;
            perAxis[i]+=increment;
            total+=increment;
        }
        previous[i]=arm.theta[i];
    }
    sampled=true;
}
}
