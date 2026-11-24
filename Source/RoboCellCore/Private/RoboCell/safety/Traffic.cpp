#include "RoboCell/safety/Traffic.h"
#include <cmath>

namespace RoboCell {
void Traffic::advance(float dt) {
    if (workers<=0) return;
    elapsed+=dt*pace;
    // A perimeter patrol, a meandering inspector, and a shortcut across the cell.
    positions[0]={5.8f,floorHeight,5.f*std::sin(elapsed*.2f)};
    positions[1]={-5.8f+.8f*std::sin(elapsed*.42f),floorHeight,4.f*std::sin(elapsed*.29f)};
    positions[2]={5.6f-3.f*std::sin(elapsed*.35f),floorHeight,2.5f*std::cos(elapsed*.35f)};
    // A periodic cubic Catmull-Rom spline in the vehicle aisle.
    const Vec3 points[]={{-9,floorHeight,-8},{10,floorHeight,-8},{10,floorHeight,8},{-9,floorHeight,8}};
    const float phase=std::fmod(elapsed*.12f,4.f);
    const int i=int(phase);
    const float t=phase-i;
    const Vec3 p0=points[(i+3)%4],p1=points[i],p2=points[(i+1)%4],p3=points[(i+2)%4];
    const Vec3 a=p2-p0, b=p0*2-p1*5+p2*4-p3, c=p1*3-p0-p2*3+p3;
    forklift=(p1*2+a*t+b*(t*t)+c*(t*t*t))*.5f;
    forkliftDirection=(a+b*(2*t)+c*(3*t*t)).normalized();
}
}
