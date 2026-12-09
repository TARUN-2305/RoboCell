#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "GameDataAssets.h"

// Gate 07: all Order No. 1 data lives in DataAssets generated from Tools/game_data.py. Core keeps the same numbers
// as defaultGameData() for its headless tests; this test fails the moment the two drift apart.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoboCellGameData,"RoboCell.Sim.GameData",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRoboCellGameData::RunTest(const FString&) {
    using namespace RoboCell;
    const UOrderNo1Data* Data=LoadObject<UOrderNo1Data>(nullptr,UOrderNo1Data::Path);
    if (!TestNotNull(TEXT("DA_OrderNo1 exists (Tools/smoke.ps1 generates it)"),Data)) return false;
    GameData Built;
    FString Error;
    if (!TestTrue(FString::Printf(TEXT("DA_OrderNo1 builds the Core tables (%s)"),*Error),Data->Build(Built,Error))) return false;
    const GameData Core=defaultGameData();
    auto Same=[&](const FString& What,double A,double B) { TestEqual(What+TEXT(" matches defaultGameData()"),A,B,1e-6); };
    auto SameText=[&](const FString& What,const std::string& A,const std::string& B) {
        TestEqual(What+TEXT(" matches defaultGameData()"),FString(UTF8_TO_TCHAR(A.c_str())),FString(UTF8_TO_TCHAR(B.c_str())));
    };
    for (int K=0;K<TOY_KINDS;++K) {
        const ToySpec &A=Built.catalog.toys[K], &B=Core.catalog.toys[K];
        const FString Toy=UTF8_TO_TCHAR(B.id.c_str());
        SameText(Toy+TEXT(" name"),A.name,B.name);
        Same(Toy+TEXT(" half width"),A.halfWidth,B.halfWidth); Same(Toy+TEXT(" height"),A.height,B.height);
        Same(Toy+TEXT(" mass"),A.massKg,B.massKg); Same(Toy+TEXT(" softness"),A.softness,B.softness);
        Same(Toy+TEXT(" centre tolerance"),A.centreTolerance,B.centreTolerance);
        Same(Toy+TEXT(" yaw period"),A.yawPeriod,B.yawPeriod); Same(Toy+TEXT(" yaw tolerance"),A.yawTolerance,B.yawTolerance);
        Same(Toy+TEXT(" coins"),A.coins,B.coins); Same(Toy+TEXT(" first day"),A.fromDay,B.fromDay);
        Same(Toy+TEXT(" half length"),A.halfLength,B.halfLength);
    }
    for (int T=0;T<TOOL_KINDS;++T) {
        const ToolSpec &A=Built.catalog.tools[T], &B=Core.catalog.tools[T];
        const FString Tool=UTF8_TO_TCHAR(B.id.c_str());
        SameText(Tool+TEXT(" name"),A.name,B.name);
        Same(Tool+TEXT(" takes pads"),A.takesPads,B.takesPads);
        for (int K=0;K<TOY_KINDS;++K) Same(Tool+TEXT(" fit for ")+UTF8_TO_TCHAR(Core.catalog.toys[K].id.c_str()),A.fit[K],B.fit[K]);
    }
    const ToyCatalog &CA=Built.catalog, &CB=Core.catalog;
    Same(TEXT("Pad bonus"),CA.padFitBonus,CB.padFitBonus); Same(TEXT("Secure threshold"),CA.secureQuality,CB.secureQuality);
    Same(TEXT("Wobbly threshold"),CA.wobblyQuality,CB.wobblyQuality); Same(TEXT("Transit base"),CA.transitBase,CB.transitBase);
    Same(TEXT("Transit gain"),CA.transitGain,CB.transitGain); Same(TEXT("Softness transit loss"),CA.softnessTransitLoss,CB.softnessTransitLoss);
    for (int U=0;U<int(Upgrade::Count);++U) {
        const FString Up=UTF8_TO_TCHAR(Core.upgrades[U].id.c_str());
        SameText(Up+TEXT(" name"),Built.upgrades[U].name,Core.upgrades[U].name);
        Same(Up+TEXT(" cost"),Built.upgrades[U].cost,Core.upgrades[U].cost);
        Same(Up+TEXT(" first day"),Built.upgrades[U].fromDay,Core.upgrades[U].fromDay);
    }
    Same(TEXT("Minimum items"),Built.minItems,Core.minItems); Same(TEXT("Maximum items"),Built.maxItems,Core.maxItems);
    Same(TEXT("Hopper toys"),Built.hopperToys,Core.hopperToys); Same(TEXT("Shops"),Built.shops,Core.shops);
    Same(TEXT("Electricity rate"),Built.electricityPerUnit,Core.electricityPerUnit);
    Same(TEXT("Electricity share"),Built.electricityShare,Core.electricityShare);
    Same(TEXT("Day length"),Built.clock.dayRealMinutes,Core.clock.dayRealMinutes);
    Same(TEXT("Wake"),Built.clock.wake,Core.clock.wake);
    Same(TEXT("Shift start"),Built.clock.shiftStart,Core.clock.shiftStart);
    Same(TEXT("Shift end"),Built.clock.shiftEnd,Core.clock.shiftEnd);
    Same(TEXT("Sunrise"),Built.clock.sunrise,Core.clock.sunrise);
    Same(TEXT("Sunset"),Built.clock.sunset,Core.clock.sunset);
    Same(TEXT("Lorry"),Built.clock.lorry,Core.clock.lorry);
    Same(TEXT("Lorry wait"),Built.clock.lorryWait,Core.clock.lorryWait);
    const ClawPlan &PA=Built.claw, &PB=Core.claw;
    Same(TEXT("Claw speed"),PA.speed,PB.speed); Same(TEXT("Gentle speed"),PA.gentleSpeed,PB.gentleSpeed);
    Same(TEXT("Claw acceleration"),PA.accel,PB.accel); Same(TEXT("Gentle acceleration"),PA.gentleAccel,PB.gentleAccel);
    Same(TEXT("Jaw turn rate"),PA.rollSpeed,PB.rollSpeed); Same(TEXT("Minimum reach"),PA.minReach,PB.minReach);
    Same(TEXT("Maximum reach"),PA.maxReach,PB.maxReach); Same(TEXT("Minimum height"),PA.minHeight,PB.minHeight);
    Same(TEXT("Maximum height"),PA.maxHeight,PB.maxHeight); Same(TEXT("Carry height"),PA.carryHeight,PB.carryHeight);
    Same(TEXT("Capture radius"),PA.captureRadius,PB.captureRadius);
    Same(TEXT("Pendant night"),Built.pendant.fromDay,Core.pendant.fromDay);
    Same(TEXT("Pendant loops night"),Built.pendant.loopsFromDay,Core.pendant.loopsFromDay);
    Same(TEXT("Pendant waypoints"),Built.pendant.maxPoints,Core.pendant.maxPoints);
    Same(TEXT("Pendant settle"),Built.pendant.settleSeconds,Core.pendant.settleSeconds);
    // The ClawState defaults Core starts from are the same numbers.
    const ClawState Defaults;
    Same(TEXT("ClawState speed default"),Defaults.speed,PB.speed); Same(TEXT("ClawState gentle default"),Defaults.gentleSpeed,PB.gentleSpeed);
    Same(TEXT("ClawState accel default"),Defaults.accel,PB.accel); Same(TEXT("ClawState carry default"),Defaults.carryHeight,PB.carryHeight);
    TestEqual(TEXT("The suggested keeper name is Keeper"),Data->SuggestedName(false).ToString(),FString(TEXT("Keeper")));
    TestEqual(TEXT("The suggested arm name is Moth"),Data->SuggestedName(true).ToString(),FString(TEXT("Moth")));
    if (TestEqual(TEXT("Day rows match defaultGameData()"),int(Built.days.size()),int(Core.days.size())))
        for (size_t I=0;I<Core.days.size();++I) {
            const FString Day=FString::Printf(TEXT("Day %d"),Core.days[I].day);
            Same(Day+TEXT(" number"),Built.days[I].day,Core.days[I].day); Same(Day+TEXT(" act"),Built.days[I].act,Core.days[I].act);
            Same(Day+TEXT(" orders"),Built.days[I].orders,Core.days[I].orders);
            Same(Day+TEXT(" ritual"),Built.days[I].ritualSeconds,Core.days[I].ritualSeconds);
            TestFalse(Day+TEXT(" has a title"),Data->DayTitle(Core.days[I].day).IsEmpty());
        }
    if (TestEqual(TEXT("Beat rows match defaultGameData()"),int(Built.beats.size()),int(Core.beats.size())))
        for (size_t I=0;I<Core.beats.size();++I) {
            const StoryBeat &A=Built.beats[I], &B=Core.beats[I];
            const FString Beat=UTF8_TO_TCHAR(B.id.c_str());
            SameText(FString::Printf(TEXT("Beat %d id"),int(I)),A.id,B.id);
            Same(Beat+TEXT(" day"),A.day,B.day); Same(Beat+TEXT(" when"),int(A.when),int(B.when));
            Same(Beat+TEXT(" count"),A.count,B.count); Same(Beat+TEXT(" kind"),int(A.kind),int(B.kind));
            SameText(Beat+TEXT(" world change"),A.world,B.world);
            const UStoryBeatAsset* Row=Data->Beat(int(I));
            TestTrue(Beat+TEXT(" has its text"),Row && !Row->Body.IsEmpty());
            if (Row && Row->Kind==EBeatKind::Page) TestFalse(Beat+TEXT(" (a notebook page) has a title"),Row->Title.IsEmpty());
        }
    for (int S=0;S<Built.shops;++S) TestFalse(TEXT("Every shop has a name"),Data->ShopName(S).IsEmpty());

    // The loader refuses broken data instead of guessing.
    UOrderNo1Data* Broken=DuplicateObject<UOrderNo1Data>(Data,GetTransientPackage());
    Broken->Toys.Swap(0,1);
    GameData Unused;
    TestFalse(TEXT("Toys out of Core order are refused"),Broken->Build(Unused,Error));
    Broken=DuplicateObject<UOrderNo1Data>(Data,GetTransientPackage());
    Broken->Economy=nullptr;
    TestFalse(TEXT("A missing economy is refused"),Broken->Build(Unused,Error));
    Broken=DuplicateObject<UOrderNo1Data>(Data,GetTransientPackage());
    Broken->Claw=nullptr;
    TestFalse(TEXT("A missing claw asset is refused"),Broken->Build(Unused,Error));
    return !HasAnyErrors();
}
#endif
