#include "RoboCell/physics/Collision.h"
#include <algorithm>

namespace RoboCell {
bool capsulesIntersect(const Capsule& first,const Capsule& second) {
    const Vec3 u=first.b-first.a, v=second.b-second.a, w=first.a-second.a;
    const float uu=u.dot(u), uv=u.dot(v), vv=v.dot(v), uw=u.dot(w), vw=v.dot(w);
    float s=0, t=0;
    constexpr float epsilon=1.e-10f;
    if (uu>epsilon && vv>epsilon) {
        const float det=uu*vv-uv*uv;
        if (det>epsilon*uu*vv) s=clampf((uv*vw-vv*uw)/det,0,1);
        t=(uv*s+vw)/vv;
        if (t<0 || t>1) {
            t=clampf(t,0,1);
            s=clampf((uv*t-uw)/uu,0,1);
        }
    } else if (vv>epsilon) t=clampf(vw/vv,0,1);
    else if (uu>epsilon) s=clampf(-uw/uu,0,1);
    const Vec3 gap=w+u*s-v*t;
    const float radii=first.r+second.r;
    return gap.dot(gap)<radii*radii;
}
}
