#pragma once
#include "RoboCell/App.h"
#include "RoboCell/raster/Raster2D.h"

namespace RoboCell {
struct ClipStats { int accepted=0, rejected=0, cut=0; };
constexpr int MapSize=260;
ROBOCELLCORE_API ClipStats drawMiniMap(const App& state, Canvas& canvas);
}
