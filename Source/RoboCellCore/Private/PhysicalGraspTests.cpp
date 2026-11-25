#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/Simulation.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicalGraspTest,"RoboCell.Core.Enhanced.PhysicalGrasp",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FPhysicalGraspTest::RunTest(const FString&) {
    using namespace RoboCell;
    App state; resetWorld(state);
    auto& part=state.parts[0];
    state.pose.tip=partGraspPoint(part); state.pose.pitch=-90;
    TestTrue(TEXT("Approach aligned at target"),graspAligned(state,part));
    state.pose.pitch=0;
    TestFalse(TEXT("Reject horizontal approach"),graspAligned(state,part));
    state.pose.pitch=-90; state.pose.tip.x+=1;
    TestFalse(TEXT("Reject lateral miss"),graspAligned(state,part));
    state.physicalDrops=true; part.state=PART_FALLING;
    auto landing=state.bins[1].pos; landing.y+=.05f;
    observeDrop(state,0,landing,false);
    TestEqual(TEXT("Passing through trigger does not count"),state.bins[1].count,0);
    observeDrop(state,0,landing,true); observeDrop(state,0,landing,true);
    TestEqual(TEXT("Landing counted once"),state.bins[1].count,1);
    TestEqual(TEXT("Wrong bin penalty signal"),state.wrongBinCount,1);
    return !HasAnyErrors();
}
#endif
