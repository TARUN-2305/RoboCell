#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/Simulation.h"
#include "RoboCell/game/Pilot.h"

// Order No. 1 (docs/12): grip model, workshop rules and a scripted playthrough of the grab prototype.
namespace {
using namespace RoboCell;
GripInput Grab(ToyKind toy, ToolKind tool, float offset = 0, float yaw = 0, int pads = 0) {
    GripInput in;
    in.toy = toy; in.tool = tool; in.offset = offset; in.yawError = yaw; in.padLevel = pads;
    return in;
}
// Runs the pilot until `orders` orders are packed or the step budget runs out; returns steps used.
int Play(App& a, int orders, int budget, int* firstCoinStep = nullptr, int* firstBuyStep = nullptr) {
    Pilot pilot;
    for (int step = 0; step < budget; ++step) {
        if (a.workshop.ordersDone >= orders) return step;
        const int coins = a.workshop.coins;
        const bool owned = a.workshop.owned[0];
        applyPilot(a, pilotStep(a, pilot));
        updateSimulation(a, 1.f / 60);
        if (firstCoinStep && *firstCoinStep < 0 && a.workshop.coins > coins) *firstCoinStep = step;
        if (firstBuyStep && *firstBuyStep < 0 && a.workshop.owned[0] && !owned) *firstBuyStep = step;
    }
    return budget;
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
        guarded.op.pos = {0, FLOOR_Y, 0};
        const Vec3 before = guarded.claw.target;
        setClawInput(guarded, {1, 0, 0}, 0, false);
        for (int i = 0; i < 30; ++i) updateSimulation(guarded, 1.f / 60);
        TestTrue(TEXT("Someone inside the zone halts the claw"), guarded.arm.halted && (guarded.claw.target - before).length() < 1e-4f);
    }
    TestEqual(TEXT("Hopper holds the configured toy count"), int(a.parts.size()), w.hopperToys);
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
    TestTrue(TEXT("Pads owned, level 1, coins spent"), w.owned[0] && w.padLevel == 1 && w.coins == 30 - w.upgrades[0].cost);
    TestFalse(TEXT("Cannot buy pads twice"), buyUpgrade(a, Upgrade::RubberPads));
    TestFalse(TEXT("Cannot switch to a tool you do not own"), cycleTool(a));
    TestTrue(TEXT("Buy V-jaws switches to them"), buyUpgrade(a, Upgrade::VJaws) && w.tool == ToolKind::VJaws);
    TestTrue(TEXT("Tool cycles back to jaws"), cycleTool(a) && w.tool == ToolKind::Jaws);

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
    TestTrue(TEXT("Balls unlock with order #2 and appear in it"), w.order.need[int(ToyKind::Ball)] >= 1);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOrderNo1Playthrough,"RoboCell.Core.Game.Playthrough",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FOrderNo1Playthrough::RunTest(const FString&) {
    App a;
    resetWorld(a);
    startWorkshop(a);
    int firstCoin = -1, firstBuy = -1;
    const int steps = Play(a, 6, 60 * 60 * 8, &firstCoin, &firstBuy);
    const auto& w = a.workshop;
    AddInfo(FString::Printf(TEXT("Pilot: %d orders in %.1f s, coins %d, grips %d, slips %d, drops %d, first coin %.1f s, pads at %.1f s"),
        w.ordersDone, steps / 60.f, w.coins, w.grips, w.slips, w.drops, firstCoin / 60.f, firstBuy / 60.f));
    if (w.ordersDone < 6) {
        Pilot probe;
        const PilotCommand next = pilotStep(a, probe);
        const Vec3 t = a.claw.target, tip = a.pose.tip;
        const Part* toy = probe.toy >= 0 ? &a.parts[probe.toy] : nullptr;
        AddInfo(FString::Printf(TEXT("Stuck: order %d need %d/%d/%d/%d have %d/%d/%d/%d; target (%.3f %.3f %.3f) tip y %.3f vel %.3f; toy %d kind %d at (%.3f %.3f) state %d; move (%.2f %.2f %.2f) roll %d grip %d; halted %d colliding %d msg '%s'"),
            w.order.number, w.order.need[0], w.order.need[1], w.order.need[2], w.order.need[3], w.order.have[0], w.order.have[1], w.order.have[2], w.order.have[3],
            t.x, t.y, t.z, tip.y, a.claw.velocity.length(), probe.toy, toy ? toy->kind : -1, toy ? toy->pos.x : 0.f, toy ? toy->pos.z : 0.f, toy ? toy->state : -1,
            next.move.x, next.move.y, next.move.z, next.roll, next.grip, a.arm.halted, a.arm.colliding, UTF8_TO_TCHAR(a.message.c_str())));
    }
    TestTrue(TEXT("The pilot packs six orders"), w.ordersDone >= 6);
    TestTrue(TEXT("All four toy kinds were unlocked"), w.ordersDone >= TOY_KINDS - 1);
    TestTrue(TEXT("First coins within a minute (docs/12 §11)"), firstCoin >= 0 && firstCoin < 60 * 60);
    TestTrue(TEXT("First upgrade within four minutes (docs/12 §11)"), firstBuy >= 0 && firstBuy < 60 * 60 * 4);
    TestEqual(TEXT("The arm never collided"), a.collisionCount, 0);
    TestTrue(TEXT("Careful play does not drop toys"), w.drops == 0);
    for (const Part& p : a.parts) TestTrue(TEXT("Every toy stays a toy"), p.kind >= 0 && p.kind < TOY_KINDS);

    App again;
    resetWorld(again);
    startWorkshop(again);
    Play(again, 6, steps);
    TestEqual(TEXT("The same inputs give the same factory, bit for bit"), stateHash(again), stateHash(a));
    return !HasAnyErrors();
}
#endif
