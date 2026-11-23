#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/arm/PoseDiagnostics.h"
#include <algorithm>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoboCellPoseDiagnostics,"RoboCell.Core.Enhanced.PoseDiagnostics",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRoboCellPoseDiagnostics::RunTest(const FString&) {
    using namespace RoboCell;
    App state; resetWorld(state);
    TestTrue(TEXT("Neutral home pose"),poseWarning(state.arm,5).empty());
    state.arm.theta[J_ELBOW]=-2;
    TestTrue(TEXT("Extended elbow warning"),poseWarning(state.arm,5).find("singularity")!=std::string::npos);
    state.arm.theta[J_ELBOW]=-163;
    TestTrue(TEXT("Folded elbow near mechanical limit"),poseWarning(state.arm,5).find("near limit")!=std::string::npos);
    resetWorld(state);
    const Vec3 target{3.3f,1.f,0};
    float preferred[J_COUNT],alternate[J_COUNT],chosen[J_COUNT];
    if (!TestEqual(TEXT("Elbow down available"),int(solveIK(state.arm,target,-90,false,preferred)),int(IK_OK)) ||
        !TestEqual(TEXT("Elbow up available"),int(solveIK(state.arm,target,-90,true,alternate)),int(IK_OK))) return false;
    std::copy_n(preferred,J_COUNT,state.arm.theta);
    int rejected=-1; float pitch=0; std::string collision;
    TestEqual(TEXT("Choose elbow with zero travel"),int(chooseElbow(state,target,chosen,pitch,rejected,collision)),int(IK_OK));
    TestEqual(TEXT("Preferred current elbow"),chosen[J_ELBOW],preferred[J_ELBOW]);
    state.obstacles.push_back({computeFK(state.arm,preferred).elbow,{.08f,.08f,.08f}});
    TestEqual(TEXT("Find unobstructed alternative"),int(chooseElbow(state,target,chosen,pitch,rejected,collision)),int(IK_OK));
    TestEqual(TEXT("Switch to unobstructed elbow"),chosen[J_ELBOW],alternate[J_ELBOW]);
    return !HasAnyErrors();
}
#endif
