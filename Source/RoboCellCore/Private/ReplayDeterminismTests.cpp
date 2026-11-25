#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/Simulation.h"
#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace {
using namespace RoboCell;
// Enhanced cell: conveyor, scan, two workers, two-tier zone and safety logging.
App enhancedCell(uint32_t seed) {
    App state;
    state.feed.enabled=true;
    state.feed.seed=seed;
    state.traffic.workers=2;
    state.guards.twoTier=state.guards.logging=true;
    resetWorld(state);
    return state;
}
// Command stream: start Auto at startTick, optionally inject a jam 400 steps later and retry
// recovery from +120 until it clears (recovery is refused while the arm is halted). 1800 steps
// stops mid-sort, since a complete sort converges on the same end state whatever the inputs.
// Note: the indexed conveyor paces the cell, so a one-step later Auto start is absorbed while the
// arm waits for the next part; the jam stops the belt and is not absorbed.
uint64_t runScenario(App state,int startTick,bool jam,std::vector<uint64_t>* trace=nullptr,App* finalState=nullptr) {
    bool jammed=false, cleared=false;
    for (int tick=0;tick<1800;++tick) {
        if (tick==startTick) behaviourStart(state);
        if (jam && tick>=startTick+400 && !jammed) jammed=requestFault(state,CellFault::Jam);
        if (jammed && !cleared && tick>=startTick+520) cleared=resolveFault(state);
        updateSimulation(state,1.f/60);
        if (trace && tick%60==0) trace->push_back(stateHash(state));
    }
    if (finalState) *finalState=state;
    return stateHash(state);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoboCellReplayDeterminism,"RoboCell.Core.Enhanced.ReplayDeterminism",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRoboCellReplayDeterminism::RunTest(const FString&) {
    const App start=enhancedCell(7);
    std::vector<uint64_t> first,second;
    App end;
    const uint64_t a=runScenario(start,0,true,&first,&end);
    const uint64_t b=runScenario(start,0,true,&second);
    const auto binned=std::count_if(end.parts.begin(),end.parts.end(),[](const Part& p){return p.state==PART_BIN;});
    TestTrue(TEXT("Scenario sorts parts and recovers from the jam"),binned>=2 && end.feed.active==CellFault::None && end.guards.recorded>0);
    TestEqual(TEXT("Same seed and commands give the same final hash"),a,b);
    TestTrue(TEXT("Hashes agree at every sampled second"),first==second && first.size()==30);
    TestNotEqual(TEXT("A different command stream changes the result"),runScenario(start,0,false),a);
    TestEqual(TEXT("Conveyor pacing absorbs a one-step later start"),runScenario(start,1,true),a);
    TestNotEqual(TEXT("Seed changes the result"),runScenario(enhancedCell(8),0,true),a);

    App moved=start;
    TestEqual(TEXT("Copy hashes equal"),stateHash(moved),stateHash(start));
    uint32_t bits;
    std::memcpy(&bits,&moved.arm.theta[J_ELBOW],sizeof bits);
    ++bits;
    std::memcpy(&moved.arm.theta[J_ELBOW],&bits,sizeof bits);
    TestNotEqual(TEXT("One-ulp joint change alters the hash"),stateHash(moved),stateHash(start));
    App counted=start;
    ++counted.bins[1].count;
    TestNotEqual(TEXT("Bin count alters the hash"),stateHash(counted),stateHash(start));
    App shown=start;
    shown.showMessage("presentation only");
    shown.mmHalf*=2;
    TestEqual(TEXT("Messages and mini-map window are not simulation state"),stateHash(shown),stateHash(start));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoboCellTelemetry,"RoboCell.Core.Enhanced.Telemetry",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRoboCellTelemetry::RunTest(const FString&) {
    App state;
    resetWorld(state);
    for (int i=0;i<5;++i) updateSimulation(state,1.f/60);
    TestEqual(TEXT("Disabled telemetry records nothing"),state.telemetry.size(),size_t(0));

    App observed=enhancedCell(3), plain=observed;
    observed.telemetry.enabled=true;
    observed.telemetry.capacity=240;
    for (int i=0;i<600;++i) { updateSimulation(observed,1.f/60); updateSimulation(plain,1.f/60); }
    TestEqual(TEXT("Sampling does not change the simulation"),stateHash(observed),stateHash(plain));
    TestEqual(TEXT("Ring keeps capacity"),observed.telemetry.size(),size_t(240));
    TestEqual(TEXT("Counts every step"),observed.telemetry.steps(),uint64_t(600));
    TestEqual(TEXT("Oldest retained step"),observed.telemetry.at(0).step,uint64_t(360));
    TestEqual(TEXT("Newest retained step"),observed.telemetry.at(239).step,uint64_t(599));
    TestTrue(TEXT("Monotonic time"),observed.telemetry.at(239).time>observed.telemetry.at(0).time);
    TestEqual(TEXT("Latest joints sampled"),observed.telemetry.at(239).theta[J_SHOULDER],observed.arm.theta[J_SHOULDER]);

    App events;
    resetWorld(events);
    events.telemetry.enabled=true;
    events.guards.logging=true;
    updateSimulation(events,1.f/60);
    behaviourStart(events);
    events.guards.pressEmergency();
    events.showMessage("Hello, \"cell\"");
    updateSimulation(events,1.f/60);
    const std::string& logged=events.telemetry.at(1).events;
    TestTrue(TEXT("Message event"),logged.find("message Hello")!=std::string::npos);
    TestTrue(TEXT("Later message in the same step kept too"),logged.find("message Workcell safety stop")!=std::string::npos);
    TestTrue(TEXT("Safety event"),logged.find("safety ")!=std::string::npos);
    TestTrue(TEXT("Halt event"),logged.find("halt")!=std::string::npos);
    TestTrue(TEXT("First sample has no spurious events"),events.telemetry.at(0).events.empty());

    const std::string csv=events.telemetry.csv();
    TestTrue(TEXT("CSV header"),csv.rfind("step,time_s,Base yaw,Shoulder,Elbow,Wrist,Gripper,force_n,state,halted,moving,held_part,fault,events\n",0)==0);
    TestEqual(TEXT("Header plus one row per sample"),int(std::count(csv.begin(),csv.end(),'\n')),3);
    TestTrue(TEXT("Quotes escaped"),csv.find("Hello, \"\"cell\"\"")!=std::string::npos);
    events.telemetry.clear();
    TestEqual(TEXT("Clear empties ring"),events.telemetry.size(),size_t(0));
    return !HasAnyErrors();
}
#endif
