#pragma once
#include "RoboCell/math/Mat4.h"

namespace RoboCell {
struct Frames {
    float LegacyUnitToCm = 50.0f;
    Vec3 direction(Vec3 v) const { return {-v.z, v.x, v.y}; }
    Vec3 position(Vec3 v) const { return direction(v) * LegacyUnitToCm; }
    Vec3 fromPosition(Vec3 v) const { return Vec3(v.y, v.z, -v.x) / LegacyUnitToCm; }
    Mat4 transform(const Mat4& source) const {
        Mat4 result;
        const Vec3 axes[] = {{0,0,-1}, {1,0,0}, {0,1,0}};
        for (int col=0; col<4; ++col) {
            Vec3 v = col==3 ? position(source.translation()) : direction(source.transformDir(axes[col]));
            result.at(0,col)=v.x;
            result.at(1,col)=v.y;
            result.at(2,col)=v.z;
        }
        return result;
    }
};
}
