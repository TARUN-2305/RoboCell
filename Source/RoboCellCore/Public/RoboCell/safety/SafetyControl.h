#pragma once
#include "RoboCell/physics/Collision.h"
#include <cstdint>
#include <deque>

namespace RoboCell {
enum class StopStage { Ready, Pressed, AwaitAcknowledge, AwaitResume };
enum class StackLight { Green, Amber, Red, Blue };
enum class SafetyEvent { Slow, StopZone, ZoneClear, Emergency, Released, Acknowledged,
    Resumed, DoorOpen, DoorClosed, CurtainBroken, CurtainClear, BypassOn, BypassOff, BypassIncident };
struct TimedSafetyEvent { uint64_t tick; SafetyEvent event; };

struct ROBOCELLCORE_API SafetyControl {
    bool twoTier=false, interlocks=false, logging=false, bypass=false;
    bool doorOpen=false, curtainBroken=false, slow=false, stop=false, breach=false;
    bool bypassIncident=false, guardsClear=true;
    float outerMargin=1.5f, minimumSpeed=.15f, speed=1;
    uint64_t tick=0;
    StopStage emergency=StopStage::Ready;
    StackLight light=StackLight::Green;
    std::deque<TimedSafetyEvent> events;
    uint64_t recorded=0;              // total events ever logged (the deque keeps the latest 1024)
    void update(float distance,float radius,bool zoneEnabled,bool curtain);
    void pressEmergency();
    bool release();
    bool acknowledge();
    bool resume();
    void setDoor(bool open);
    void setBypass(bool enabled);
    void record(SafetyEvent event);
};
ROBOCELLCORE_API float zoneDistance(const AABB& body);
ROBOCELLCORE_API const char* safetyEventName(SafetyEvent event);
}
