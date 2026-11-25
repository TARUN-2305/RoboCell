#pragma once
#include <string>
#include <vector>
#include "RoboCell/arm/Arm.h"

namespace RoboCell {
// Teach program. Classic uses waypoints/playing/index only: record appends, one pass at speed 1.
// Teach 2.0 adds a name, loop count, playback speed, ghost preview, step-through and waypoint editing.
struct ROBOCELLCORE_API TeachState {
    static constexpr int MaxLoops=9;
    // One declarator per line: MSVC rejects comma-separated static members in an exported class (C2487).
    static constexpr float MinSpeed=.25f;
    static constexpr float MaxSpeed=1.f;
    static constexpr float SpeedStep=.25f;
    static constexpr size_t MaxNameLength=32;

    std::vector<std::vector<float>> waypoints;
    std::string name="Classic";
    bool playing=false, preview=false, stepOnly=false;
    int index=0, selected=0, loops=1, passesRemaining=0;
    float speed=1;

    void record(const float pose[J_COUNT]);
    void clear();
    bool replace(const float pose[J_COUNT]);
    bool erase();
    bool select(int delta);
    bool setLoops(int count);
    bool setSpeed(float fraction);
    bool rename(const std::string& next);
    bool start(bool singleStep);
    const float* nextPose();
    const float* selectedPose() const;
    static bool validName(const std::string& candidate);
};
}
