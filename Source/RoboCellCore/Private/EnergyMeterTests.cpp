#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/arm/EnergyMeter.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnergyMeterTest,"RoboCell.Core.Enhanced.EnergyMeter",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEnergyMeterTest::RunTest(const FString&) {
    using namespace RoboCell;
    ArmState arm;
    EnergyMeter meter;
    meter.enabled=true; meter.gain=2;
    meter.sample(arm,.5f);
    arm.theta[J_BASE]+=90;
    meter.sample(arm,.5f);
    TestTrue(TEXT("Integral for pi radians per second"),FMath::Abs(meter.total-PI_F*PI_F)<1.e-5);
    const double total=meter.total;
    meter.sample(arm,.5f);
    TestEqual(TEXT("Stationary arm consumes no motion energy"),meter.total,total);
    TestEqual(TEXT("Other axes do not accrue yaw energy"),meter.perAxis[J_ELBOW],0.);
    meter.enabled=false; arm.theta[J_BASE]-=45; meter.sample(arm,.5f);
    meter.enabled=true; meter.sample(arm,.5f);
    TestEqual(TEXT("Disabled period contributes nothing"),meter.total,total);
    return !HasAnyErrors();
}
#endif
