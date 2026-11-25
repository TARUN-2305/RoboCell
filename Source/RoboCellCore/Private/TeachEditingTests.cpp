#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/Simulation.h"
#include "RoboCell/TeachState.h"
#include <algorithm>
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoboCellTeachEditing,"RoboCell.Core.Enhanced.TeachEditing",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRoboCellTeachEditing::RunTest(const FString&) {
    using namespace RoboCell;
    TeachState program;
    ArmState arm;
    TestFalse(TEXT("Empty program cannot play"),program.start(false));
    TestNull(TEXT("No ghost pose without waypoints"),program.selectedPose());
    program.record(arm.theta);
    arm.theta[J_BASE]=15;
    program.record(arm.theta);
    arm.theta[J_BASE]=12;
    TestTrue(TEXT("Replace selected pose"),program.replace(arm.theta));
    TestEqual(TEXT("Ghost follows selection"),program.selectedPose()[J_BASE],12.f);
    TestTrue(TEXT("Two loops accepted"),program.setLoops(2));
    TestFalse(TEXT("Zero loops rejected"),program.setLoops(0));
    TestFalse(TEXT("Too many loops rejected"),program.setLoops(TeachState::MaxLoops+1));
    TestEqual(TEXT("Rejected loop count keeps value"),program.loops,2);
    TestTrue(TEXT("Start two loops"),program.start(false));
    TestFalse(TEXT("Cannot change loops in motion"),program.setLoops(3));
    TestFalse(TEXT("Cannot change speed in motion"),program.setSpeed(.5f));
    for (float expected:{0.f,12.f,0.f,12.f}) {
        const float* pose=program.nextPose();
        if (!TestNotNull(TEXT("Scheduled pose"),pose)) return false;
        TestEqual(TEXT("Waypoint order"),pose[J_BASE],expected);
        TestFalse(TEXT("Cannot erase in motion"),program.erase());
    }
    TestNull(TEXT("Finish after fourth move"),program.nextPose());
    TestFalse(TEXT("Playback stopped"),program.playing);
    program.select(-1);
    program.start(true);
    const float* first=program.nextPose();
    if (!TestNotNull(TEXT("Single-step pose"),first)) return false;
    TestEqual(TEXT("Selected pose ran"),first[J_BASE],0.f);
    TestNull(TEXT("Wait for next command"),program.nextPose());
    TestEqual(TEXT("Cursor moves to next pose"),program.selected,1);
    TestTrue(TEXT("Delete selected pose"),program.erase());
    TestEqual(TEXT("Clamp cursor after deletion"),program.selected,0);

    TestTrue(TEXT("Half speed accepted"),program.setSpeed(.5f));
    TestEqual(TEXT("Half speed stored"),program.speed,.5f);
    TestFalse(TEXT("Faster than real time rejected"),program.setSpeed(1.5f));
    TestFalse(TEXT("Below minimum rejected"),program.setSpeed(.1f));
    TestFalse(TEXT("NaN rejected"),program.setSpeed(std::numeric_limits<float>::quiet_NaN()));
    TestEqual(TEXT("Rejected speed keeps value"),program.speed,.5f);

    TestTrue(TEXT("Rename"),program.rename("Pick 2_left-bin"));
    TestEqual(TEXT("Name stored"),FString(UTF8_TO_TCHAR(program.name.c_str())),FString(TEXT("Pick 2_left-bin")));
    for (const char* bad:{"","../escape","a/b"," padded","name\n","this name is far too long for a program"})
        TestFalse(*FString::Printf(TEXT("Reject name '%s'"),UTF8_TO_TCHAR(bad)),program.rename(bad));
    TestEqual(TEXT("Rejected name keeps value"),FString(UTF8_TO_TCHAR(program.name.c_str())),FString(TEXT("Pick 2_left-bin")));
    program.clear();
    TestTrue(TEXT("Clear empties program"),program.waypoints.empty() && !program.playing && program.selected==0);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoboCellTeachPlayback,"RoboCell.Core.Enhanced.TeachPlayback",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRoboCellTeachPlayback::RunTest(const FString&) {
    using namespace RoboCell;
    // Run a program to completion and return the ticks taken (or -1).
    auto play=[](App& state,int limit) {
        int ticks=0;
        while (state.teach.playing && ticks<limit) { updateSimulation(state,1.f/60); ++ticks; }
        while (state.arm.moving && ticks<limit) { updateSimulation(state,1.f/60); ++ticks; }
        return state.teach.playing || state.arm.moving ? -1 : ticks;
    };
    auto program=[](App& state) {
        resetWorld(state);
        float pose[J_COUNT];
        std::copy_n(state.arm.theta,J_COUNT,pose);
        state.teach.clear();
        pose[J_BASE]=20; state.teach.record(pose);
        pose[J_BASE]=-20; pose[J_SHOULDER]=65; state.teach.record(pose);
    };

    App classic;
    program(classic);
    TestTrue(TEXT("Classic defaults"),classic.teach.loops==1 && classic.teach.speed==1.f);
    classic.teach.start(false);
    const int classicTicks=play(classic,3000);
    TestTrue(TEXT("Classic pass completes"),classicTicks>0);
    TestEqual(TEXT("Ends on final waypoint"),classic.arm.theta[J_BASE],-20.f);
    TestEqual(TEXT("Classic finish message"),FString(UTF8_TO_TCHAR(classic.message.c_str())),FString(TEXT("Teach playback finished")));

    // Classic: a waypoint recorded during the final move is still played.
    App extended;
    program(extended);
    extended.teach.start(false);
    for (int tick=0;tick<3000 && !(extended.teach.index==2 && extended.arm.moving);++tick) updateSimulation(extended,1.f/60);
    TestTrue(TEXT("Reached final move"),extended.teach.index==2 && extended.arm.moving);
    float extra[J_COUNT];
    std::copy_n(extended.arm.theta,J_COUNT,extra);
    extra[J_BASE]=35;
    extended.teach.record(extra);
    TestTrue(TEXT("Extended pass completes"),play(extended,3000)>0);
    TestEqual(TEXT("Late waypoint played"),extended.arm.theta[J_BASE],35.f);

    App slow;
    program(slow);
    slow.teach.setSpeed(.5f);
    slow.teach.start(false);
    const int slowTicks=play(slow,6000);
    TestTrue(TEXT("Half speed takes about twice as long"),slowTicks>=2*classicTicks-6 && slowTicks<=2*classicTicks+6);
    TestEqual(TEXT("Half speed reaches the same pose"),slow.arm.theta[J_BASE],-20.f);

    App looped;
    program(looped);
    looped.teach.setLoops(3);
    looped.teach.start(false);
    int moves=0, lastIndex=looped.teach.index;
    for (int tick=0;tick<12000 && (looped.teach.playing || looped.arm.moving);++tick) {
        updateSimulation(looped,1.f/60);   // consecutive moves chain within one tick
        if (looped.teach.index!=lastIndex) ++moves;
        lastIndex=looped.teach.index;
    }
    TestEqual(TEXT("Three loops of two waypoints"),moves,6);

    App stepped;
    program(stepped);
    stepped.teach.select(-1);
    stepped.teach.start(true);
    TestTrue(TEXT("Step completes"),play(stepped,3000)>0);
    TestEqual(TEXT("Step stops on selected waypoint"),stepped.arm.theta[J_BASE],20.f);
    TestEqual(TEXT("Step message"),FString(UTF8_TO_TCHAR(stepped.message.c_str())),FString(TEXT("Waypoint reached")));
    TestEqual(TEXT("Cursor advanced"),stepped.teach.selected,1);
    return !HasAnyErrors();
}
#endif
