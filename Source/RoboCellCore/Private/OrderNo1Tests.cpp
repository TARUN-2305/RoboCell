#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/Simulation.h"
#include "RoboCell/game/Pilot.h"
#include <algorithm>
#include <cmath>
#include <vector>

// Order No. 1 (docs/12): grip model, workshop rules and a scripted playthrough of the grab prototype.
namespace {
using namespace RoboCell;
GripInput Grab(ToyKind toy, ToolKind tool, float offset = 0, float yaw = 0, int pads = 0) {
    GripInput in;
    in.toy = toy; in.tool = tool; in.offset = offset; in.yawError = yaw; in.padLevel = pads;
    return in;
}
// Teleports the toys the current order still needs into the box and lets the workshop count them.
// Returns true once the order was packed (a new order was written or the evening began).
bool PackOrder(App& a) {
    auto& w = a.workshop;
    const int number = w.order.number;
    for (int k = 0; k < TOY_KINDS; ++k)
        for (int n = w.order.need[k] - w.order.have[k]; n > 0; --n)
            for (Part& p : a.parts)
                if (p.kind == k && p.state == PART_TABLE) { p.state = PART_BIN; p.pos = w.boxPos; break; }
    workshopStep(a, 0);
    return w.order.number != number || w.cycle.phase == DayPhase::Evening;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOrderNo1Grip,"RoboCell.Core.Game.Grip",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FOrderNo1Grip::RunTest(const FString&) {
    const ToyCatalog c = defaultToyCatalog();
    for (int t = 0; t < TOOL_KINDS; ++t)
        for (int k = 0; k < TOY_KINDS; ++k)
            TestTrue(TEXT("Tool fit within 0..1"), c.tools[t].fit[k] >= 0 && c.tools[t].fit[k] <= 1);
    for (int k = 0; k < TOY_KINDS; ++k) {
        TestTrue(TEXT("Every toy fits between the open jaws (18 cm)"), c.toys[k].halfWidth * 2 <= .36f);
        TestTrue(TEXT("Every toy pays at least one coin"), c.toys[k].coins >= 1);
    }

    // Symmetry folding.
    TestEqual(TEXT("Block: 100 deg folds to 10"), foldedYawError(100, 0, 90), 10.f, 1e-4f);
    TestEqual(TEXT("Block: -10 deg folds to 10"), foldedYawError(-10, 0, 90), 10.f, 1e-4f);
    TestEqual(TEXT("Block: worst case is 45"), foldedYawError(45, 0, 90), 45.f, 1e-4f);
    TestEqual(TEXT("Duck: 170 deg folds to 10"), foldedYawError(170, 0, 180), 10.f, 1e-4f);
    TestEqual(TEXT("Ball: any angle is aligned"), foldedYawError(123, 7, 0), 0.f);

    // Centred and aligned with the right tool: secure, no reason.
    auto g = evaluateGrip(c, Grab(ToyKind::Block, ToolKind::Jaws));
    TestTrue(TEXT("Centred block in jaws is secure"), g.outcome == GripOutcome::Secure && g.reason == SlipReason::None);
    TestEqual(TEXT("Quality equals tool fit when centred and aligned"), g.quality, c.tools[0].fit[0], 1e-5f);

    // Quality falls monotonically with offset and is lost at the tolerance.
    float previous = 2;
    for (int i = 0; i <= 10; ++i) {
        const float q = evaluateGrip(c, Grab(ToyKind::Duck, ToolKind::Jaws, c.toys[2].centreTolerance * i / 10)).quality;
        TestTrue(TEXT("Quality never rises as the offset grows"), q <= previous + 1e-6f);
        previous = q;
    }
    g = evaluateGrip(c, Grab(ToyKind::Block, ToolKind::Jaws, c.toys[0].centreTolerance));
    TestTrue(TEXT("At the centre tolerance the toy slips off-centre"), g.outcome == GripOutcome::SlipLift && g.reason == SlipReason::OffCentre);
    g = evaluateGrip(c, Grab(ToyKind::Block, ToolKind::Jaws, c.toys[0].centreTolerance * .5f));
    TestTrue(TEXT("Half the tolerance off-centre only wobbles"), g.outcome == GripOutcome::Wobbly && g.reason == SlipReason::OffCentre);

    // Twist.
    g = evaluateGrip(c, Grab(ToyKind::Duck, ToolKind::Jaws, 0, 60));
    TestTrue(TEXT("A duck turned 60 deg slips: twisted"), g.outcome == GripOutcome::SlipLift && g.reason == SlipReason::Twisted);
    g = evaluateGrip(c, Grab(ToyKind::Ball, ToolKind::VJaws, 0, 89));
    TestTrue(TEXT("A ball ignores yaw"), g.outcome == GripOutcome::Secure);
    TestTrue(TEXT("Plush forgives more twist than a block"),
        evaluateGrip(c, Grab(ToyKind::Bear, ToolKind::SoftFingers, 0, 40)).alignment >
        evaluateGrip(c, Grab(ToyKind::Block, ToolKind::Jaws, 0, 40)).alignment);

    // Tool fit and pads.
    g = evaluateGrip(c, Grab(ToyKind::Ball, ToolKind::Jaws));
    TestTrue(TEXT("Ball in flat jaws wobbles: wrong tool"), g.outcome == GripOutcome::Wobbly && g.reason == SlipReason::WrongTool);
    TestTrue(TEXT("Ball in V-jaws is secure"), evaluateGrip(c, Grab(ToyKind::Ball, ToolKind::VJaws)).outcome == GripOutcome::Secure);
    // Play-test 1: a ball in the old jaws was near impossible (about a 1 cm window). It must be hard but fair:
    // the old jaws hold it within about 3 cm of centre, and V-jaws hold it securely within about 3 cm.
    TestTrue(TEXT("Old jaws hold a ball 2.75 cm off-centre (wobbly)"),
        evaluateGrip(c, Grab(ToyKind::Ball, ToolKind::Jaws, .055f)).outcome == GripOutcome::Wobbly);
    TestTrue(TEXT("Old jaws lose a ball 4 cm off-centre"),
        evaluateGrip(c, Grab(ToyKind::Ball, ToolKind::Jaws, .08f)).outcome == GripOutcome::SlipLift);
    TestTrue(TEXT("Rubber pads widen the ball window (4 cm holds)"),
        evaluateGrip(c, Grab(ToyKind::Ball, ToolKind::Jaws, .08f, 0, 1)).outcome == GripOutcome::Wobbly);
    TestTrue(TEXT("V-jaws hold a ball 2.5 cm off-centre securely"),
        evaluateGrip(c, Grab(ToyKind::Ball, ToolKind::VJaws, .05f)).outcome == GripOutcome::Secure);
    TestTrue(TEXT("The old jaws never grip a ball securely, even with pads"),
        evaluateGrip(c, Grab(ToyKind::Ball, ToolKind::Jaws, 0, 0, 1)).outcome == GripOutcome::Wobbly);
    TestEqual(TEXT("Rubber pads add their bonus to jaw fit"),
        evaluateGrip(c, Grab(ToyKind::Bear, ToolKind::Jaws, 0, 0, 1)).fit, c.tools[0].fit[3] + c.padFitBonus, 1e-5f);
    TestEqual(TEXT("Soft fingers do not take pads"),
        evaluateGrip(c, Grab(ToyKind::Bear, ToolKind::SoftFingers, 0, 0, 1)).fit, c.tools[2].fit[3], 1e-5f);
    TestTrue(TEXT("Bear in old jaws wobbles"), evaluateGrip(c, Grab(ToyKind::Bear, ToolKind::Jaws)).outcome == GripOutcome::Wobbly);
    TestTrue(TEXT("Bear in V-jaws slips: wrong tool"),
        evaluateGrip(c, Grab(ToyKind::Bear, ToolKind::VJaws)).reason == SlipReason::WrongTool);

    // Transit: rigid toys held securely survive full claw acceleration; wobbly plush needs gentle moves.
    ClawState claw;
    for (ToyKind k : {ToyKind::Block, ToyKind::Duck}) {
        const auto best = evaluateGrip(c, Grab(k, ToolKind::Jaws));
        TestTrue(TEXT("Secure rigid toy carries full acceleration"), !transitSlips(best, claw.accel));
    }
    const auto plush = evaluateGrip(c, Grab(ToyKind::Bear, ToolKind::Jaws));
    TestTrue(TEXT("Wobbly bear slips at full acceleration"), transitSlips(plush, claw.accel));
    TestTrue(TEXT("Wobbly bear survives gentle acceleration"), !transitSlips(plush, claw.gentleAccel));
    const auto wobblyBall = evaluateGrip(c, Grab(ToyKind::Ball, ToolKind::Jaws));
    TestTrue(TEXT("Every wobbly grip survives gentle moves"), !transitSlips(wobblyBall, claw.gentleAccel));
    TestTrue(TEXT("Softer toys carry less at equal quality"),
        evaluateGrip(c, Grab(ToyKind::Bear, ToolKind::SoftFingers)).transitLimit <
        evaluateGrip(c, Grab(ToyKind::Block, ToolKind::Jaws)).transitLimit);
    TestTrue(TEXT("Every slip reason has player-facing text"),
        *slipReasonText(SlipReason::OffCentre) && *slipReasonText(SlipReason::Twisted) && *slipReasonText(SlipReason::WrongTool) &&
        *slipReasonText(SlipReason::TooFast) && *slipReasonText(SlipReason::NothingThere));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOrderNo1Workshop,"RoboCell.Core.Game.Workshop",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FOrderNo1Workshop::RunTest(const FString&) {
    App classic;
    resetWorld(classic);
    TestTrue(TEXT("Classic parts are not toys and the workshop is off"),
        !classic.workshop.enabled && !classic.claw.enabled && classic.parts.front().kind < 0);

    App a;
    resetWorld(a);
    startWorkshop(a);
    const auto& w = a.workshop;
    TestTrue(TEXT("Workshop on, claw on, bins and pillars cleared"), w.enabled && a.claw.enabled && a.bins.empty() && a.obstacles.empty());
    TestTrue(TEXT("Act I: basic stop zone on, extra safety kit not yet installed"),
        a.set.safetyEnabled && !a.guards.twoTier && !a.guards.interlocks && !a.guards.logging);
    {
        App guarded = a;
        skipRitual(guarded);
        guarded.op.pos = {0, FLOOR_Y, 0};
        const Vec3 before = guarded.claw.target;
        setClawInput(guarded, {1, 0, 0}, 0, false);
        for (int i = 0; i < 30; ++i) updateSimulation(guarded, 1.f / 60);
        TestTrue(TEXT("Someone inside the zone halts the claw"), guarded.arm.halted && (guarded.claw.target - before).length() < 1e-4f);
    }
    TestEqual(TEXT("Hopper holds the configured toy count"), int(a.parts.size()), w.data.hopperToys);
    TestEqual(TEXT("First order is two blocks"), w.order.need[int(ToyKind::Block)], 2);
    TestEqual(TEXT("First order has two items"), w.order.items(), 2);
    int blocks = 0;
    for (size_t i = 0; i < a.parts.size(); ++i) {
        const Part& p = a.parts[i];
        TestTrue(TEXT("Toys start on the table inside the hopper"), p.state == PART_TABLE && p.kind >= 0 &&
            p.pos.x >= w.hopperMin.x && p.pos.x <= w.hopperMax.x && p.pos.z >= w.hopperMin.z && p.pos.z <= w.hopperMax.z);
        TestTrue(TEXT("Hopper toys are within claw reach"),
            std::sqrt(p.pos.x * p.pos.x + p.pos.z * p.pos.z) <= a.claw.maxReach);
        blocks += p.kind == int(ToyKind::Block);
    }
    TestTrue(TEXT("The table holds the blocks the order needs"), blocks >= 2);

    App same; resetWorld(same); startWorkshop(same);
    App other; resetWorld(other); other.workshop.seed = 99; startWorkshop(other);
    TestEqual(TEXT("Same seed, same hopper"), stateHash(same), stateHash(a));
    TestTrue(TEXT("Different seed, different hopper"), stateHash(other) != stateHash(a));

    skipRitual(a);
    // Closing far from any toy grabs nothing and says why.
    a.claw.target = {1.f, 1.f, -1.f};
    setClawInput(a, {}, 0, false);
    updateSimulation(a, 1.f / 60);
    clawGrip(a);
    TestTrue(TEXT("Empty grab reports nothing between the jaws"), a.arm.heldPart < 0 && w.lastSlip == SlipReason::NothingThere);
    clawGrip(a);
    TestTrue(TEXT("Grip again reopens the jaws"), a.arm.theta[J_GRIPPER] > .5f);

    // A wobbly grip (a ball in the old jaws) survives the automatic lift without Shift, slips when carried
    // off at full speed, and carries with Shift held. Play-test 1: the lift used to stop with a jolt.
    {
        App lift;
        resetWorld(lift);
        startWorkshop(lift);
        skipRitual(lift);
        Part& ball = lift.parts[0];
        ball.kind = int(ToyKind::Ball);
        lift.claw.target = {ball.pos.x, lift.claw.minHeight, ball.pos.z};
        setClawInput(lift, {}, 0, false);
        updateSimulation(lift, 1.f / 60);
        clawGrip(lift);
        TestTrue(TEXT("A centred ball in the old jaws is a wobbly grip"),
            lift.arm.heldPart == 0 && lift.workshop.lastGrip.outcome == GripOutcome::Wobbly);
        for (int i = 0; i < 120; ++i) updateSimulation(lift, 1.f / 60);
        TestTrue(TEXT("The automatic lift brakes gently, so a wobbly ball survives it"),
            lift.arm.heldPart == 0 && lift.workshop.slips == 0);
        TestTrue(TEXT("The lift settles at carry height"), !lift.claw.autoLift && lift.claw.velocity.length() < 1e-4f &&
            std::fabs(lift.claw.target.y - lift.claw.carryHeight) < .03f);
        App gentle = lift;
        setClawInput(lift, {-1, 0, 0}, 0, false);
        for (int i = 0; i < 10; ++i) updateSimulation(lift, 1.f / 60);
        TestTrue(TEXT("Carried off at full speed, the wobbly ball slips: too fast"),
            lift.arm.heldPart < 0 && lift.workshop.lastSlip == SlipReason::TooFast);
        setClawInput(gentle, {-1, 0, 0}, 0, true);
        for (int i = 0; i < 30; ++i) updateSimulation(gentle, 1.f / 60);
        TestTrue(TEXT("With Shift held the wobbly ball carries"), gentle.arm.heldPart == 0 && gentle.workshop.slips == 0);
    }

    // Shop.
    TestFalse(TEXT("Cannot buy pads with no coins"), buyUpgrade(a, Upgrade::RubberPads));
    a.workshop.coins = 30;
    TestTrue(TEXT("Buy pads"), buyUpgrade(a, Upgrade::RubberPads));
    TestTrue(TEXT("Pads owned, level 1, coins spent"), w.owned[0] && w.padLevel == 1 && w.coins == 30 - w.data.upgrades[0].cost);
    TestFalse(TEXT("Cannot buy pads twice"), buyUpgrade(a, Upgrade::RubberPads));
    TestFalse(TEXT("Cannot switch to a tool you do not own"), cycleTool(a));
    TestFalse(TEXT("V-jaws are not in stock on night 1"), buyUpgrade(a, Upgrade::VJaws));
    a.workshop.cycle.day = 2;
    TestTrue(TEXT("Buy V-jaws on night 2 switches to them"), buyUpgrade(a, Upgrade::VJaws) && w.tool == ToolKind::VJaws);
    TestTrue(TEXT("Tool cycles back to jaws"), cycleTool(a) && w.tool == ToolKind::Jaws);
    a.workshop.cycle.day = 1;

    // Packing: a needed toy that lands in the box counts; the last one completes the order and pays.
    a.workshop.coins = 0;
    Part& first = a.parts[0];
    Part& second = a.parts[1];
    first.kind = second.kind = int(ToyKind::Block);
    first.state = second.state = PART_BIN;
    first.pos = second.pos = w.boxPos;
    workshopStep(a, 0);
    TestEqual(TEXT("Neat, drop-free order of two blocks pays 2 + 2 star coins"), w.coins, 4);
    TestTrue(TEXT("Three stars, one order done"), w.lastStars == 3 && w.ordersDone == 1);
    TestEqual(TEXT("Order #2 is written"), w.order.number, 2);
    TestTrue(TEXT("Night 1 orders only blocks"), w.order.items() >= 2 && w.order.need[int(ToyKind::Block)] == w.order.items());
    TestTrue(TEXT("Packed toys go back to the hopper"), a.parts[0].state == PART_TABLE && !a.parts[0].packed);

    // A toy the order does not need is set down beside the box.
    Part* stray = nullptr;
    for (auto& p : a.parts) if (p.kind >= 0 && !orderNeeds(a, ToyKind(p.kind))) { stray = &p; break; }
    if (!stray) { a.parts[2].kind = int(ToyKind::Duck); stray = &a.parts[2]; }
    if (!orderNeeds(a, ToyKind(stray->kind))) {
        stray->state = PART_BIN;
        stray->pos = w.boxPos;
        workshopStep(a, 0);
        TestTrue(TEXT("A toy not on the order is rejected beside the box"), stray->state == PART_TABLE && !stray->packed &&
            stray->pos.x > w.boxPos.x + w.boxHalf);
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOrderNo1Day,"RoboCell.Core.Game.Day",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FOrderNo1Day::RunTest(const FString&) {
    App a;
    resetWorld(a);
    startWorkshop(a);
    const auto& w = a.workshop;
    const auto& c = w.cycle;
    TestTrue(TEXT("Night 1 opens with the morning ritual"), c.day == 1 && c.phase == DayPhase::Morning);
    TestTrue(TEXT("The first order is already on the board"), w.order.number == 1 && w.order.items() == 2);
    TestTrue(TEXT("Night 1 opens with the job listing and M.'s lamp note"),
        w.story.fired.size() == 2 && beatFired(w, "listing") && beatFired(w, "note_lamp"));
    {
        App m = a;
        const Vec3 before = m.claw.target;
        setClawInput(m, {1, 0, 0}, 1, false);
        for (int i = 0; i < 30; ++i) updateSimulation(m, 1.f / 60);
        clawGrip(m);
        TestTrue(TEXT("The claw holds still during the ritual and does not grip"),
            (m.claw.target - before).length() < 1e-4f && m.arm.theta[J_GRIPPER] > .5f && m.workshop.grips == 0);
    }
    {
        App m = a;
        for (int i = 0; i < int(dayPlan(m.workshop).ritualSeconds * 60) + 2; ++i) updateSimulation(m, 1.f / 60);
        TestTrue(TEXT("The ritual ends by itself"), m.workshop.cycle.phase == DayPhase::Shift);
    }
    skipRitual(a);
    TestTrue(TEXT("Skipping the ritual starts the shift"), c.phase == DayPhase::Shift);
    TestFalse(TEXT("V-jaws are not in stock on night 1"), buyUpgrade(a, Upgrade::VJaws));

    const int plan = dayPlan(w).orders;
    for (int i = 0; i < plan - 1; ++i) TestTrue(TEXT("Night 1 order packs"), PackOrder(a));
    TestTrue(TEXT("The first coin brings M.'s note"), beatFired(w, "note_first_coin"));
    TestTrue(TEXT("The shift runs until its last order"), c.phase == DayPhase::Shift);
    {
        App billed = a;
        billed.claw.travel += 1000;
        PackOrder(billed);
        const Receipt& r = billed.workshop.cycle.today;
        TestEqual(TEXT("A long night's bill is capped at its share of the earnings"),
            r.electricity, int(std::floor(float(r.earned) * billed.workshop.data.electricityShare)));
        App broke = a;
        broke.claw.travel += 1000;
        broke.workshop.coins = 0;
        PackOrder(broke);
        TestTrue(TEXT("The bill never puts you in debt"), broke.workshop.coins >= 0 &&
            broke.workshop.cycle.today.electricity <= broke.workshop.cycle.today.earned);
    }
    const int before = w.coins;
    TestTrue(TEXT("The last order packs"), PackOrder(a));
    TestTrue(TEXT("After its orders the night turns to evening"), c.phase == DayPhase::Evening);
    const Receipt& r = c.today;
    TestEqual(TEXT("The receipt counts the night's orders"), r.orders, plan);
    TestEqual(TEXT("Neat, drop-free boxes earn three stars each"), r.stars, 3 * plan);
    TestEqual(TEXT("No claw travel, no electricity"), r.electricity, 0);
    TestTrue(TEXT("Coins add up"), w.coins == before + w.lastPayout - r.electricity && r.net() == r.earned - r.electricity);
    TestTrue(TEXT("Night 1 closes with a notebook page"), beatFired(w, "page_grips"));
    {
        App m = a;
        const int number = m.workshop.order.number;
        clawGrip(m);
        for (int i = 0; i < 120; ++i) updateSimulation(m, 1.f / 60);
        TestTrue(TEXT("The evening waits for the player: no grip, no new order"),
            m.workshop.cycle.phase == DayPhase::Evening && m.workshop.grips == 0 && m.workshop.order.number == number);
    }

    nextDay(a);
    TestTrue(TEXT("Night 2 opens with a new morning"), c.day == 2 && c.phase == DayPhase::Morning && c.ordersToday == 0 && c.today.orders == 0);
    TestTrue(TEXT("Balls arrive on night 2 and appear in its first order"),
        toyAvailable(w, ToyKind::Ball) && w.order.need[int(ToyKind::Ball)] >= 1);
    int balls = 0;
    for (const Part& p : a.parts) balls += p.state == PART_TABLE && p.kind == int(ToyKind::Ball);
    TestTrue(TEXT("The fresh hopper holds the balls the order needs"), balls >= w.order.need[int(ToyKind::Ball)]);
    TestTrue(TEXT("Night 2's note fires, and the dock stays shut"), beatFired(w, "note_balls") && !storyWorld(w, "dock"));
    skipRitual(a);
    TestTrue(TEXT("V-jaws are in stock on night 2"), upgradeAvailable(w, Upgrade::VJaws));
    for (int i = 0; i < 2; ++i) PackOrder(a);
    TestFalse(TEXT("The tea note waits for the third box"), beatFired(w, "note_tea"));
    PackOrder(a);
    TestTrue(TEXT("The tea note comes with the third box"), beatFired(w, "note_tea"));
    while (c.phase == DayPhase::Shift && PackOrder(a)) {}
    TestEqual(TEXT("Night 2 has its own length"), c.today.orders, dayPlan(w).orders);
    nextDay(a);
    TestTrue(TEXT("Night 3: the dock opens"), c.day == 3 && storyWorld(w, "dock"));

    a.workshop.cycle.day = 9;
    TestEqual(TEXT("Days past the table repeat its last row"), dayPlan(w).orders, w.data.days.back().orders);
    a.workshop.cycle.day = 3;
    std::vector<int> sorted = w.story.fired;
    std::sort(sorted.begin(), sorted.end());
    TestTrue(TEXT("Each beat fires once"), std::adjacent_find(sorted.begin(), sorted.end()) == sorted.end());
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOrderNo1Playthrough,"RoboCell.Core.Game.Playthrough",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FOrderNo1Playthrough::RunTest(const FString&) {
    // The scripted player plays nights 1-3 through claw inputs only, buying upgrades as soon as it can.
    auto play = [](App& a, int budget, int* firstCoin, int* firstBuy, int* vjawsDay, int* ballsOnNightOne,
                   int* ballsFirstOnNightTwo, Receipt* receipts, float* travel, int* eveningStep) {
        Pilot pilot;
        int steps = 0;
        float travelAtStart = 0;
        for (; steps < budget; ++steps) {
            const auto& w = a.workshop;
            if (w.cycle.day == 3 && w.cycle.phase == DayPhase::Evening) break;
            const int coins = w.coins, day = w.cycle.day;
            const bool pads = w.owned[0], vjaws = w.owned[1];
            const DayPhase phase = w.cycle.phase;
            applyPilot(a, pilotStep(a, pilot));
            updateSimulation(a, 1.f / 60);
            if (!firstCoin) continue;
            if (*firstCoin < 0 && w.coins > coins) *firstCoin = steps;
            if (*firstBuy < 0 && w.owned[0] && !pads) *firstBuy = steps;
            if (!vjaws && w.owned[1]) *vjawsDay = w.cycle.day;
            if (w.cycle.day == 1) *ballsOnNightOne += w.order.need[int(ToyKind::Ball)];
            if (w.cycle.day == 2 && day == 1) *ballsFirstOnNightTwo = w.order.need[int(ToyKind::Ball)];
            if (phase == DayPhase::Shift && w.cycle.phase == DayPhase::Evening) {
                receipts[w.cycle.day - 1] = w.cycle.today;
                travel[w.cycle.day - 1] = a.claw.travel - travelAtStart;
                travelAtStart = a.claw.travel;
                eveningStep[w.cycle.day - 1] = steps;
            }
        }
        return steps;
    };
    App a;
    resetWorld(a);
    startWorkshop(a);
    int firstCoin = -1, firstBuy = -1, vjawsDay = 0, ballsOnNightOne = 0, ballsFirstOnNightTwo = -1, evening[3]{};
    Receipt receipts[3];
    float travel[3]{};
    const int steps = play(a, 60 * 60 * 40, &firstCoin, &firstBuy, &vjawsDay, &ballsOnNightOne, &ballsFirstOnNightTwo, receipts, travel, evening);
    const auto& w = a.workshop;
    for (int d = 0; d < 3; ++d)
        AddInfo(FString::Printf(TEXT("Night %d: %d orders, %d stars, earned %d, electricity %d (travel %.0f units), evening at %.1f s"),
            d + 1, receipts[d].orders, receipts[d].stars, receipts[d].earned, receipts[d].electricity, travel[d], evening[d] / 60.f));
    AddInfo(FString::Printf(TEXT("Pilot: %d orders in %.1f s, coins %d, grips %d, slips %d, drops %d, first coin %.1f s, pads at %.1f s, V-jaws on night %d"),
        w.ordersDone, steps / 60.f, w.coins, w.grips, w.slips, w.drops, firstCoin / 60.f, firstBuy / 60.f, vjawsDay));
    if (!(w.cycle.day == 3 && w.cycle.phase == DayPhase::Evening)) {
        Pilot probe;
        const PilotCommand next = pilotStep(a, probe);
        const Vec3 t = a.claw.target, tip = a.pose.tip;
        const Part* toy = probe.toy >= 0 ? &a.parts[probe.toy] : nullptr;
        AddInfo(FString::Printf(TEXT("Stuck: night %d phase %d order %d need %d/%d/%d/%d have %d/%d/%d/%d; target (%.3f %.3f %.3f) tip y %.3f vel %.3f; toy %d kind %d at (%.3f %.3f) state %d; move (%.2f %.2f %.2f) roll %d grip %d; halted %d colliding %d msg '%s'"),
            w.cycle.day, int(w.cycle.phase), w.order.number, w.order.need[0], w.order.need[1], w.order.need[2], w.order.need[3], w.order.have[0], w.order.have[1], w.order.have[2], w.order.have[3],
            t.x, t.y, t.z, tip.y, a.claw.velocity.length(), probe.toy, toy ? toy->kind : -1, toy ? toy->pos.x : 0.f, toy ? toy->pos.z : 0.f, toy ? toy->state : -1,
            next.move.x, next.move.y, next.move.z, next.roll, next.grip, a.arm.halted, a.arm.colliding, UTF8_TO_TCHAR(a.message.c_str())));
    }
    const GameData data = defaultGameData();
    TestTrue(TEXT("The pilot reaches the end of night 3"), w.cycle.day == 3 && w.cycle.phase == DayPhase::Evening);
    int total = 0, billed = 0;
    for (int d = 0; d < 3; ++d) {
        TestEqual(TEXT("Each night packs its planned orders"), receipts[d].orders, data.days[d].orders);
        TestTrue(TEXT("Each bill is within its cap"), receipts[d].electricity >= 0 &&
            receipts[d].electricity <= int(std::floor(float(receipts[d].earned) * data.electricityShare)));
        total += data.days[d].orders;
        billed += receipts[d].electricity;
    }
    TestEqual(TEXT("Every planned order was packed"), w.ordersDone, total);
    TestTrue(TEXT("The electricity line shows up on the receipts"), billed > 0);
    TestTrue(TEXT("First coins within a minute (docs/12 §11)"), firstCoin >= 0 && firstCoin < 60 * 60);
    TestTrue(TEXT("First upgrade within four minutes (docs/12 §11)"), firstBuy >= 0 && firstBuy < 60 * 60 * 4);
    TestEqual(TEXT("No balls are ordered on night 1"), ballsOnNightOne, 0);
    TestTrue(TEXT("Balls arrive in night 2's first order"), ballsFirstOnNightTwo >= 1);
    TestEqual(TEXT("V-jaws are bought on night 2, when they come in stock (docs/12 §10)"), vjawsDay, 2);
    TestEqual(TEXT("The arm never collided"), a.collisionCount, 0);
    TestTrue(TEXT("Careful play does not drop toys"), w.drops == 0);
    const char* expected[] = {"listing", "note_lamp", "note_first_coin", "page_grips", "note_balls", "note_tea",
                              "page_round", "note_truck", "page_rhythm"};
    TestEqual(TEXT("Every Act I beat for nights 1-3 fired"), int(w.story.fired.size()), int(UE_ARRAY_COUNT(expected)));
    for (int i = 0; i < int(UE_ARRAY_COUNT(expected)) && i < int(w.story.fired.size()); ++i)
        TestEqual(TEXT("Beats fire in story order"), FString(UTF8_TO_TCHAR(w.data.beats[w.story.fired[i]].id.c_str())),
            FString(UTF8_TO_TCHAR(expected[i])));
    for (const Part& p : a.parts) TestTrue(TEXT("Every toy stays a toy"), p.kind >= 0 && p.kind < TOY_KINDS);

    App again;
    resetWorld(again);
    startWorkshop(again);
    play(again, steps, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
    TestEqual(TEXT("The same inputs give the same factory, bit for bit"), stateHash(again), stateHash(a));
    return !HasAnyErrors();
}
#endif
