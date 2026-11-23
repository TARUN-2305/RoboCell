// IK.h - closed-form inverse kinematics (Unit V: object position).
#pragma once
#include "RoboCell/arm/Arm.h"

namespace RoboCell {


enum IKResult { IK_OK = 0, IK_UNREACHABLE, IK_JOINT_LIMIT, IK_COLLISION };

// Solve joint angles that put the fingertip centre at `target` (world),
// with the gripper axis at world pitch `approachDeg` (-90 = pointing straight down).
// Keeps the current gripper opening. Writes into out[] only on IK_OK.
ROBOCELLCORE_API IKResult solveIK(const ArmState& s, const Vec3& target, float approachDeg,
                 bool elbowUp, float out[J_COUNT], int* rejectedJoint = nullptr);

// Same, but tries the requested approach first and then a few tilted
// approaches (-90, -70, -50, -30, 0) so far targets are still reachable.
ROBOCELLCORE_API IKResult solveIKFlexible(const ArmState& s, const Vec3& target, bool elbowUp,
                         float out[J_COUNT], float* usedApproach = nullptr, int* rejectedJoint = nullptr);

ROBOCELLCORE_API const char* ikResultText(IKResult r);

} // namespace RoboCell
