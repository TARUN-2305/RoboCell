#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/safety/SafetyControl.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnhancedSafety,"RoboCell.Core.Enhanced.SafetyControl",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEnhancedSafety::RunTest(const FString&) {
    using namespace RoboCell;
    SafetyControl s;
    s.logging=s.twoTier=s.interlocks=true;
    s.update(4.75f,4,true,false);
    TestTrue(TEXT("Slow zone scales speed continuously"),s.slow && s.speed==.5f && s.light==StackLight::Amber);
    s.update(3,4,true,false);
    TestTrue(TEXT("Crossing stop zone halts"),s.stop && s.speed==0);
    s.pressEmergency();
    TestFalse(TEXT("Cannot release before evacuation"),s.release());
    s.update(6,4,true,false);
    TestTrue(TEXT("Clear zone cannot release latching stop"),s.stop);
    TestFalse(TEXT("Cannot resume before release"),s.resume());
    TestTrue(TEXT("May release in clear cell"),s.release());
    s.update(6,4,true,false);
    TestTrue(TEXT("Blue lamp requests acknowledgement"),s.light==StackLight::Blue);
    TestTrue(TEXT("Panel acknowledgement"),s.acknowledge());
    s.setDoor(true); s.update(6,4,true,false);
    TestFalse(TEXT("Open door prevents restart"),s.resume());
    s.setDoor(false); s.update(6,4,true,true);
    TestFalse(TEXT("Interrupted light curtain prevents restart"),s.resume());
    s.update(6,4,true,false);
    TestTrue(TEXT("Explicit final resume"),s.resume());
    s.update(6,4,true,false);
    TestTrue(TEXT("Clear and running"),!s.stop && s.light==StackLight::Green);
    s.setBypass(true); s.update(3,4,true,false);
    const auto count=s.events.size();
    s.update(3,4,true,false);
    TestTrue(TEXT("Bypassed entry produces one incident"),s.bypassIncident && !s.stop && s.events.size()==count &&
        s.events.back().event==SafetyEvent::BypassIncident);
    s.pressEmergency(); s.update(3,4,true,false);
    TestTrue(TEXT("E-stop retains priority over bypass"),s.stop);
    TestTrue(TEXT("Events carry ordered simulation ticks"),s.events.front().tick<s.events.back().tick);
    return !HasAnyErrors();
}
#endif
