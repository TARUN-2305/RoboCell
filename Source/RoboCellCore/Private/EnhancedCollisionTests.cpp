#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/Simulation.h"
#include <algorithm>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoboCellEnhancedCollision,"RoboCell.Core.Enhanced.Collision",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRoboCellEnhancedCollision::RunTest(const FString&) {
    using namespace RoboCell;
    const Capsule link{{0,0,0},{2,0,0},.1f};
    TestTrue(TEXT("Crossing segments"),capsulesIntersect(link,{{1,-1,0},{1,1,0},.1f}));
    TestTrue(TEXT("Point capsule near endpoint"),capsulesIntersect(link,{{2.1f,0,0},{2.1f,0,0},.1f}));
    TestFalse(TEXT("Parallel separated"),capsulesIntersect(link,{{0,1,0},{2,1,0},.1f}));
    App state; resetWorld(state);
    float target[J_COUNT];
    std::copy_n(state.arm.theta,J_COUNT,target);
    target[J_BASE]=30;
    state.obstacles={{computeFK(state.arm,target).tip,{.04f,.04f,.04f}}};
    target[J_BASE]=60;
    state.sweptCollision=true;
    TestFalse(TEXT("Mid-path obstacle blocks rotation"),tryApplyAngles(state,target));
    TestEqual(TEXT("Rejected move leaves base angle unchanged"),state.arm.theta[J_BASE],0.f);
    state.sweptCollision=false;
    TestTrue(TEXT("Endpoint-only reference accepts rotation"),tryApplyAngles(state,target));
    resetWorld(state);
    const float folded[J_COUNT]={0,80,-159,-135,1};
    state.selfCollision=true;
    bool hits[3]; std::string why;
    TestTrue(TEXT("Folded wrist touches upper arm"),armPoseCollides(state,folded,hits,&why));
    TestTrue(TEXT("Flags both non-adjacent links"),hits[0] && hits[2] && why.find("wrist/gripper")!=std::string::npos);
    state.selfCollision=false;
    TestFalse(TEXT("Classic ignores self contact"),armPoseCollides(state,folded,hits,&why));
    state.registryEnabled=true;
    const auto tip=state.pose.tip;
    state.registeredCapsules={Capsule{tip,tip,.1f}};
    TestTrue(TEXT("Reads registered capsule"),armPoseCollides(state,state.arm.theta,hits,&why));
    state.registeredCapsules.clear();
    state.registeredBoxes={{tip,{.1f,.1f,.1f}}};
    TestTrue(TEXT("Reads registered box"),armPoseCollides(state,state.arm.theta,hits,&why));
    return !HasAnyErrors();
}
#endif
