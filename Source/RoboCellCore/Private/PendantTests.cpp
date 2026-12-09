#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/Simulation.h"
#include "RoboCell/game/Pilot.h"
#include "RoboCell/game/Save.h"
#include <algorithm>
#include <cmath>
#include <string>

// Order No. 1's teach pendant (docs/12 §8, §12) and the keeper's names (§21): when it comes, what a waypoint holds,
// a program that carries a held toy to the box and lets it go, loops and speed from night 4, the keeper taking over,
// the shift ending, something in the way, determinism, and the save carrying the program and the names.
namespace {
using namespace RoboCell;
App Night(int night) {
    App a;
    resetWorld(a);
    startWorkshop(a);
    a.workshop.cycle.day = night;
    // The tools a keeper has by night 3, so a held toy is a secure grip (the transit-slip rules have their own tests).
    a.workshop.owned[int(Upgrade::RubberPads)] = a.workshop.owned[int(Upgrade::VJaws)] = true;
    a.workshop.padLevel = 1;
    restartNight(a);
    skipRitual(a);
    return a;
}
void Run(App& a, int steps) { for (int i = 0; i < steps; ++i) updateSimulation(a, 1.f / 60); }
// Plays until the program stops (or the limit), returning the largest claw acceleration on the way.
float RunProgram(App& a, int limit = 60 * 40) {
    float most = 0;
    for (int i = 0; i < limit && a.workshop.pendant.playing; ++i) {
        updateSimulation(a, 1.f / 60);
        most = std::max(most, a.claw.acceleration);
    }
    return most;
}
// The scripted player grabs the next toy the order needs (and nothing else).
bool Grab(App& a) {
    Pilot pilot;
    pilot.shop = false;
    for (int i = 0; i < 60 * 30 && a.arm.heldPart < 0; ++i) {
        PilotCommand cmd = pilotStep(a, pilot);
        applyPilot(a, cmd);
        updateSimulation(a, 1.f / 60);
    }
    setClawInput(a, {}, 0, false);
    return a.arm.heldPart >= 0;
}
// Over the box at carry height, jaws closed; let go there; back over the hopper with the jaws open.
void CarryProgram(App& a) {
    auto& w = a.workshop;
    const float carry = a.claw.carryHeight, roll = a.claw.roll;
    w.pendant.points = {{{w.boxPos.x, carry, w.boxPos.z}, roll, true},
                        {{w.boxPos.x, carry, w.boxPos.z}, roll, false},
                        {{(w.hopperMin.x + w.hopperMax.x) * .5f, carry, 0}, 0, false}};
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOrderNo1Pendant,"RoboCell.Core.Game.Pendant",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FOrderNo1Pendant::RunTest(const FString&) {
    // Not before night 3.
    {
        App a = Night(2);
        TestFalse(TEXT("Night 2: no pendant yet"), pendantOwned(a));
        TestFalse(TEXT("Night 2: recording does nothing"), pendantRecord(a) || !a.workshop.pendant.points.empty());
    }
    App a = Night(3);
    auto& w = a.workshop;
    auto& p = w.pendant;
    TestTrue(TEXT("Night 3: the pendant is in the drawer, with M.'s note"), pendantOwned(a) && beatFired(w, "note_pendant") &&
        storyWorld(w, "pendant"));
    TestFalse(TEXT("Night 3: loops wait for night 4"), pendantSetLoops(a, 3) || pendantSetSpeed(a, 50));
    TestFalse(TEXT("Playing an empty program does nothing"), pendantPlay(a));

    // A waypoint is where the tip is, how the jaws are turned and whether they are closed.
    Run(a, 10);
    TestTrue(TEXT("Record takes the claw's pose"), pendantRecord(a) && p.points.size() == 1 &&
        (p.points[0].at - a.claw.target).length() < 1e-6f && p.points[0].roll == a.claw.roll && !p.points[0].closed);
    TestTrue(TEXT("Undo removes it"), pendantUndo(a) && p.points.empty());
    for (int i = 0; i < w.data.pendant.maxPoints; ++i) pendantRecord(a);
    TestFalse(TEXT("The pendant holds at most its waypoints"), pendantRecord(a) || int(p.points.size()) != w.data.pendant.maxPoints);
    TestTrue(TEXT("Clear empties it"), pendantClear(a) && p.points.empty());

    // The carry: grab by hand, let the program take the toy to the box.
    TestTrue(TEXT("The keeper grabs a toy the order needs"), Grab(a));
    // (The fingers stop at the toy's faces, more than half open: the pendant still knows the jaws hold something.)
    TestTrue(TEXT("Holding a toy, a waypoint records the jaws closed"), pendantRecord(a) && p.points.back().closed && a.arm.theta[J_GRIPPER] > .5f);
    pendantClear(a);
    const int toy = a.arm.heldPart, packed = w.order.packed(), number = w.order.number;
    CarryProgram(a);
    TestTrue(TEXT("Play starts the program"), pendantPlay(a) && p.playing);
    TestFalse(TEXT("Waypoints cannot change while it plays"), pendantRecord(a) || pendantUndo(a) || pendantClear(a));
    const float most = RunProgram(a);
    TestFalse(TEXT("The program finishes by itself"), p.playing);
    TestEqual(TEXT("It ran once"), p.runs, 1);
    TestTrue(TEXT("The program let the toy go over the box, and the box counted it"),
        a.arm.heldPart < 0 && (w.order.packed() == packed + 1 || w.order.number != number) && toy >= 0);
    TestTrue(TEXT("It ends at its last waypoint"), (a.claw.target - p.points.back().at).length() < .02f);
    TestTrue(TEXT("At 100% it moves no harder than the free claw"), most <= a.claw.accel * 1.01f);

    // The keeper always has the last word.
    TestTrue(TEXT("Play again"), pendantPlay(a));
    Run(a, 20);
    setClawInput(a, {1, 0, 0}, 0, false);
    TestFalse(TEXT("Touching the stick stops the program"), p.playing);
    setClawInput(a, {}, 0, false);
    TestTrue(TEXT("Play again"), pendantPlay(a));
    TestTrue(TEXT("The stop command stops it"), pendantCommand(a, PendantOp::Stop) && !p.playing);

    // Something in the way: holding a toy, a waypoint lower than the box's floor lets it go. The toy comes to rest on
    // the floor and the program gives up.
    TestTrue(TEXT("Another toy in hand"), Grab(a));
    p.points = {{{w.boxPos.x, a.claw.minHeight, w.boxPos.z}, a.claw.roll, true}};
    pendantPlay(a);
    RunProgram(a, 60 * 30);
    TestTrue(TEXT("A waypoint the claw cannot reach stops the program with a reason"), !p.playing &&
        a.message.find("in the way") != std::string::npos);

    // Night 4: loops and speed. Speed 25% moves like Shift.
    {
        App b = Night(4);
        auto& q = b.workshop.pendant;
        TestTrue(TEXT("Night 4: loops and speed"), pendantLoopsOwned(b) && pendantSetLoops(b, 2) && pendantSetSpeed(b, 25));
        TestFalse(TEXT("Loops are 1-9 and speed 25-100 in quarters"), pendantSetLoops(b, 10) || pendantSetSpeed(b, 60) ||
            pendantSetSpeed(b, 0) || pendantSetLoops(b, 0));
        CarryProgram(b);
        pendantPlay(b);
        const float gentle = RunProgram(b);
        TestEqual(TEXT("Two loops run the program twice"), q.runs, 2);
        TestTrue(TEXT("At 25% it moves no harder than Shift"), gentle <= b.claw.gentleAccel * 1.01f);
        // The shift ends: the program waits for the next one.
        pendantSetLoops(b, 9);
        pendantPlay(b);
        const ClockPlan& k = b.workshop.data.clock;
        b.workshop.cycle.minutes = k.sinceWake(k.shiftEnd) * 60.f - .5f;
        Run(b, 60);
        TestTrue(TEXT("The end of the shift stops the program"), b.workshop.cycle.phase == DayPhase::Evening && !q.playing);
        TestFalse(TEXT("Programs only run during the shift"), pendantPlay(b));
    }

    // Two runs of one program are the same, step for step.
    {
        App x = Night(4), y = Night(4);
        for (App* s : {&x, &y}) { Grab(*s); CarryProgram(*s); pendantSetSpeed(*s, 50); pendantPlay(*s); RunProgram(*s); }
        TestTrue(TEXT("A program plays the same every time"), stateHash(x) == stateHash(y) && x.workshop.pendant.runs == 1);
    }

    // Names.
    TestEqual(TEXT("Names are trimmed and inner spaces collapse"), FString(UTF8_TO_TCHAR(cleanName("  Old   Moth ").c_str())), FString(TEXT("Old Moth")));
    TestEqual(TEXT("R2-D2 is a name"), FString(UTF8_TO_TCHAR(cleanName("R2-D2").c_str())), FString(TEXT("R2-D2")));
    for (const char* bad : {"", "   ", "seventeen letters", "Moth!", "M\xC3\xB6th", "a\tb\x01"})
        TestTrue(FString::Printf(TEXT("Not a name: '%s'"), UTF8_TO_TCHAR(bad)), cleanName(bad).empty());
    TestTrue(TEXT("The badge and the arm take their names"), setName(a, NameKind::Keeper, " Asha ") && setName(a, NameKind::Arm, "Moth") &&
        w.keeperName == "Asha" && w.armName == "Moth");
    TestFalse(TEXT("A bad name leaves the old one"), setName(a, NameKind::Arm, "!!") || w.armName != "Moth");

    // The save carries the names and the program; a version 2 save loads with neither.
    CarryProgram(a);
    pendantSetLoops(a, 3);   // night 3: refused, stays 1
    const std::string text = saveGame(a);
    TestEqual(TEXT("Saves are version 3"), saveVersion(text), 3);
    App loaded = Night(1);
    std::string error;
    TestTrue(FString::Printf(TEXT("It loads (%s)"), UTF8_TO_TCHAR(error.c_str())), loadGame(loaded, text, &error));
    const Workshop& v = loaded.workshop;
    TestTrue(TEXT("Names and the program come back"), v.keeperName == "Asha" && v.armName == "Moth" &&
        v.pendant.points.size() == p.points.size() && (v.pendant.points[1].at - p.points[1].at).length() < 1e-6f &&
        v.pendant.points[0].closed && !v.pendant.points[1].closed && !v.pendant.playing && v.pendant.loops == 1);
    // (This keeper skipped to night 3, so loading fires nights 1-2's beats quietly; from then on a save is stable.)
    const std::string again = saveGame(loaded);
    App reloaded = Night(1);
    loadGame(reloaded, again, &error);
    TestEqual(TEXT("Loaded and saved again, it is the same save"), FString(UTF8_TO_TCHAR(saveGame(reloaded).c_str())), FString(UTF8_TO_TCHAR(again.c_str())));
    std::string older = text;
    older.replace(older.find("\"version\": 3"), 12, "\"version\": 2");
    App two = Night(1);
    TestTrue(TEXT("A version 2 save still loads"), loadGame(two, older, &error));
    TestTrue(TEXT("...with no names chosen and an empty pendant"), two.workshop.keeperName.empty() && two.workshop.armName.empty() &&
        two.workshop.pendant.points.empty());
    std::string odd = text;
    odd.replace(odd.find("\"arm\": \"Moth\""), 13, "\"arm\": \"<script>\"");
    App three = Night(1);
    TestTrue(TEXT("A save with a bad name loads, without the name"), loadGame(three, odd, &error) && three.workshop.armName.empty() &&
        three.workshop.keeperName == "Asha");
    return !HasAnyErrors();
}
#endif
