#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/raster/MiniMap.h"
#include "RoboCell/Simulation.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FClassicMapCounters,"RoboCell.Parity.MiniMapCounters",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FClassicMapCounters::RunTest(const FString&) {
    TArray<FString> Rows;
    if (!FFileHelper::LoadFileToStringArray(Rows,*(FPaths::ProjectContentDir()/TEXT("RoboCell/Tests/golden/minimap.csv")))) {
        AddError(TEXT("Missing legacy mini-map fixtures")); return false;
    }
    TestEqual(TEXT("24 configurations and header"),Rows.Num(),25);
    RoboCell::App State;
    RoboCell::resetWorld(State);
    RoboCell::Canvas Pixels;
    for (int I=1;I<Rows.Num();++I) {
        TArray<FString> Fields;
        Rows[I].ParseIntoArray(Fields,TEXT(","));
        if (Fields.Num()!=8) { AddError(TEXT("Invalid mini-map fixture")); return false; }
        State.mmHalf=FCString::Atof(*Fields[0]); State.mmCx=FCString::Atof(*Fields[1]); State.mmCz=FCString::Atof(*Fields[2]);
        State.set.clipAlgo=FCString::Atoi(*Fields[3]); State.set.lineAlgo=FCString::Atoi(*Fields[4]);
        auto Counts=RoboCell::drawMiniMap(State,Pixels);
        TestEqual(Rows[I]+TEXT(" accepted"),Counts.accepted,FCString::Atoi(*Fields[5]));
        TestEqual(Rows[I]+TEXT(" cut"),Counts.cut,FCString::Atoi(*Fields[6]));
        TestEqual(Rows[I]+TEXT(" rejected"),Counts.rejected,FCString::Atoi(*Fields[7]));
    }
    return !HasAnyErrors();
}
#endif
