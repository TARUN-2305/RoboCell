#include "RoboCell/Telemetry.h"
#include "RoboCell/App.h"
#include <algorithm>
#include <cstdio>

namespace RoboCell {
namespace {
void append(std::string& list,const std::string& event) {
    if (!list.empty()) list+="; ";
    list+=event;
}
std::string quoted(const std::string& text) {
    std::string out="\"";
    for (char c:text) { if (c=='"') out+='"'; out+=c; }
    return out+"\"";
}
}

void Telemetry::clear() {
    ring.clear();
    head=0; step=0; time=0;
    primed=false;
}

void Telemetry::sample(const App& a,float dt) {
    if (!enabled || capacity==0) return;
    TelemetrySample s;
    s.step=step++;
    time+=dt;
    s.time=time;
    std::copy_n(a.arm.theta,J_COUNT,s.theta);
    s.force=a.force.smooth;
    s.state=a.fsm.state;
    s.heldPart=a.arm.heldPart;
    s.fault=int(a.feed.active);
    s.halted=a.arm.halted;
    s.moving=a.arm.moving;
    if (primed) {
        if (s.state!=lastState) append(s.events,std::string("state ")+fsmStateName(s.state));
        if (s.halted!=lastHalted) append(s.events,s.halted?"halt":"resume");
        if (s.fault!=lastFault) append(s.events,std::string("fault ")+faultName(a.feed.active));
        const size_t messages=std::min<size_t>(a.messageSerial-lastMessage,a.messageLog.size());
        for (size_t i=a.messageLog.size()-messages;i<a.messageLog.size();++i) append(s.events,"message "+a.messageLog[i]);
        const uint64_t fresh=std::min<uint64_t>(a.guards.recorded-lastSafety,a.guards.events.size());
        for (size_t i=a.guards.events.size()-size_t(fresh);i<a.guards.events.size();++i)
            append(s.events,std::string("safety ")+safetyEventName(a.guards.events[i].event));
    }
    primed=true;
    lastState=s.state; lastHalted=s.halted; lastFault=s.fault;
    lastMessage=a.messageSerial; lastSafety=a.guards.recorded;
    if (ring.size()<capacity) ring.push_back(std::move(s));
    else ring[head]=std::move(s);
    head=(head+1)%capacity;
}

const TelemetrySample& Telemetry::at(size_t i) const {
    const size_t oldest=ring.size()<capacity?0:head;
    return ring[(oldest+i)%ring.size()];
}

std::string Telemetry::csv() const {
    std::string out="step,time_s";
    for (const char* joint:JOINT_NAMES) { out+=','; out+=joint; }
    out+=",force_n,state,halted,moving,held_part,fault,events\n";
    char row[256];
    for (size_t i=0;i<ring.size();++i) {
        const auto& s=at(i);
        int n=std::snprintf(row,sizeof row,"%llu,%.4f",(unsigned long long)s.step,s.time);
        for (float v:s.theta) n+=std::snprintf(row+n,sizeof row-n,",%.4f",v);
        std::snprintf(row+n,sizeof row-n,",%.3f,%s,%d,%d,%d,%s,",s.force,fsmStateName(s.state),
            int(s.halted),int(s.moving),s.heldPart,faultName(CellFault(s.fault)));
        out+=row;
        out+=quoted(s.events);
        out+='\n';
    }
    return out;
}
}
