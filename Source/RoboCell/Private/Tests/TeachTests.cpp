#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "TeachProgram.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoboCellTeachJSON,"RoboCell.Sim.TeachJSON",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRoboCellTeachJSON::RunTest(const FString&) {
    using namespace RoboCell;
    const FString Path=FPaths::ProjectSavedDir()/TEXT("Automation")/(FGuid::NewGuid().ToString()+TEXT(".json"));
    TeachState Source,Loaded;
    Source.waypoints={{0,75,-110,-55,1},{12,42,-83,-49,.15f}};
    TestTrue(TEXT("Save succeeds"),SaveWaypoints(Path,Source));
    TestTrue(TEXT("Program loads"),LoadWaypoints(Path,Loaded));
    TestTrue(TEXT("Both complete poses restored"),Loaded.waypoints==Source.waypoints);
    FFileHelper::SaveStringToFile(TEXT("{\"version\":1,\"waypoints\":[[0,0,0,0,5]]}"),*Path);
    TestFalse(TEXT("Reject impossible opening"),LoadWaypoints(Path,Loaded));
    TestTrue(TEXT("Bad import preserves program"),Loaded.waypoints==Source.waypoints);
    IFileManager::Get().Delete(*Path);
    return !HasAnyErrors();
}
#endif
