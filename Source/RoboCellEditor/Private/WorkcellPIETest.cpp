#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Editor.h"
#include "EngineUtils.h"
#include "Tests/AutomationEditorCommon.h"

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FCheckRoboCellPIE, FAutomationTestBase*, Test);
bool FCheckRoboCellPIE::Update() {
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay()) {
        if (FPlatformTime::Seconds()-StartTime < 30) return false;
        Test->AddError(TEXT("Test cell did not enter PIE within 30 seconds"));
        return true;
    }
    int Parts=0, Arms=0, Bins=0;
    for (TActorIterator<AActor> It(World);It;++It) {
        FName Type=It->GetClass()->GetFName();
        Parts+=Type=="RoboCellPart";
        Arms+=Type=="RoboCellArm";
        Bins+=Type=="RoboCellBin";
    }
    Test->TestEqual(TEXT("Playable arm"),Arms,1);
    Test->TestEqual(TEXT("Part actors"),Parts,9);
    Test->TestEqual(TEXT("Bin actors"),Bins,3);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoboCellPIETest,"RoboCell.Sim.WorkcellPIE",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRoboCellPIETest::RunTest(const FString&) {
    ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/RoboCell/Maps/L_TestCell")));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FCheckRoboCellPIE(this));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
