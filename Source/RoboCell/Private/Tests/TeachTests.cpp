#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "TeachProgram.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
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
    TestTrue(TEXT("Rename source"),Source.rename("Left bin run"));
    TestTrue(TEXT("Loops"),Source.setLoops(3));
    TestTrue(TEXT("Speed"),Source.setSpeed(.75f));
    TestTrue(TEXT("Save succeeds"),SaveWaypoints(Path,Source));
    TestTrue(TEXT("Program loads"),LoadWaypoints(Path,Loaded));
    TestTrue(TEXT("Both complete poses restored"),Loaded.waypoints==Source.waypoints);
    TestEqual(TEXT("Name restored"),FString(UTF8_TO_TCHAR(Loaded.name.c_str())),FString(TEXT("Left bin run")));
    TestEqual(TEXT("Loops restored"),Loaded.loops,3);
    TestEqual(TEXT("Speed restored"),Loaded.speed,.75f);
    TestEqual(TEXT("Cursor on last waypoint"),Loaded.selected,1);

    FFileHelper::SaveStringToFile(TEXT("{\"version\":1,\"waypoints\":[[0,0,0,0,5]]}"),*Path);
    TestFalse(TEXT("Reject impossible opening"),LoadWaypoints(Path,Loaded));
    TestTrue(TEXT("Bad import preserves program"),Loaded.waypoints==Source.waypoints && Loaded.loops==3);
    for (const TCHAR* Bad:{
        TEXT("{\"version\":2,\"name\":\"../x\",\"loops\":1,\"speed\":1,\"waypoints\":[]}"),
        TEXT("{\"version\":2,\"name\":\"ok\",\"loops\":0,\"speed\":1,\"waypoints\":[]}"),
        TEXT("{\"version\":2,\"name\":\"ok\",\"loops\":1.5,\"speed\":1,\"waypoints\":[]}"),
        TEXT("{\"version\":2,\"name\":\"ok\",\"loops\":1,\"speed\":4,\"waypoints\":[]}"),
        TEXT("{\"version\":2,\"name\":\"ok\",\"loops\":1,\"waypoints\":[]}"),
        TEXT("{\"version\":3,\"name\":\"ok\",\"loops\":1,\"speed\":1,\"waypoints\":[]}")}) {
        FFileHelper::SaveStringToFile(Bad,*Path);
        TestFalse(*FString::Printf(TEXT("Reject %s"),Bad),LoadWaypoints(Path,Loaded));
    }
    TestEqual(TEXT("Rejected files leave the name"),FString(UTF8_TO_TCHAR(Loaded.name.c_str())),FString(TEXT("Left bin run")));

    FFileHelper::SaveStringToFile(TEXT("{\"version\":1,\"waypoints\":[[0,75,-110,-55,1]]}"),*Path);
    TestTrue(TEXT("Version 1 program still loads"),LoadWaypoints(Path,Loaded));
    TestTrue(TEXT("Version 1 takes Classic playback"),Loaded.loops==1 && Loaded.speed==1.f && Loaded.waypoints.size()==1);
    TestEqual(TEXT("Version 1 keeps current name"),FString(UTF8_TO_TCHAR(Loaded.name.c_str())),FString(TEXT("Left bin run")));
    IFileManager::Get().Delete(*Path);

    const FString Slot=ProgramSlotName(Source)+FGuid::NewGuid().ToString();
    TestEqual(TEXT("Slot name has no spaces"),ProgramSlotName(Source),FString(TEXT("RoboCellProgram_Left_bin_run")));
    TeachState FromSlot;
    TestTrue(TEXT("SaveGame slot written"),SaveProgramSlot(Slot,Source));
    TestTrue(TEXT("SaveGame slot read"),LoadProgramSlot(Slot,FromSlot));
    TestTrue(TEXT("SaveGame round trip"),FromSlot.waypoints==Source.waypoints && FromSlot.loops==3 && FromSlot.speed==.75f);
    UGameplayStatics::DeleteGameInSlot(Slot,0);
    TestFalse(TEXT("Missing slot fails"),LoadProgramSlot(Slot,FromSlot));
    return !HasAnyErrors();
}
#endif
