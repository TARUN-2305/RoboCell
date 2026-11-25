// Telemetry.h - fixed-capacity ring buffer of per-step samples (joint angles, force, FSM state, events).
// Observation only: sampling never changes the simulation.
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "RoboCell/arm/Arm.h"

namespace RoboCell {
struct App;

struct TelemetrySample {
    uint64_t step=0;
    double time=0;
    float theta[J_COUNT]{};
    float force=0;
    int state=0, heldPart=-1, fault=0;
    bool halted=false, moving=false;
    std::string events;   // "; "-separated events first seen in this step
};

struct ROBOCELLCORE_API Telemetry {
    bool enabled=false;
    size_t capacity=3600;   // 60 s at the 60 Hz fixed step

    void clear();
    void sample(const App& state,float dt);
    size_t size() const { return ring.size(); }
    uint64_t steps() const { return step; }
    const TelemetrySample& at(size_t oldestFirst) const;
    std::string csv() const;

private:
    std::vector<TelemetrySample> ring;
    size_t head=0;
    uint64_t step=0;
    double time=0;
    bool primed=false;
    unsigned lastMessage=0;
    uint64_t lastSafety=0;
    int lastState=0, lastFault=0;
    bool lastHalted=false;
};
}
