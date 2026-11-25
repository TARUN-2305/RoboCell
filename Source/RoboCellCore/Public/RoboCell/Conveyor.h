#pragma once
#include <cstdint>
#include "RoboCell/CellFault.h"

namespace RoboCell {
struct App;
struct Conveyor {
    bool enabled=false, scan=true;
    uint32_t seed=1;
    float entryX=5.5f, pickupX=2.6f, beltSpeed=2.5f, laneVariation=.2f, scanSeconds=.18f;
    int scannedColour=-1, interrupted=0;
    CellFault pending=CellFault::None, active=CellFault::None;
};
void prepareFeed(App& state);
void advanceFeed(App& state,float dt);
}
