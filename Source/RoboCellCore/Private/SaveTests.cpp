#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/Simulation.h"
#include "RoboCell/game/Pilot.h"
#include "RoboCell/game/Save.h"
#include <algorithm>
#include <string>

// Order No. 1 saves (Gate 07): a save loads back to the same save at every moment of a night, the loaded night goes on
// as it would have, two loads of one save play out bit for bit alike, a save from before the lorry (version 1) migrates,
// and anything that is not a good save is refused without touching the game.
namespace {
using namespace RoboCell;
App Fresh() { App a; resetWorld(a); startWorkshop(a); return a; }
bool Pack(App& a) {   // as OrderNo1Tests.cpp: teleports the needed toys into the box
    auto& w = a.workshop;
    const int number = w.order.number;
    for (int k = 0; k < TOY_KINDS; ++k)
        for (int n = w.order.need[k] - w.order.have[k]; n > 0; --n)
            for (Part& p : a.parts)
                if (p.kind == k && p.state == PART_TABLE) { p.state = PART_BIN; p.pos = w.boxPos; break; }
    workshopStep(a, 0);
    return w.order.number != number || w.cycle.phase == DayPhase::Evening;
}
void Run(App& a, int steps) { for (int i = 0; i < steps; ++i) updateSimulation(a, 1.f / 60); }
FString Ids(const Workshop& w) {
    FString s;
    for (int i : w.story.fired) s += FString(UTF8_TO_TCHAR(w.data.beats[i].id.c_str())) + TEXT(" ");
    return s;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOrderNo1Save,"RoboCell.Core.Game.Save",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FOrderNo1Save::RunTest(const FString&) {
    App a = Fresh();
    auto& w = a.workshop;
    auto& c = w.cycle;
    // Round trips at each moment of the first two nights.
    auto Trip = [&](const TCHAR* Moment) {
        const std::string text = saveGame(a);
        App b = Fresh();
        std::string error;
        if (!TestTrue(FString::Printf(TEXT("%s: the save loads (%s)"), Moment, UTF8_TO_TCHAR(error.c_str())), loadGame(b, text, &error)))
            return b;
        const Workshop& v = b.workshop;
        TestEqual(FString::Printf(TEXT("%s: loading and saving again gives the same save"), Moment),
            FString(UTF8_TO_TCHAR(saveGame(b).c_str())), FString(UTF8_TO_TCHAR(text.c_str())));
        TestTrue(FString::Printf(TEXT("%s: the night, phase, clock, coins and notes come back"), Moment),
            v.cycle.day == c.day && v.cycle.phase == c.phase && std::abs(v.cycle.minutes - c.minutes) < 1e-3f &&
            v.coins == w.coins && Ids(v) == Ids(w) && v.post.unread() == w.post.unread() && v.dockBoxes == w.dockBoxes);
        int short_ = 0;
        for (int k = 0; k < TOY_KINDS; ++k) {
            int onTable = 0;
            for (const Part& p : b.parts) onTable += p.kind == k && p.state == PART_TABLE;
            short_ += std::max(0, v.order.need[k] - onTable);
        }
        TestEqual(FString::Printf(TEXT("%s: the hopper holds what the order on the bench needs"), Moment), short_, 0);
        TestTrue(FString::Printf(TEXT("%s: the box on the bench starts empty and nothing is held"), Moment),
            v.order.packed() == 0 && b.arm.heldPart < 0 && v.resumes == 1);
        return b;
    };
    Trip(TEXT("Night 1, waking"));
    while (!w.post.arrived) Run(a, 60);
    Trip(TEXT("Night 1, the mail in"));
    readLetter(a, 0);
    Trip(TEXT("Night 1, a note read"));
    skipRitual(a);
    Pack(a); Pack(a);
    TestTrue(TEXT("Rubber pads bought"), buyUpgrade(a, Upgrade::RubberPads));
    Run(a, 90);
    App mid = Trip(TEXT("Night 1, two boxes packed and pads bought"));
    TestTrue(TEXT("The pads and the clock's progress survive"), mid.workshop.owned[int(Upgrade::RubberPads)] &&
        mid.workshop.cycle.phase == DayPhase::Shift && mid.workshop.cycle.ordersToday == 2);
    // The loaded night goes on: its remaining orders pack, the receipt counts the whole night.
    while (mid.workshop.cycle.phase == DayPhase::Shift && Pack(mid)) {}
    TestTrue(TEXT("A loaded night packs its remaining orders to the evening"), mid.workshop.cycle.phase == DayPhase::Evening &&
        mid.workshop.cycle.today.orders == dayPlan(mid.workshop).orders && mid.workshop.dockBoxes == dayPlan(mid.workshop).orders);
    while (c.phase == DayPhase::Shift && Pack(a)) {}
    TestEqual(TEXT("The loaded night ends with the coins the unbroken one has"), mid.workshop.coins, w.coins);
    const int done = w.ordersDone;
    Run(a, 240);
    TestEqual(TEXT("The evening packs nothing more"), w.ordersDone, done);
    Trip(TEXT("Night 1, evening"));
    nextDay(a);
    Trip(TEXT("Night 2, waking"));
    skipRitual(a);
    Pack(a);
    App two = Trip(TEXT("Night 2, the first box (the west line awake)"));
    TestTrue(TEXT("The lines woken so far stay awake"), storyWorld(two.workshop, "line_east") && storyWorld(two.workshop, "line_west") &&
        !storyWorld(two.workshop, "line_south"));

    // Two loads of one save play out alike.
    {
        const std::string text = saveGame(a);
        App x = Fresh(), y = Fresh();
        loadGame(x, text); loadGame(y, text);
        Pilot px, py;
        for (int i = 0; i < 1500; ++i) {
            applyPilot(x, pilotStep(x, px)); updateSimulation(x, 1.f / 60);
            applyPilot(y, pilotStep(y, py)); updateSimulation(y, 1.f / 60);
        }
        TestTrue(TEXT("Two loads of one save play the same night bit for bit"), stateHash(x) == stateHash(y) && x.workshop.ordersDone > w.ordersDone);
    }

    // Version 1: a save from before the lorry, mid-shift on night 2. It resumes at night 3's waking.
    {
        const std::string v1 = R"({"game":"OrderNo1","version":1,"night":2,"phase":"shift","coins":31,"ordersDone":7,
            "orderNumber":8,"upgrades":["pads"],"padLevel":1,"tool":"vjaws","rng":123456,"grips":20,"slips":1,"drops":0,
            "story":["listing","note_lamp","note_first_coin","page_grips","note_balls"]})";
        TestEqual(TEXT("Version 1 is recognised"), saveVersion(v1), 1);
        App m = Fresh();
        std::string error;
        TestTrue(TEXT("A version 1 save loads"), loadGame(m, v1, &error));
        const Workshop& v = m.workshop;
        TestTrue(TEXT("It wakes on the next night, at 18:30, before the lorry"), v.cycle.day == 3 && v.cycle.phase == DayPhase::Morning &&
            v.cycle.minutes == 0 && !v.post.arrived);
        TestTrue(TEXT("Coins, the pads, the V-jaws and the boxes made come over"), v.coins == 31 && v.owned[int(Upgrade::RubberPads)] &&
            v.padLevel == 1 && v.tool == ToolKind::VJaws && v.ordersDone == 7);
        TestTrue(TEXT("Its boxes left as they were packed: shipped, none at the dock"), v.shipped == 7 && v.dockBoxes == 0);
        TestTrue(TEXT("Night 2's notes it never saw fire quietly: the west line is awake"), beatFired(v, "note_west_line") &&
            beatFired(v, "note_tea") && beatFired(v, "page_round") && storyWorld(v, "line_west") && !storyWorld(v, "line_south"));
        TestTrue(TEXT("Night 3's note waits in the post with tonight's orders, numbered on from its last"),
            !beatFired(v, "note_truck") && !v.post.letters.empty() && v.post.letters[0].kind == LetterKind::Note &&
            int(v.tonight.size()) == dayPlan(v).orders && v.tonight.front().number == 9);
        TestEqual(TEXT("Saved again, it is version 2"), saveVersion(saveGame(m)), SAVE_VERSION);
    }

