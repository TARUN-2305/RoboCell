// Contact.h - Order No. 1 contact model (play-test 2: "collisions are not respected"). The claw's fingers, palm and
// wrist, the toy it holds, resting toys, the order box and the table are solid. A footprint is a box or a disc in the
// table plane (Core x/z) standing over a height range. Pure and deterministic: replays, the pilot and the tests all
// see the same contacts.
#pragma once
#include <vector>
#include "RoboCell/math/Vec3.h"

namespace RoboCell {
struct App;

struct Solid {
    float x = 0, z = 0;        // centre in the table plane
    float ux = 0, uz = 1;      // first axis (a toy's grasp axis, the jaw-closing axis); the second is (uz, -ux)
    float hu = 0, hv = 0;      // half extents along the two axes; a disc uses hu as its radius
    bool disc = false;
    float y0 = 0, y1 = 0;      // bottom and top
};

// Touching is not overlapping: both tests allow a 2 mm contact.
ROBOCELLCORE_API bool footprintsOverlap(const Solid& a, const Solid& b, float margin = 0);
ROBOCELLCORE_API bool solidsOverlap(const Solid& a, const Solid& b);

ROBOCELLCORE_API Solid toySolidAt(const App& a, int kind, const Vec3& base, float yawDeg);
ROBOCELLCORE_API Solid toySolid(const App& a, int index);
// Finger centre distance from the jaw centre (units) at the current gripper opening.
ROBOCELLCORE_API float clawFingerOffset(const App& a);
// The claw with its tip at `tip`: two fingers, the palm bar, the wrist above it, and the held toy if any. Returns the count.
ROBOCELLCORE_API int clawSolids(const App& a, const Vec3& tip, Solid out[5]);
// Everything the claw can touch: the table top, the box floor and walls, and every resting toy.
ROBOCELLCORE_API void worldSolids(const App& a, std::vector<Solid>& out);

// Moves the claw tip from `from` toward `to` without pushing a finger, the palm, the wrist or the held toy into
// anything: sideways first (sliding along x or z when blocked), then down onto the highest surface below. A solid
// that already overlaps something never blocks, so the claw cannot get stuck. Zeroes the blocked velocity.
ROBOCELLCORE_API Vec3 resolveClawMove(const App& a, const Vec3& from, Vec3 to, Vec3& velocity, bool& resting);
// True while the claw sits on something (it could not move 1 cm lower).
ROBOCELLCORE_API bool clawResting(const App& a);

// A toy of this kind fits here: it touches no resting toy (keeping `margin` clear) and no box wall.
ROBOCELLCORE_API bool toyFits(const App& a, int kind, const Vec3& base, float yawDeg, int ignore, float margin);
// Where a released toy comes to rest in the table plane: inside the box walls if it fell in, outside them if it
// straddled one, and slid up to 6 cm off the edge of another toy. Squarely on top of one, it stays (and stacks).
ROBOCELLCORE_API Vec3 settleSpot(const App& a, int index, bool inBox);
// The height the toy would rest at from its current pose: the box floor, the table, or the top of a toy below it.
ROBOCELLCORE_API float restingHeight(const App& a, int index);
// The same, as if the toy stood at `base` (its yaw unchanged).
ROBOCELLCORE_API float restingHeightAt(const App& a, int index, const Vec3& base);
// Where the held toy would come to rest if released now (the drop guide): settleSpot, then the height there.
ROBOCELLCORE_API Vec3 landingSpot(const App& a);
}
