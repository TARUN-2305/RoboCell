#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCellDock.h"

// Play-test 5, stage 3: the lorry's evening drive (ARoboCellDock::LorryPose) is smooth, passes the east gate only while
// it is open, backs up to the dock door only while it is up, and never backs into the hall wall.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoboCellLorryPath,"RoboCell.Sim.LorryPath",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRoboCellLorryPath::RunTest(const FString&) {
    using FPose=ARoboCellDock::FLorryPose;
    constexpr float Wait=20, GateX=4050, Half=360;   // factory_layout.py SITE east x; the lorry is 7.2 m long
    const FPose Docked=ARoboCellDock::LorryPose(Wait*.5f,Wait);
    TestTrue(TEXT("While it waits it stands at the dock, cab east, the door up"), Docked.bShown &&
        Docked.Centre.Equals(ARoboCellDock::DockedCentre,.01) && FMath::Abs(Docked.Yaw)<.01f && Docked.Door>.99f);
    TestFalse(TEXT("It is away before it comes"),ARoboCellDock::LorryPose(-30,Wait).bShown);
    TestFalse(TEXT("It is away after it leaves"),ARoboCellDock::LorryPose(Wait+14,Wait).bShown);
    TestTrue(TEXT("The gate and the door are shut while it is away"),
        ARoboCellDock::LorryPose(-30,Wait).Gate==0 && ARoboCellDock::LorryPose(-30,Wait).Door==0);
    FPose Last=ARoboCellDock::LorryPose(-18,Wait);
    float Jump=0, Turn=0, Rearmost=1e9;
    bool GateOpen=true, DoorOpen=true;
    for (float M=-18;M<=Wait+13;M+=1/60.f) {   // every clock second
        const FPose Now=ARoboCellDock::LorryPose(M,Wait);
        Jump=FMath::Max(Jump,float(FVector2D::Distance(Now.Centre,Last.Centre)));
        Turn=FMath::Max(Turn,FMath::Abs(FMath::FindDeltaAngleDegrees(Last.Yaw,Now.Yaw)));
        const FVector2D Heading(FMath::Cos(FMath::DegreesToRadians(Now.Yaw)),FMath::Sin(FMath::DegreesToRadians(Now.Yaw)));
        const FVector2D Front=Now.Centre+Heading*Half, Rear=Now.Centre-Heading*Half;
        Rearmost=FMath::Min(Rearmost,float(FMath::Min(Front.X,Rear.X)));
        if (FMath::Min(Front.X,Rear.X)<GateX+20 && FMath::Max(Front.X,Rear.X)>GateX-20 && Now.Gate<.99f) GateOpen=false;
        if (Rear.X<2150 && Now.Door<.99f) DoorOpen=false;
        Last=Now;
    }
    TestTrue(FString::Printf(TEXT("No jumps: %.1f cm in a clock second at most"),Jump),Jump<13);
    TestTrue(FString::Printf(TEXT("It turns smoothly: %.2f degrees in a clock second at most"),Turn),Turn<2);
    TestTrue(TEXT("It crosses the fence line only while the gate is open"),GateOpen);
    TestTrue(TEXT("It nears the dock only while the door is up"),DoorOpen);
    TestTrue(FString::Printf(TEXT("It stops short of the hall wall (rearmost x %.0f)"),Rearmost),Rearmost>=2005);
    return !HasAnyErrors();
}
#endif
