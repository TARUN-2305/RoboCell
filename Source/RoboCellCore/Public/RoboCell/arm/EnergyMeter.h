#pragma once
#include "RoboCell/arm/Arm.h"
#include <array>

namespace RoboCell {
struct ROBOCELLCORE_API EnergyMeter {
    bool enabled=false, sampled=false;
    float gain=1.f;
    double total=0;
    std::array<double,J_GRIPPER> perAxis{};
    std::array<float,J_GRIPPER> previous{};
    void sample(const ArmState& arm,float dt);
};
}
