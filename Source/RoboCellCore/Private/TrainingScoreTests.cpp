#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/Simulation.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorkcellPoints,"RoboCell.Core.Enhanced.TrainingScore",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FWorkcellPoints::RunTest(const FString&) {
    using namespace RoboCell;
    App a;
    resetWorld(a);
    a.guards.setBypass(true);
    a.parts.front().state=PART_BIN;
    updateSimulation(a,1.f/60);
    TestEqual(TEXT("One productive bypass placement"),a.shiftScore.total(a),150);
    a.op.pos={0,FLOOR_Y,0};
    for (int i=0;i<10;++i) updateSimulation(a,1.f/60);
    TestEqual(TEXT("One penalty per incident"),a.shiftScore.total(a),-350);
    for (auto& p:a.parts) p.state=PART_BIN;
    a.energy.enabled=true;
    a.energy.total=a.shiftScore.energyPar*.5;
    a.wrongBinCount=1;
    TestEqual(TEXT("Correct, wrong, bypass, incident and efficiency breakdown"),a.shiftScore.total(a),250);
    return !HasAnyErrors();
}
#endif
