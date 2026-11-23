// Collision.h - collision detection (Unit V: physical modelling).
// Links are capsules (segment + radius); the world is made of AABBs.
#pragma once
#include "RoboCell/math/Vec3.h"

namespace RoboCell {


struct AABB {
    Vec3 c;   // centre
    Vec3 h;   // half extents
    Vec3 min() const { return c - h; }
    Vec3 max() const { return c + h; }
};

struct Capsule {
    Vec3 a, b;
    float r;
};

// Closest point on the box to p (clamp each coordinate).
Vec3  closestPointOnAABB(const AABB& box, const Vec3& p);
ROBOCELLCORE_API float distPointAABB(const AABB& box, const Vec3& p);
ROBOCELLCORE_API bool capsulesIntersect(const Capsule& first,const Capsule& second);
bool  sphereVsAABB(const Vec3& centre, float r, const AABB& box);
// Exact distance between a segment and a box: the distance is a convex
// function of the segment parameter t, so a ternary search finds its minimum.
ROBOCELLCORE_API float distSegmentAABB(const Vec3& a, const Vec3& b, const AABB& box);
bool  capsuleVsAABB(const Capsule& c, const AABB& box);
bool  aabbVsAABB(const AABB& a, const AABB& b);
// Circle on the floor (XZ plane) vs the box footprint - used for the safety zone.
bool  circleXZvsAABB(float cx, float cz, float r, const AABB& box);

} // namespace RoboCell
