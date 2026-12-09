#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/Simulation.h"
#include "RoboCell/game/Pilot.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include <algorithm>
#include <string>
#include <vector>

// The headless pacing simulation (docs/12 §11, §19; Gate 07): scripted players live through 20 nights in seconds and
// the test fails when a pacing target drifts. Four players: eager (buys as soon as it can), careful (a person's pace:
// two seconds of thought before every grip, release and letter), saver (never buys) and programmer (careful, and uses
// the teach pendant from night 3). Every player sleeps as soon as the receipt prints, so play time here is the
// shortest a keeper can take. -WritePacing writes the tables to docs/pacing.md.
namespace {
using namespace RoboCell;
constexpr int NIGHTS = 20;

struct Night {
    int orders = 0, planned = 0, stars = 0, earned = 0, bill = 0, drops = 0, slips = 0;
    float start = 0, shift = 0, evening = 0;   // play seconds since the game began
};
struct Event { std::string what; int night = 0; float at = 0; };
struct Run {
    const char* name = "";
    std::vector<Night> nights;
    std::vector<Event> events;
    float firstCoin = -1, firstUpgrade = -1, seconds = 0;
    int minCoins = 0, coins = 0, runs = 0, grips = 0, slips = 0, drops = 0;
    bool finished = false;
    std::string stall;
};

Run Live(const char* name, Pilot pilot) {
    Run r;
    r.name = name;
    App a;
    resetWorld(a);
    startWorkshop(a);
    const auto& w = a.workshop;
    const int limit = 60 * 60 * 60 * 3;   // three hours of play at most
    bool had[8]{};
    auto mark = [&](int slot, bool now, const char* what, float at) {
        if (now && !had[slot]) { had[slot] = true; r.events.push_back({what, w.cycle.day, at}); }
    };
    float shiftStart = -1;
    r.nights.push_back({});
    r.nights.back().planned = dayPlan(w).orders;
    r.events.push_back({"the claw, blocks", 1, 0});
    int step = 0;
    for (; step < limit; ++step) {
        const float now = step / 60.f;
        const DayPhase phase = w.cycle.phase;
        const int coins = w.coins, day = w.cycle.day;
        const bool owned0 = w.owned[0];
        applyPilot(a, pilotStep(a, pilot));
        updateSimulation(a, 1.f / 60);
        r.minCoins = std::min(r.minCoins, w.coins);
        if (r.firstCoin < 0 && w.coins > coins && shiftStart >= 0) r.firstCoin = now - shiftStart;
        if (r.firstUpgrade < 0 && w.owned[0] && !owned0) r.firstUpgrade = now;
        mark(0, w.coins > 0, "first coins", now);
        mark(1, w.owned[0], "rubber pads bought", now);
        mark(2, toyAvailable(w, ToyKind::Ball), "balls", now);
        mark(3, upgradeAvailable(w, Upgrade::VJaws), "V-jaws in stock", now);
        mark(4, pendantOwned(a), "the teach pendant", now);
        mark(5, toyAvailable(w, ToyKind::Duck), "rubber ducks", now);
        mark(6, pendantLoopsOwned(a), "loops and speed", now);
        mark(7, toyAvailable(w, ToyKind::Bear), "plush bears", now);
        Night& n = r.nights.back();
        if (phase == DayPhase::Morning && w.cycle.phase == DayPhase::Shift) { n.shift = now; if (shiftStart < 0) shiftStart = now; }
        if (phase == DayPhase::Shift && w.cycle.phase == DayPhase::Evening) {
            const Receipt& t = w.cycle.today;
            n.orders = t.orders; n.stars = t.stars; n.earned = t.earned; n.bill = t.electricity; n.drops = t.drops; n.slips = t.slips;
            n.evening = now;
            if (n.orders < n.planned && r.stall.empty()) {
                // What the player was trying to do when the clock ran out (for the report).
                Pilot probe = pilot;
                const PilotCommand next = pilotStep(a, probe);
                const Part* toy = probe.toy >= 0 ? &a.parts[probe.toy] : nullptr;
                char text[400];
                std::snprintf(text, sizeof text, "night %d short (%d of %d): order needs %d/%d/%d/%d has %d/%d/%d/%d; tool %d; claw (%.2f %.2f %.2f) tip y %.2f; "
                    "toy %d kind %d at (%.2f %.2f %.2f) state %d; move (%.2f %.2f %.2f) roll %d grip %d; held %d; last slip %d; message '%s'",
                    w.cycle.day, n.orders, n.planned, w.order.need[0], w.order.need[1], w.order.need[2], w.order.need[3],
                    w.order.have[0], w.order.have[1], w.order.have[2], w.order.have[3], int(w.tool),
                    a.claw.target.x, a.claw.target.y, a.claw.target.z, a.pose.tip.y, probe.toy, toy ? toy->kind : -1,
                    toy ? toy->pos.x : 0.f, toy ? toy->pos.y : 0.f, toy ? toy->pos.z : 0.f, toy ? toy->state : -1,
                    next.move.x, next.move.y, next.move.z, next.roll, int(next.grip), a.arm.heldPart, int(w.lastSlip), a.message.c_str());
                r.stall = text;
            }
            if (day == NIGHTS) { r.finished = true; break; }
        }
        if (w.cycle.day != day) {
            r.nights.push_back({});
            r.nights.back().start = now;
            r.nights.back().planned = dayPlan(w).orders;
        }
    }
    if (!r.finished) {
        char text[200];
        std::snprintf(text, sizeof text, "night %d phase %d order #%d packed %d/%d held %d message '%s'", w.cycle.day,
                      int(w.cycle.phase), w.order.number, w.order.packed(), w.order.items(), a.arm.heldPart, a.message.c_str());
        r.stall = text;
    }
    r.seconds = step / 60.f;
    r.coins = w.coins;
    r.runs = w.pendant.runs;
    r.grips = w.grips; r.slips = w.slips; r.drops = w.drops;
    return r;
}

FString Minutes(float seconds) { return FString::Printf(TEXT("%d:%02d"), int(seconds) / 60, int(seconds) % 60); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOrderNo1Pacing,"RoboCell.Core.Game.Pacing",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FOrderNo1Pacing::RunTest(const FString&) {
    const GameData data = defaultGameData();
    Pilot eager, careful, saver, programmer;
    careful.pause = 2;
    saver.shop = false;
    programmer.pause = 2;
    programmer.teach = true;
    std::vector<Run> runs = {Live("eager", eager), Live("careful", careful), Live("saver", saver), Live("programmer", programmer)};

    FString Report = TEXT("# Pacing simulation\n\nWritten by `RoboCell.Core.Game.Pacing` with `-WritePacing` (docs/12 §11, §19). Four scripted ")
        TEXT("players live through 20 nights; each sleeps as soon as the receipt prints, so these are the shortest play times. ")
        TEXT("Times are play time (minutes:seconds) since the game began.\n\n");
    Report += TEXT("| Player | Nights | Play time | First coins (after the shift starts) | First upgrade | Coins at the end | Grips | Slips | Drops | Program runs |\n|---|---|---|---|---|---|---|---|---|---|\n");
    for (const Run& r : runs)
        Report += FString::Printf(TEXT("| %s | %d | %s | %.0f s | %s | %d | %d | %d | %d | %d |\n"), UTF8_TO_TCHAR(r.name), int(r.nights.size()),
            *Minutes(r.seconds), r.firstCoin, r.firstUpgrade < 0 ? TEXT("never") : *Minutes(r.firstUpgrade), r.coins, r.grips, r.slips, r.drops, r.runs);
    const Run& person = runs[1];
    Report += TEXT("\n## Something new (the careful player)\n\n| When | Night | What | Since the last |\n|---|---|---|---|\n");
    std::vector<Event> events = person.events;
    std::stable_sort(events.begin(), events.end(), [](const Event& x, const Event& y) { return x.at < y.at; });
    float last = 0, actOneGap = 0, laterGap = 0;
    for (const Event& e : events) {
        Report += FString::Printf(TEXT("| %s | %d | %s | %s |\n"), *Minutes(e.at), e.night, UTF8_TO_TCHAR(e.what.c_str()), *Minutes(e.at - last));
        (e.night <= 4 ? actOneGap : laterGap) = std::max(e.night <= 4 ? actOneGap : laterGap, e.at - last);
        last = e.at;
    }
    Report += TEXT("\n## Night by night (the careful player)\n\n| Night | Boxes | Stars | Earned | Bill | Slips | Drops | Night length |\n|---|---|---|---|---|---|---|---|\n");
    for (size_t i = 0; i < person.nights.size(); ++i) {
        const Night& n = person.nights[i];
        Report += FString::Printf(TEXT("| %d | %d of %d | %d | %d | %d | %d | %d | %s |\n"), int(i) + 1, n.orders, n.planned, n.stars, n.earned, n.bill,
            n.slips, n.drops, *Minutes(n.evening - n.start));
    }
    for (const Run& r : runs)
        AddInfo(FString::Printf(TEXT("%s: %d nights in %s, first coin %.0f s into the shift, first upgrade %s, coins %d, grips %d, slips %d, drops %d, program runs %d%s%s"),
            UTF8_TO_TCHAR(r.name), int(r.nights.size()), *Minutes(r.seconds), r.firstCoin, r.firstUpgrade < 0 ? TEXT("never") : *Minutes(r.firstUpgrade),
            r.coins, r.grips, r.slips, r.drops, r.runs, r.finished ? TEXT("") : TEXT(", DID NOT FINISH"),
            r.stall.empty() ? TEXT("") : *(FString(TEXT("; first short night: ")) + UTF8_TO_TCHAR(r.stall.c_str()))));
    AddInfo(FString::Printf(TEXT("Longest wait for something new: %s in nights 1-4, %s after (days 5-20 content is Gate 08)"), *Minutes(actOneGap), *Minutes(laterGap)));

    // Targets (docs/12 §11) and the economy's promises (§11, §17).
    for (const Run& r : runs) {
        const FString Who = UTF8_TO_TCHAR(r.name);
        TestTrue(Who + TEXT(" lives through all 20 nights"), r.finished);
        TestTrue(Who + TEXT(" never owes coins"), r.minCoins >= 0);
        for (size_t i = 0; i < r.nights.size(); ++i) {
            const Night& n = r.nights[i];
            TestTrue(Who + TEXT(": every bill is within its cap"), n.bill >= 0 && n.bill <= int(float(n.earned) * data.electricityShare));
            TestEqual(FString::Printf(TEXT("%s packs every box on night %d before the shift ends"), *Who, int(i) + 1), n.orders, n.planned);
        }
        bool pendantOnThree = false;
        for (const Event& e : r.events) if (e.what == "the teach pendant") pendantOnThree = e.night == data.pendant.fromDay;
        TestTrue(Who + TEXT(": the teach pendant comes on night 3 (docs/12 §11)"), pendantOnThree);
    }
    TestTrue(TEXT("First coins within a minute of the first shift, at a person's pace (docs/12 §11)"), person.firstCoin >= 0 && person.firstCoin < 60);
    TestTrue(TEXT("First upgrade within four minutes, at a person's pace (docs/12 §11)"), person.firstUpgrade >= 0 && person.firstUpgrade < 240);
    TestTrue(TEXT("Something new at least every 25 minutes through nights 1-4 (docs/12 §11)"), actOneGap <= 25 * 60);
    int prices = 0;
    for (const UpgradeSpec& u : data.upgrades) prices += u.cost;
    TestTrue(TEXT("A saver can afford every upgrade by night 20 (the economy does not starve)"), runs[2].coins >= prices);
    TestTrue(TEXT("The programmer's program carries toys (one run, one toy)"), runs[3].runs >= 10);
    TestTrue(TEXT("Careful play drops nothing"), person.drops == 0 && runs[3].drops == 0);

    if (FParse::Param(FCommandLine::Get(), TEXT("WritePacing")))
        FFileHelper::SaveStringToFile(Report, *(FPaths::ProjectDir() / TEXT("docs/pacing.md")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    return !HasAnyErrors();
}
#endif
