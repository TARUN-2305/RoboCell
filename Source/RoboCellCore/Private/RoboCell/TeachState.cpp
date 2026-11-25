#include "RoboCell/TeachState.h"
#include <algorithm>
#include <cmath>

namespace RoboCell {
// Classic records at any time, including during playback (the new pose extends the running pass).
void TeachState::record(const float pose[J_COUNT]) {
    waypoints.emplace_back(pose,pose+J_COUNT);
    if (!playing) selected=int(waypoints.size())-1;
}

void TeachState::clear() {
    waypoints.clear();
    playing=false;
    index=selected=passesRemaining=0;
}

bool TeachState::replace(const float pose[J_COUNT]) {
    if (playing || waypoints.empty()) return false;
    waypoints[selected].assign(pose,pose+J_COUNT);
    return true;
}

bool TeachState::erase() {
    if (playing || waypoints.empty()) return false;
    waypoints.erase(waypoints.begin()+selected);
    selected=std::max(0,std::min(selected,int(waypoints.size())-1));
    return true;
}

bool TeachState::select(int delta) {
    if (waypoints.empty() || playing) return false;
    selected=std::clamp(selected+delta,0,int(waypoints.size())-1);
    return true;
}

bool TeachState::setLoops(int count) {
    if (playing || count<1 || count>MaxLoops) return false;
    loops=count;
    return true;
}

bool TeachState::setSpeed(float fraction) {
    if (playing || !std::isfinite(fraction) || fraction<MinSpeed-1e-4f || fraction>MaxSpeed+1e-4f) return false;
    speed=std::clamp(std::round(fraction/SpeedStep)*SpeedStep,MinSpeed,MaxSpeed);
    return true;
}

bool TeachState::validName(const std::string& candidate) {
    if (candidate.empty() || candidate.size()>MaxNameLength || candidate.front()==' ' || candidate.back()==' ') return false;
    return std::all_of(candidate.begin(),candidate.end(),[](char c) {
        return (c>='A' && c<='Z') || (c>='a' && c<='z') || (c>='0' && c<='9') || c=='_' || c=='-' || c==' ';
    });
}

bool TeachState::rename(const std::string& next) {
    if (!validName(next)) return false;
    name=next;
    return true;
}

bool TeachState::start(bool singleStep) {
    if (waypoints.empty()) return false;
    stepOnly=singleStep;
    selected=std::clamp(selected,0,int(waypoints.size())-1);
    index=singleStep?selected:0;
    passesRemaining=singleStep?1:loops;
    playing=true;
    return true;
}

// A pass ends only when the next pose is requested, so (as in Classic) a waypoint recorded during
// the final move is still played.
const float* TeachState::nextPose() {
    if (!playing) return nullptr;
    const int count=int(waypoints.size());
    if (count==0 || passesRemaining<=0) { playing=false; return nullptr; }
    if (stepOnly) {
        index=std::clamp(index,0,count-1);
        passesRemaining=0;
        selected=(index+1)%count;
        return waypoints[index].data();
    }
    if (index>=count) {
        if (--passesRemaining<=0) { playing=false; return nullptr; }
        index=0;
    }
    selected=index;
    return waypoints[index++].data();
}

const float* TeachState::selectedPose() const {
    if (waypoints.empty()) return nullptr;
    return waypoints[std::clamp(selected,0,int(waypoints.size())-1)].data();
}
}
