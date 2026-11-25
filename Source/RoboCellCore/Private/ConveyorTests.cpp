#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/Simulation.h"
#include <algorithm>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConveyorTest,"RoboCell.Core.Enhanced.Conveyor",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FConveyorTest::RunTest(const FString&) {
    using namespace RoboCell;
    App state;
    state.feed.enabled=true;
    resetWorld(state);
    const auto first=state.parts[0].pos;
    resetWorld(state);
    TestEqual(TEXT("Reset reproduces lane offset"),state.parts[0].pos.z,first.z);
    ++state.feed.seed;
    resetWorld(state);
    TestTrue(TEXT("Seed changes feed position"),state.parts[0].pos.z!=first.z);
    behaviourStart(state);
    unsigned scans=0,confirmed=0;
    bool waited=false;
    for (int tick=0;tick<4009 && state.fsm.state!=FSM_DONE;++tick) {
        const int before=state.fsm.state;
        updateSimulation(state,1.f/60);
        waited|=state.fsm.state==FSM_WAIT_FOR_PART;
        if (before==FSM_SCAN && state.fsm.state==FSM_APPROACH) {
            ++scans;
            TestEqual(TEXT("Scan matches delivered part"),state.feed.scannedColour,state.parts[state.fsm.part].colorIndex);
        }
        if (before==FSM_PLACE_CONFIRM && state.fsm.state==FSM_RETRACT) {
            ++confirmed;
            TestEqual(TEXT("Confirmed part landed"),state.parts[state.fsm.part].state,int(PART_BIN));
        }
        const auto onBelt=std::count_if(state.parts.begin(),state.parts.end(),[](const Part& p){return p.state==PART_ON_BELT;});
        if (onBelt>1) { AddError(TEXT("Two parts share the feed lane")); return false; }
    }
    TestTrue(TEXT("Empty pickup station waits"),waited);
    TestEqual(TEXT("Scans before each pick"),scans,9u);
    TestEqual(TEXT("Confirms every placement"),confirmed,9u);
    TestEqual(TEXT("No collisions"),state.collisionCount,0);
    for (const auto& bin:state.bins) TestEqual(TEXT("Three parts per bin"),bin.count,3);
    state.feed.scan=false;
    resetWorld(state); behaviourStart(state);
    for (int i=0;i<180 && state.fsm.state!=FSM_APPROACH;++i) {
        updateSimulation(state,1.f/60);
        if (state.fsm.state==FSM_SCAN) { AddError(TEXT("Disabled scanner entered SCAN")); return false; }
    }
    TestEqual(TEXT("Pick without scanner"),state.fsm.state,int(FSM_APPROACH));
    return !HasAnyErrors();
}
#endif
