#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "ArmConfigAsset.h"
#include "RoboCell/Simulation.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnhancedJointLimits,"RoboCell.Sim.Enhanced.JointLimits",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEnhancedJointLimits::RunTest(const FString&) {
    using namespace RoboCell;
    App State;
    resetWorld(State);
    auto* Config=NewObject<UArmConfigAsset>();
    Config->Minimum[J_BASE]=-10;
    Config->Maximum[J_BASE]=10;
    TestTrue(TEXT("Apply valid narrowed travel"),Config->Apply(State.arm));
    const Vec3 Target{2.5f,.7f,1.3f};
    TestEqual(TEXT("IK rejects base beyond configured travel"),int(commandIK(State,Target)),int(IK_JOINT_LIMIT));
    TestTrue(TEXT("Names the limiting axis"),State.message.find("Base yaw limit")!=std::string::npos);
    float Pose[J_COUNT];
    for (int I=0;I<J_COUNT;++I) Pose[I]=State.arm.theta[I];
    Pose[J_BASE]=15;
    TestTrue(TEXT("Manual pose clamps safely"),tryApplyAngles(State,Pose));
    TestEqual(TEXT("Configured upper bound"),State.arm.theta[J_BASE],10.f);
    Config->Maximum[J_BASE]=-20;
    TestFalse(TEXT("Reject inconsistent range"),Config->Apply(State.arm));
    TestEqual(TEXT("Preserve active range on invalid edits"),State.arm.upper[J_BASE],10.f);
    State.arm.useConfiguredLimits=false;
    TestEqual(TEXT("Classic can reach the same target"),int(commandIK(State,Target)),int(IK_OK));
    return !HasAnyErrors();
}
#endif
