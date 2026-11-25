// Simulation.h - per-frame update: motion, collision gating, safety zone, parts.
#pragma once
#include <cstdint>
#include <string>
#include "RoboCell/App.h"
#include "RoboCell/arm/IK.h"

namespace RoboCell {


constexpr float PART_SIZE = 0.32f;
constexpr float TABLE_HALF = 4.5f;     // table top spans [-4.5, 4.5] in x and z, at y = 0
constexpr float FLOOR_Y = -2.5f;

ROBOCELLCORE_API Vec3 partGraspPoint(const Part& p);
ROBOCELLCORE_API AABB binBox(const Bin& b);

// Would the arm collide in this pose? Fills hits[3] (per link) and a reason.
ROBOCELLCORE_API bool armPoseCollides(const App& a, const float th[J_COUNT], bool hits[3], std::string* why);
ROBOCELLCORE_API bool sweptPoseCollides(const App& a,const float target[J_COUNT],bool hits[3],std::string& reason);
// Apply angles only if collision-free; otherwise flag the links red and beep.
ROBOCELLCORE_API bool tryApplyAngles(App& a, const float th[J_COUNT]);
// Solve IK for a world target and start a smooth move. Returns the IK result.
ROBOCELLCORE_API IKResult commandIK(App& a, const Vec3& target, bool quiet = false);

ROBOCELLCORE_API bool graspAligned(const App& state,const Part& part);
ROBOCELLCORE_API void observeDrop(App& state,int index,const Vec3& position,bool settled);
ROBOCELLCORE_API void resetWorld(App& a);
ROBOCELLCORE_API void updateSimulation(App& a, float dt);

ROBOCELLCORE_API void toggleManualGripper(App& state);

// Digest of the replay-relevant simulation state (replay determinism checks).
ROBOCELLCORE_API uint64_t stateHash(const App& state);

} // namespace RoboCell
