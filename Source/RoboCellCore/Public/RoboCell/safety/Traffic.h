#pragma once
#include "RoboCell/math/Vec3.h"
#include <array>

namespace RoboCell {
struct ROBOCELLCORE_API Traffic {
    int workers=0;
    float elapsed=0, pace=1, floorHeight=-2.5f;
    std::array<Vec3,3> positions{};
    Vec3 forklift{},forkliftDirection{};
    void advance(float dt);
};
}
