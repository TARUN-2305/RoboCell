#pragma once
#include "RoboCell/arm/Arm.h"

namespace RoboCell {

struct ProfileMove {
    float duration;
    float peakVelocity;
    float peakAcceleration;
};

// Distance, velocity and acceleration must use the same joint-space unit.
ROBOCELLCORE_API ProfileMove planProfile(MotionProfile profile, float distance,
    float velocityLimit, float accelerationLimit, float minimumTime);
ROBOCELLCORE_API float profilePosition(MotionProfile profile,float progress);

}
