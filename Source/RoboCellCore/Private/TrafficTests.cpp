#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/Simulation.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrafficTest,"RoboCell.Core.Enhanced.Traffic",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTrafficTest::RunTest(const FString&) {
    using namespace RoboCell;
    App state; resetWorld(state);
    state.traffic.workers=3;
    state.guards.twoTier=true;
    state.guards.logging=true;
    bool crossed=false;
    for (int i=0;i<600;++i) {
        updateSimulation(state,1.f/60);
        crossed|=state.arm.halted;
    }
    TestTrue(TEXT("Distracted worker crosses stop zone"),crossed);
    TestTrue(TEXT("Forklift moves along the aisle"),state.traffic.forklift.x>0 && state.traffic.forkliftDirection.length()>.99f);
    state.traffic.workers=1;
    for (int i=0;i<120;++i) updateSimulation(state,1.f/60);
    TestFalse(TEXT("Perimeter worker stays outside stop zone"),state.arm.halted);
    return !HasAnyErrors();
}
#endif
