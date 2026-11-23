#include "RoboCell/arm/MotionProfile.h"
#include <algorithm>
#include <cmath>

namespace RoboCell {

ProfileMove planProfile(MotionProfile profile, float distance, float velocityLimit,
                        float accelerationLimit, float minimumTime) {
    // Peak derivatives of the normalised distance function over u in [0,1].
    float velocity=1.5f, acceleration=6.f;
    if (profile==MotionProfile::Trapezoidal) {
        velocity=4.f/3;
        acceleration=16.f/3;
    } else if (profile==MotionProfile::SCurve) {
        velocity=1.875f;
        acceleration=10.f/std::sqrt(3.f);
    }
    const float travel=std::abs(distance);
    const float duration=std::max({minimumTime,travel*velocity/velocityLimit,
                                   std::sqrt(travel*acceleration/accelerationLimit)});
    if (duration<=0) return {0,0,0};
    return {duration,travel*velocity/duration,travel*acceleration/(duration*duration)};
}

float profilePosition(MotionProfile profile,float progress) {
    const float u=std::clamp(progress,0.f,1.f);
    if (profile==MotionProfile::SCurve) {
        const double x=u;
        return float(x*x*x*(10.0+x*(-15.0+6.0*x)));
    }
    if (profile==MotionProfile::Trapezoidal) {
        constexpr float ramp=.25f, speed=4.f/3.f;
        if (u<ramp) return .5f*speed*u*u/ramp;
        if (u>1-ramp) {
            const float remaining=1-u;
            return 1-.5f*speed*remaining*remaining/ramp;
        }
        return speed*(u-.5f*ramp);
    }
    return u*u*(3.f-2.f*u);
}
}
