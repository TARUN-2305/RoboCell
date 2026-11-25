#include "RoboCell/safety/SafetyControl.h"
#include <algorithm>
#include <cmath>

namespace RoboCell {
float zoneDistance(const AABB& body) {
    const float x=std::max(0.f,std::abs(body.c.x)-body.h.x);
    const float z=std::max(0.f,std::abs(body.c.z)-body.h.z);
    return std::sqrt(x*x+z*z);
}
const char* safetyEventName(SafetyEvent event) {
    static const char* labels[]={"Slow zone","Stop zone","Zone clear","E-stop pressed","E-stop released",
        "Acknowledged","Resumed","Door open","Door closed","Curtain interrupted","Curtain clear",
        "Bypass enabled","Bypass disabled","Bypass incident"};
    return labels[int(event)];
}
void SafetyControl::record(SafetyEvent event) {
    if (!logging) return;
    if (events.size()==1024) events.pop_front();
    events.push_back({tick,event});
    ++recorded;
}
void SafetyControl::update(float distance,float radius,bool zoneEnabled,bool curtain) {
    ++tick;
    if (curtain!=curtainBroken) record(curtain?SafetyEvent::CurtainBroken:SafetyEvent::CurtainClear);
    curtainBroken=curtain;
    const bool inside=distance<=radius;
    if (inside!=breach) record(inside?SafetyEvent::StopZone:SafetyEvent::ZoneClear);
    breach=inside;
    const bool proximity=zoneEnabled && !bypass;
    const bool slowing=twoTier && proximity && !inside && distance<radius+outerMargin;
    if (slowing && !slow) record(SafetyEvent::Slow);
    slow=slowing;
    guardsClear=!inside && (!interlocks || (!doorOpen && !curtain));
    const bool incident=bypass && (inside || (interlocks && (doorOpen || curtain)));
    if (incident && !bypassIncident) record(SafetyEvent::BypassIncident);
    bypassIncident=incident;
    stop=emergency!=StopStage::Ready || (proximity && inside) || (interlocks && !bypass && (doorOpen || curtain));
    speed=stop?0.f:slow?std::clamp((distance-radius)/outerMargin,minimumSpeed,1.f):1.f;
    light=emergency==StopStage::AwaitAcknowledge || emergency==StopStage::AwaitResume ? StackLight::Blue :
          stop || incident ? StackLight::Red : slow ? StackLight::Amber : StackLight::Green;
}
void SafetyControl::pressEmergency() {
    if (emergency!=StopStage::Pressed) record(SafetyEvent::Emergency);
    emergency=StopStage::Pressed;
    stop=true;
}
bool SafetyControl::release() {
    if (!guardsClear || emergency!=StopStage::Pressed) return false;
    emergency=StopStage::AwaitAcknowledge; record(SafetyEvent::Released); return true;
}
bool SafetyControl::acknowledge() {
    if (!guardsClear || emergency!=StopStage::AwaitAcknowledge) return false;
    emergency=StopStage::AwaitResume; record(SafetyEvent::Acknowledged); return true;
}
bool SafetyControl::resume() {
    if (!guardsClear || emergency!=StopStage::AwaitResume) return false;
    emergency=StopStage::Ready; record(SafetyEvent::Resumed); return true;
}
void SafetyControl::setDoor(bool open) {
    if (open!=doorOpen) record(open?SafetyEvent::DoorOpen:SafetyEvent::DoorClosed);
    doorOpen=open;
}
void SafetyControl::setBypass(bool enabled) {
    if (enabled!=bypass) record(enabled?SafetyEvent::BypassOn:SafetyEvent::BypassOff);
    bypass=enabled;
}
}
