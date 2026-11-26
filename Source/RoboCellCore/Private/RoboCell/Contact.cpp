// Contact.cpp - Order No. 1 contact model (see game/Contact.h).
#include "RoboCell/game/Contact.h"
#include "RoboCell/game/Workshop.h"
#include "RoboCell/Simulation.h"
#include <algorithm>
#include <cmath>

namespace RoboCell {
namespace {
constexpr float TOUCH = .004f;   // 2 mm: surfaces closer than this touch without overlapping

bool resting(const Part& p) { return p.kind >= 0 && (p.state == PART_TABLE || p.state == PART_BIN); }

// Projected half size of a footprint on the unit direction (dx, dz).
float reach(const Solid& s, float dx, float dz) {
    if (s.disc) return s.hu;
    return s.hu * std::fabs(s.ux * dx + s.uz * dz) + s.hv * std::fabs(s.uz * dx - s.ux * dz);
}
void extents(const Solid& s, float& ex, float& ez) { ex = reach(s, 1, 0); ez = reach(s, 0, 1); }

void boxWalls(const App& a, Solid out[4]) {
    const auto& w = a.workshop;
    const float t = w.boxWall * .5f, at = w.boxHalf - t;
    for (int i = 0; i < 4; ++i) {
        Solid& s = out[i];
        const float side = i % 2 ? 1.f : -1.f;
        const bool acrossX = i < 2;   // the two walls facing +-x
        s.x = w.boxPos.x + (acrossX ? side * at : 0);
        s.z = w.boxPos.z + (acrossX ? 0 : side * at);
        s.ux = acrossX ? 1.f : 0.f;
        s.uz = acrossX ? 0.f : 1.f;
        s.hu = t;
        s.hv = w.boxHalf;
        s.y0 = 0;
        s.y1 = w.boxHeight;
    }
}
} // namespace

bool footprintsOverlap(const Solid& a, const Solid& b, float margin) {
    const float dx = b.x - a.x, dz = b.z - a.z;
    if (a.disc && b.disc) {
        const float r = a.hu + b.hu + margin;
        return dx * dx + dz * dz < r * r;
    }
    if (a.disc || b.disc) {
        const Solid& box = a.disc ? b : a;
        const Solid& disc = a.disc ? a : b;
        const float px = disc.x - box.x, pz = disc.z - box.z;
        const float u = px * box.ux + pz * box.uz, v = px * box.uz - pz * box.ux;
        const float du = u - clampf(u, -box.hu, box.hu), dv = v - clampf(v, -box.hv, box.hv);
        const float r = disc.hu + margin;
        return r > 0 && du * du + dv * dv < r * r;
    }
    // Separating axes: the two axes of each box.
    const float axes[4][2] = {{a.ux, a.uz}, {a.uz, -a.ux}, {b.ux, b.uz}, {b.uz, -b.ux}};
    for (const auto& n : axes)
        if (std::fabs(dx * n[0] + dz * n[1]) >= reach(a, n[0], n[1]) + reach(b, n[0], n[1]) + margin) return false;
    return true;
}

bool solidsOverlap(const Solid& a, const Solid& b) {
    return a.y0 < b.y1 - TOUCH && b.y0 < a.y1 - TOUCH && footprintsOverlap(a, b, -TOUCH);
}

Solid toySolidAt(const App& a, int kind, const Vec3& base, float yawDeg) {
    const ToySpec& t = a.workshop.data.catalog.toy(ToyKind(kind));
    const Vec3 u = yawAxis(yawDeg);
    Solid s;
    s.x = base.x;
    s.z = base.z;
    s.ux = u.x;
    s.uz = u.z;
    s.hu = t.halfWidth;
    s.hv = t.halfLength > 0 ? t.halfLength : t.halfWidth;
    s.disc = t.yawPeriod <= 0;
    s.y0 = base.y;
    s.y1 = base.y + t.height;
    return s;
}

Solid toySolid(const App& a, int index) {
    const Part& p = a.parts[index];
    return toySolidAt(a, p.kind, p.pos, p.yaw);
}

float clawFingerOffset(const App& a) {
    return a.claw.fingerClosed + a.claw.fingerStroke * clampf(a.arm.theta[J_GRIPPER], 0, 1);
}

int clawSolids(const App& a, const Vec3& tip, Solid out[5]) {
    const auto& c = a.claw;
    const Vec3 j = yawAxis(jawYaw(a));
    const float f = clawFingerOffset(a);
    auto column = [&](float along, float hu, float hv, float y0, float y1) {
        Solid s;
        s.x = tip.x + j.x * along;
        s.z = tip.z + j.z * along;
        s.ux = j.x;
        s.uz = j.z;
        s.hu = hu;
        s.hv = hv;
        s.y0 = tip.y + y0;
        s.y1 = tip.y + y1;
        return s;
    };
    int n = 0;
    out[n++] = column(-f, c.fingerHalf, c.fingerDepth, 0, c.palmDrop);
    out[n++] = column(f, c.fingerHalf, c.fingerDepth, 0, c.palmDrop);
    out[n++] = column(0, std::max(c.palmHalf, f + c.fingerHalf), c.fingerDepth, c.palmDrop - .05f, c.palmDrop + .05f);
    out[n++] = column(0, c.wristHalf, c.wristHalf, c.palmDrop, c.palmDrop + 3);
    if (a.arm.heldPart >= 0) {
        const Part& p = a.parts[a.arm.heldPart];
        out[n++] = toySolidAt(a, p.kind, tip + p.holdOffset, p.yaw);
    }
    return n;
}

void worldSolids(const App& a, std::vector<Solid>& out) {
    const auto& w = a.workshop;
    out.clear();
    Solid table;
    table.hu = table.hv = TABLE_HALF;
    table.y0 = -1;
    table.y1 = 0;
    out.push_back(table);
    Solid floor;
    floor.x = w.boxPos.x;
    floor.z = w.boxPos.z;
    floor.hu = floor.hv = w.boxHalf;
    floor.y1 = w.boxFloor;
    out.push_back(floor);
    Solid walls[4];
    boxWalls(a, walls);
    out.insert(out.end(), walls, walls + 4);
    for (int i = 0; i < int(a.parts.size()); ++i)
        if (i != a.arm.heldPart && resting(a.parts[i])) out.push_back(toySolid(a, i));
}

Vec3 resolveClawMove(const App& a, const Vec3& from, Vec3 to, Vec3& velocity, bool& resting) {
    resting = false;
    std::vector<Solid> world;
    worldSolids(a, world);
    Solid now[5];
    const int n = clawSolids(a, from, now);
    auto clear = [&](const Vec3& tip) {
        Solid then[5];
        clawSolids(a, tip, then);
        for (const Solid& o : world)
            for (int i = 0; i < n; ++i)
                if (solidsOverlap(then[i], o) && !solidsOverlap(now[i], o)) return false;
        return true;
    };
    Vec3 at{to.x, from.y, to.z};
    if ((to.x != from.x || to.z != from.z) && !clear(at)) {
        const Vec3 alongX{to.x, from.y, from.z}, alongZ{from.x, from.y, to.z};
        if (to.x != from.x && clear(alongX)) { at = alongX; velocity.z = 0; }
        else if (to.z != from.z && clear(alongZ)) { at = alongZ; velocity.x = 0; }
        else { at = Vec3{from.x, from.y, from.z}; velocity.x = velocity.z = 0; }
    }
    at.y = to.y;
    if (to.y < from.y) {
        // Down: stop where the first solid's bottom meets the top of something under it.
        Solid here[5];
        clawSolids(a, {at.x, from.y, at.z}, here);
        float lowest = to.y;
        for (int i = 0; i < n; ++i) {
            const float bottom = here[i].y0 - from.y;   // this solid's bottom, relative to the tip
            for (const Solid& o : world)
                if (o.y1 <= here[i].y0 + TOUCH && o.y1 - bottom > lowest && footprintsOverlap(here[i], o, -TOUCH))
                    lowest = o.y1 - bottom;
        }
        if (lowest > to.y) {
            at.y = std::min(lowest, from.y);
            velocity.y = std::max(velocity.y, 0.f);
            resting = true;
        }
    }
    return at;
}

bool clawResting(const App& a) {
    if (!a.claw.enabled) return false;
    Vec3 velocity{};
    bool resting = false;
    const Vec3 from = a.claw.target;
    resolveClawMove(a, from, from - Vec3(0, .02f, 0), velocity, resting);
    return resting;
}

bool toyFits(const App& a, int kind, const Vec3& base, float yawDeg, int ignore, float margin) {
    const Solid s = toySolidAt(a, kind, base, yawDeg);
    for (int i = 0; i < int(a.parts.size()); ++i)
        if (i != ignore && resting(a.parts[i]) && footprintsOverlap(s, toySolid(a, i), margin)) return false;
    Solid walls[4];
    boxWalls(a, walls);
    for (const Solid& wall : walls)
        if (footprintsOverlap(s, wall, -TOUCH)) return false;
    return true;
}

Vec3 settleSpot(const App& a, int index, bool inBox) {
    const auto& w = a.workshop;
    const Part& p = a.parts[index];
    float ex, ez;
    extents(toySolid(a, index), ex, ez);
    const float room = w.boxHalf - w.boxWall;
    Vec3 base = p.pos;
    if (inBox) {
        base.x = clampf(base.x, w.boxPos.x - (room - ex), w.boxPos.x + (room - ex));
        base.z = clampf(base.z, w.boxPos.z - (room - ez), w.boxPos.z + (room - ez));
    } else if (std::fabs(base.x - w.boxPos.x) < w.boxHalf + ex && std::fabs(base.z - w.boxPos.z) < w.boxHalf + ez) {
        // Straddling a wall from outside: it tips off to the outside.
        const float dx = base.x - w.boxPos.x, dz = base.z - w.boxPos.z;
        if (std::fabs(dx) >= std::fabs(dz)) base.x = w.boxPos.x + (dx < 0 ? -1.f : 1.f) * (w.boxHalf + ex + .01f);
        else base.z = w.boxPos.z + (dz < 0 ? -1.f : 1.f) * (w.boxHalf + ez + .01f);
    }
    if (toyFits(a, p.kind, base, p.yaw, index, 0)) return base;
    for (const float r : {.04f, .08f, .12f})
        for (int k = 0; k < 8; ++k) {
            const Vec3 d = yawAxis(45.f * float(k)) * r;
            const Vec3 spot{base.x + d.x, base.y, base.z + d.z};
            if (inBox && (std::fabs(spot.x - w.boxPos.x) > room - ex || std::fabs(spot.z - w.boxPos.z) > room - ez)) continue;
            if (toyFits(a, p.kind, spot, p.yaw, index, 0)) return spot;
        }
    return base;
}

float restingHeightAt(const App& a, int index, const Vec3& base) {
    const auto& w = a.workshop;
    const Part& p = a.parts[index];
    const Solid s = toySolidAt(a, p.kind, base, p.yaw);
    const float room = w.boxHalf - w.boxWall;
    float y = std::fabs(base.x - w.boxPos.x) < room && std::fabs(base.z - w.boxPos.z) < room ? w.boxFloor
            : std::fabs(base.x) <= TABLE_HALF && std::fabs(base.z) <= TABLE_HALF ? 0.f : FLOOR_Y;
    for (int i = 0; i < int(a.parts.size()); ++i) {
        if (i == index || !resting(a.parts[i])) continue;
        const Solid o = toySolid(a, i);
        if (o.y1 > y && o.y1 <= base.y + TOUCH && footprintsOverlap(s, o, -TOUCH)) y = o.y1;
    }
    return y;
}

float restingHeight(const App& a, int index) { return restingHeightAt(a, index, a.parts[index].pos); }

Vec3 landingSpot(const App& a) {
    const int held = a.arm.heldPart;
    if (held < 0) return {};
    Vec3 spot = settleSpot(a, held, overOrderBox(a, a.parts[held].pos));
    spot.y = restingHeightAt(a, held, spot);
    return spot;
}

} // namespace RoboCell
