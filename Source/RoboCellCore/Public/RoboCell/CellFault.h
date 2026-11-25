#pragma once
namespace RoboCell {
struct App;
enum class CellFault { None, Slip, Sensor, Jam, BinFull };
ROBOCELLCORE_API const char* faultName(CellFault fault);
ROBOCELLCORE_API bool requestFault(App& state,CellFault fault);
ROBOCELLCORE_API bool resolveFault(App& state);
void updateFault(App& state);
}
