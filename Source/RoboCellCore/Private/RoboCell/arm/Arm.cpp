// Arm.cpp - hierarchical model + forward kinematics + smooth interpolation.
#include "RoboCell/arm/Arm.h"
#include <cmath>
#include <algorithm>
#include "RoboCell/arm/MotionProfile.h"

namespace RoboCell {


const float JOINT_MIN[J_COUNT] = {-180.0f, -20.0f, -165.0f, -135.0f, 0.0f};
const float JOINT_MAX[J_COUNT] = { 180.0f, 160.0f,  165.0f,  135.0f, 1.0f};
const char* JOINT_NAMES[J_COUNT] = {"Base yaw", "Shoulder", "Elbow", "Wrist", "Gripper"};
const float HOME_POSE[J_COUNT] = {0.0f, 75.0f, -110.0f, -55.0f, 1.0f};


ArmPose computeFK(const ArmState& s, const float th[J_COUNT]) {
    ArmPose p;
    // Local transform of each joint relative to its parent.
    p.local[0] = Mat4::rotateY(th[J_BASE]);
    p.local[1] = Mat4::translate(0, s.baseH, 0) * Mat4::rotateZ(th[J_SHOULDER]);
    p.local[2] = Mat4::translate(s.L1, 0, 0) * Mat4::rotateZ(th[J_ELBOW]);
    p.local[3] = Mat4::translate(s.L2, 0, 0) * Mat4::rotateZ(th[J_WRIST]);
    p.local[4] = Mat4::translate(s.L3, 0, 0);

    // Composite (world) transform = product of locals from the root down.
    p.frame[0] = p.local[0];
    for (int i = 1; i < 5; ++i) p.frame[i] = p.frame[i - 1] * p.local[i];

    p.shoulder = p.frame[1].translation();
    p.elbow    = p.frame[2].translation();
    p.wrist    = p.frame[3].translation();
    p.tip      = p.frame[4].translation();
    p.pitch    = th[J_SHOULDER] + th[J_ELBOW] + th[J_WRIST];
    return p;
}

bool withinLimits(const float th[J_COUNT]) {
    for (int i = 0; i < J_COUNT; ++i)
        if (th[i] < JOINT_MIN[i] - 1e-3f || th[i] > JOINT_MAX[i] + 1e-3f) return false;
    return true;
}

int limitingJoint(const ArmState& arm, const float angles[J_COUNT]) {
    for (int i=0; i<J_COUNT; ++i) {
        const float lower=arm.useConfiguredLimits ? arm.lower[i] : JOINT_MIN[i];
        const float upper=arm.useConfiguredLimits ? arm.upper[i] : JOINT_MAX[i];
        if (angles[i]<lower-1.e-3f || angles[i]>upper+1.e-3f) return i;
    }
    return -1;
}

void clampToLimits(float th[J_COUNT]) {
    for (int i = 0; i < J_COUNT; ++i) th[i] = clampf(th[i], JOINT_MIN[i], JOINT_MAX[i]);
}

void armMoveTo(ArmState& s, const float goal[J_COUNT], float minDuration) {
    float maxDiff = 0;
    for (int i = 0; i < J_COUNT; ++i) {
        s.start[i] = s.theta[i];
        s.goal[i] = s.useConfiguredLimits ? clampf(goal[i],s.lower[i],s.upper[i]) : goal[i];
        float d = std::fabs(s.goal[i] - s.theta[i]);
        if (i == J_GRIPPER) d *= 60.0f;          // gripper 0..1 ~ 60 degrees of "work"
        maxDiff = std::max(maxDiff, d);
    }
    s.duration = std::max(minDuration, maxDiff / 90.0f * 0.9f);  // ~100 deg/s
    if (s.boundedMotion) {
        const auto plan=planProfile(s.profile,maxDiff,s.velocityLimit,s.accelerationLimit,minDuration);
        s.duration=plan.duration;
        s.peakVelocity=plan.peakVelocity;
        s.peakAcceleration=plan.peakAcceleration;
    }
    s.t = 0;
    s.moving = true;
}

bool armInterpolate(const ArmState& s, float dt, float out[J_COUNT], float& newT) {
    if (!s.moving) return false;
    newT = std::min(s.duration, s.t + (s.boundedMotion ? dt*s.speedOverride : dt));
    float u = s.duration > 0 ? newT / s.duration : 1.0f;
    float k = u * u * (3.0f - 2.0f * u);          // smoothstep 3u^2 - 2u^3
    if (s.boundedMotion) k=profilePosition(s.profile,u);
    for (int i = 0; i < J_COUNT; ++i) out[i] = s.start[i] + (s.goal[i] - s.start[i]) * k;
    return true;
}

} // namespace RoboCell