    // Data that has changed since: unknown beats and toys are skipped.
    {
        std::string text = saveGame(a);
        const std::string story = "\"story\": [";
        text.insert(text.find(story) + story.size(), "\n    \"note_from_the_future\",");
        const std::string need = "\"need\": {";
        text.insert(text.find(need) + need.size(), "\n        \"robot\": 3,");
        App m = Fresh();
        std::string error;
        TestTrue(FString::Printf(TEXT("A save naming a beat and a toy the game no longer has still loads (%s)"), UTF8_TO_TCHAR(error.c_str())),
            loadGame(m, text, &error) && Ids(m.workshop) == Ids(w));
    }

    // Not a save, or one this game cannot read: refused, and the game is untouched.
    const uint64_t before = stateHash(a);
    const std::string current = saveGame(a);
    std::string newer = current;
    const std::string current_ = "\"version\": " + std::to_string(SAVE_VERSION);
    newer.replace(newer.find(current_), current_.size(), "\"version\": 99");
    std::string noCoins = current;
    noCoins.replace(noCoins.find("\"coins\""), 7, "\"cash\"");
    for (const std::string& bad : {std::string("not json"), std::string("{}"), std::string(R"({"game":"Other","version":1})"), newer, noCoins}) {
        std::string error;
        TestFalse(FString::Printf(TEXT("Refused: %s"), UTF8_TO_TCHAR(bad.substr(0, 24).c_str())), loadGame(a, bad, &error));
        TestFalse(TEXT("...with a reason"), error.empty());
    }
    TestEqual(TEXT("A refused save leaves the game as it was"), stateHash(a), before);
    return !HasAnyErrors();
}
#endif
