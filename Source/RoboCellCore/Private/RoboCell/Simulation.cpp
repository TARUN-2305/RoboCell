// Simulation.cpp
#include "RoboCell/Simulation.h"
#include "RoboCell/arm/PoseDiagnostics.h"
#include <cmath>
#include <cstdio>

namespace RoboCell {


Vec3 partGraspPoint(const Part& p) { return p.pos + Vec3(0, PART_SIZE * 0.5f, 0); }

AABB binBox(const Bin& b) { return {b.pos + Vec3(0, 0.2f, 0), Vec3(0.42f, 0.2f, 0.42f)}; }

static float surfaceUnder(const Vec3& p) {
    bool overTable = std::fabs(p.x) <= TABLE_HALF && std::fabs(p.z) <= TABLE_HALF;
    return overTable ? 0.0f : FLOOR_Y;
}

bool armPoseCollides(const App& a, const float th[J_COUNT], bool hits[3], std::string* why) {
    hits[0] = hits[1] = hits[2] = false;
    ArmPose p = computeFK(a.arm, th);
    Capsule caps[3] = {{p.shoulder, p.elbow, 0.15f},
                       {p.elbow, p.wrist, 0.12f},
                       {p.wrist, p.tip, 0.09f}};
    const char* linkName[3] = {"upper arm", "forearm", "wrist/gripper"};
    char buf[160];
    bool any = false;

    auto report = [&](int link, const char* what) {
        hits[link] = true;
        if (!any && why) {
            std::snprintf(buf, sizeof(buf), "Collision: %s hits %s", linkName[link], what);
            *why = buf;
        }
        any = true;
    };

    if (a.selfCollision && capsulesIntersect(caps[0],caps[2])) {
        report(0,"the wrist/gripper");
        report(2,"the upper arm");
    }
    for (int l = 0; l < 3; ++l) {
        if (a.registryEnabled) {
            for (const auto& box:a.registeredBoxes)
                if (capsuleVsAABB(caps[l],box)) report(l,"a registered obstacle");
            for (const auto& obstacle:a.registeredCapsules)
                if (capsulesIntersect(caps[l],obstacle)) report(l,"a registered obstacle");
        }
        for (size_t i = 0; i < a.obstacles.size(); ++i)
            if (capsuleVsAABB(caps[l], a.obstacles[i])) report(l, "an obstacle pillar");
        for (size_t i = 0; i < a.bins.size(); ++i)
            if (capsuleVsAABB(caps[l], binBox(a.bins[i]))) report(l, "a bin");
        for (int n=0;n<a.traffic.workers;++n) {
            Operator worker; worker.pos=a.traffic.positions[n];
            if (capsuleVsAABB(caps[l],worker.box())) report(l,"a worker");
        }
        if (capsuleVsAABB(caps[l], a.op.box())) report(l, "the OPERATOR");
    }
    // Table / floor: joints may not go through the surface.
    if (p.elbow.y - 0.12f < surfaceUnder(p.elbow)) report(0, "the table");
    if (p.wrist.y - 0.10f < surfaceUnder(p.wrist)) report(1, "the table");
    // The fingertip may press into the table a little (virtual wall -> force bar).
    if (p.tip.y < surfaceUnder(p.tip) - a.force.maxPenetration) report(2, "the table (force limit)");
    return any;
}

bool tryApplyAngles(App& a, const float thIn[J_COUNT]) {
    float th[J_COUNT];
    for (int i = 0; i < J_COUNT; ++i) th[i] = thIn[i];
    if (a.arm.useConfiguredLimits) {
        const int joint=limitingJoint(a.arm,th);
        if (joint>=0) a.showMessage(std::string(JOINT_NAMES[joint])+" limit");
        for (int i=0;i<J_COUNT;++i) th[i]=clampf(th[i],a.arm.lower[i],a.arm.upper[i]);
    } else clampToLimits(th);
    bool hits[3];
    std::string why;
    if (a.sweptCollision ? sweptPoseCollides(a,th,hits,why) : armPoseCollides(a,th,hits,&why)) {
        for (int i = 0; i < 3; ++i) a.arm.linkHit[i] = hits[i];
        if (!a.arm.colliding) { a.collisionCount++; a.showMessage(why); }
        a.arm.colliding = true;
        a.playBeep();
        return false;
    }
    for (int i = 0; i < J_COUNT; ++i) a.arm.theta[i] = th[i];
    for (int i = 0; i < 3; ++i) a.arm.linkHit[i] = false;
    a.arm.colliding = false;
    a.pose = computeFK(a.arm);
    return true;
}

IKResult commandIK(App& a, const Vec3& target, bool quiet) {
    float sol[J_COUNT];
    float approach = -90;
    int rejected=-1;
    std::string collision;
    IKResult r = a.arm.autoElbow ? chooseElbow(a,target,sol,approach,rejected,collision) :
        solveIKFlexible(a.arm,target,a.arm.elbowUp,sol,&approach,&rejected);
    a.target = target;
    a.hasTarget = true;
    if (r != IK_OK) {
        if (!quiet && r==IK_COLLISION) a.showMessage(collision);
        else if (!quiet && a.arm.useConfiguredLimits && r==IK_JOINT_LIMIT && rejected>=0)
            a.showMessage(std::string(JOINT_NAMES[rejected])+" limit");
        else if (!quiet) a.showMessage(ikResultText(r));
        return r;
    }
    if (a.arm.useConfiguredLimits) {
        bool hits[3];
        std::string why;
        if (armPoseCollides(a,sol,hits,&why)) {
            if (!quiet) a.showMessage(why);
            return IK_COLLISION;
        }
    }
    armMoveTo(a.arm, sol);
    if (!quiet) {
        char buf[128];
        std::snprintf(buf, sizeof(buf), "IK solved: target (%.2f, %.2f, %.2f), approach %.0f deg",
                      target.x, target.y, target.z, approach);
        a.showMessage(buf, 2.0f);
    }
    return IK_OK;
}

int App::TrainingScore::total(const App& state) const {
    int sorted=0;
    for (const auto& part:state.parts) if (part.state==PART_BIN) ++sorted;
    int efficiency=0;
    if (state.energy.enabled && sorted==int(state.parts.size()) && sorted>0 && energyPar>0)
        efficiency=int(efficiencyMax*std::max(0.,1.-state.energy.total/energyPar));
    return (sorted-state.wrongBinCount)*correctPoints - state.wrongBinCount*wrongPenalty
        + bypassParts*bypassGain-incidents*incidentPenalty+efficiency;
}

void resetWorld(App& a) {
    // Parts: 3x3 grid on the +X side of the table, colours mixed (palette indices 0,1,2).
    a.feed.pending=a.feed.active=CellFault::None;
    a.energy.sampled=false; a.energy.total=0; a.energy.perAxis.fill(0);
    a.wrongBinCount=0; a.physicalLandings=0;
    a.shiftScore.incidents=a.shiftScore.bypassParts=0; a.shiftScore.bypassCredited=0;
    a.parts.clear();
    const int colours[9] = {0, 1, 2, 2, 0, 1, 1, 2, 0};
    int k = 0;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            Part p;
            p.massKg=a.partMassKg;
            p.pos = Vec3(2.0f + 0.6f * i, 0.0f, -1.0f + 1.0f * j);
            p.colorIndex = colours[k++];
            a.parts.push_back(p);
        }
    if (a.feed.enabled) prepareFeed(a);
    // Bins: one per colour, on the -Z side.
    a.bins.clear();
    a.bins.push_back({Vec3(0.3f, 0, -2.9f), 0});
    a.bins.push_back({Vec3(-1.4f, 0, -2.6f), 1});
    a.bins.push_back({Vec3(-2.6f, 0, -1.4f), 2});
    // Obstacles: two pillars on the +Z side.
    a.obstacles.clear();
    a.obstacles.push_back({Vec3(-2.0f, 0.7f, 2.0f), Vec3(0.35f, 0.7f, 0.35f)});
    a.obstacles.push_back({Vec3(1.2f, 0.55f, 2.9f), Vec3(0.3f, 0.55f, 0.3f)});
    // Operator outside the safety zone.
    a.op = Operator();
    // Arm
    for (int i = 0; i < J_COUNT; ++i) a.arm.theta[i] = HOME_POSE[i];
    a.arm.moving = false;
    a.arm.heldPart = -1;
    a.arm.colliding = false;
    for (bool& h : a.arm.linkHit) h = false;
    a.arm.halted = false;
    a.pose = computeFK(a.arm);
    a.fsm = Behaviour();
    a.teach.playing = false;
    a.hasTarget = false;
    a.force = ForceState();
    a.safetyRadius = a.arm.L1 + a.arm.L2 + 0.3f;
}

void updateSimulation(App& a, float dt) {
    if (a.messageTime > 0) a.messageTime -= dt;
    if (a.beepCooldown > 0) a.beepCooldown -= dt;

    // ---- operator patrol behaviour: walks a line that cuts into the safety zone
    if (a.op.patrol) {
        const Vec3 P0(5.5f, FLOOR_Y, -4.5f), P1(2.8f, FLOOR_Y, 4.5f);
        a.op.patrolT += a.op.dir * dt * 0.07f;
        if (a.op.patrolT > 1) { a.op.patrolT = 1; a.op.dir = -1; }
        if (a.op.patrolT < 0) { a.op.patrolT = 0; a.op.dir = 1; }
        a.op.pos = lerp(P0, P1, a.op.patrolT);
    }

    a.traffic.advance(dt);
    // ---- safety zone
    a.zoneBreached = circleXZvsAABB(0, 0, a.safetyRadius, a.op.box());
    bool halt = a.set.safetyEnabled && a.zoneBreached;
    const bool enhanced=a.traffic.workers>0 || a.guards.twoTier || a.guards.interlocks || a.guards.logging ||
        a.guards.bypass || a.guards.emergency!=StopStage::Ready;
    if (enhanced) {
        bool curtain=aabbVsAABB(a.op.box(),a.curtainVolume);
        float distance=zoneDistance(a.op.box());
        for (int i=0;i<a.traffic.workers;++i) {
            Operator worker;
            worker.pos=a.traffic.positions[i];
            distance=std::min(distance,zoneDistance(worker.box()));
            curtain|=aabbVsAABB(worker.box(),a.curtainVolume);
        }
        const bool priorIncident=a.guards.bypassIncident;
        a.guards.update(distance,a.safetyRadius,a.set.safetyEnabled,curtain);
        if (!priorIncident && a.guards.bypassIncident) ++a.shiftScore.incidents;
        a.zoneBreached=a.guards.breach;
        halt=a.guards.stop;
    }
    if (enhanced && halt && !a.arm.halted) { a.showMessage("Workcell safety stop"); a.playBeep(); }
    else if (halt && !a.arm.halted) { a.showMessage("SAFETY STOP: operator inside the safety zone"); a.playBeep(); }
    if (!halt && a.arm.halted) a.showMessage("Safety zone clear - resuming", 2.0f);
    a.arm.halted = halt;
    if (a.claw.enabled) clawStep(a, dt);   // Order No. 1 claw mode drives the joints directly through IK
    if (a.feed.enabled) {
        updateFault(a);
        if (a.feed.active==CellFault::None) advanceFeed(a,dt);
    }

    // ---- smooth motion, gated by collision detection
    if (!a.arm.halted && a.feed.active==CellFault::None && a.arm.moving) {
        float next[J_COUNT], newT;
        float step = enhanced ? dt*a.guards.speed : dt;
        if (a.teach.playing) step *= a.teach.speed;   // Classic speed is exactly 1
        if (armInterpolate(a.arm, step, next, newT)) {
            if (tryApplyAngles(a, next)) {
                a.arm.t = newT;
                if (a.arm.t >= a.arm.duration) a.arm.moving = false;
            } else {
                a.arm.moving = false;          // drop the step, stop
                behaviourOnCollision(a);
                a.teach.playing = false;
            }
        }
    }

    // ---- teach-mode playback
    if (a.teach.playing && !a.arm.moving && !a.arm.halted) {
        const bool step = a.teach.stepOnly;
        auto& puzzle=a.puzzle;
        if (puzzle.level && puzzle.awaitingArrival) {
            if (puzzle.reached<int(puzzle.targets.size()) &&
                std::abs(a.arm.theta[J_BASE]-puzzle.targets[puzzle.reached])<.01f) ++puzzle.reached;
            else puzzle.failed=true;
            puzzle.awaitingArrival=false;
        }
        if (const float* pose = a.teach.nextPose()) {
            armMoveTo(a.arm, pose);
            puzzle.awaitingArrival=puzzle.level!=0;
        } else if (puzzle.level) {
            puzzle.complete=!puzzle.failed && puzzle.reached==int(puzzle.targets.size());
            a.showMessage(puzzle.complete?"Program puzzle complete":"Route missed. Edit the program and retry.",5);
        }
        else a.showMessage(step ? "Waypoint reached" : "Teach playback finished", 2.0f);
    }

    // ---- behaviour FSM
    behaviourUpdate(a, dt);

    a.pose = computeFK(a.arm);

    a.energy.sample(a.arm,dt);
    // ---- contact force (fingertip against the table)
    float surf = (std::fabs(a.pose.tip.x) <= TABLE_HALF && std::fabs(a.pose.tip.z) <= TABLE_HALF) ? 0.0f : FLOOR_Y;
    updateForce(a.force, a.pose.tip.y, surf);

    // ---- parts
    for (size_t i = 0; i < a.parts.size(); ++i) {
        Part& p = a.parts[i];
        if (p.state == PART_HELD) {
            p.pos = a.pose.tip + p.holdOffset;
        } else if (p.state == PART_FALLING && !a.physicalDrops) {
            p.vy -= 9.8f * dt;
            p.pos.y += p.vy * dt;
            if (p.pos.y <= p.landY) { p.pos.y = p.landY; p.vy = 0; p.state = p.slipped?PART_TABLE:PART_BIN; }
        }
    }
    if (a.workshop.enabled) workshopStep(a, dt);
    for (size_t i=0;i<a.parts.size() && i<32;++i) {
        if (a.parts[i].state!=PART_BIN) continue;
        const unsigned bit=1u<<i;
        if (!(a.shiftScore.bypassCredited&bit) && a.guards.bypass && !a.guards.bypassIncident) ++a.shiftScore.bypassParts;
        a.shiftScore.bypassCredited|=bit;
    }
    a.telemetry.sample(a, dt);
}

void toggleManualGripper(App& g) {
    bool closing = g.arm.theta[J_GRIPPER] > 0.5f;
    float goal[J_COUNT];
    for (int i = 0; i < J_COUNT; ++i) goal[i] = g.arm.theta[i];
    goal[J_GRIPPER] = closing ? 0.15f : 1.0f;
    if (g.arm.useConfiguredLimits) goal[J_GRIPPER]=clampf(goal[J_GRIPPER],g.arm.lower[J_GRIPPER],g.arm.upper[J_GRIPPER]);
    for (int i = 0; i < J_COUNT; ++i) g.arm.theta[i] = goal[i];   // instant in manual mode

    if (closing && g.arm.heldPart < 0) {
        int best = -1;
        float bestD = 0.3f;
        for (size_t i = 0; i < g.parts.size(); ++i) {
            if (g.parts[i].state == PART_ON_BELT || g.parts[i].state == PART_QUEUED) continue;
            if (g.parts[i].state == PART_HELD || g.parts[i].state == PART_FALLING) continue;
            if (g.physicalDrops && !graspAligned(g,g.parts[i])) continue;
            float d = (partGraspPoint(g.parts[i]) - g.pose.tip).length();
            if (d < bestD) { bestD = d; best = (int)i; }
        }
        if (best >= 0) {
            Part& p = g.parts[best];
            if (p.state == PART_BIN) {
                for (Bin& b : g.bins) if ((Vec3(b.pos.x, 0, b.pos.z) - Vec3(p.pos.x, 0, p.pos.z)).length() < 0.6f && b.count > 0) b.count--;
            }
            p.state = PART_HELD;
            p.holdOffset = p.pos - g.pose.tip;
            g.arm.heldPart = best;
            g.showMessage("Part grasped", 1.5f);
        }
    } else if (!closing && g.arm.heldPart >= 0) {
        Part& p = g.parts[g.arm.heldPart];
        p.state = PART_FALLING;
        p.vy = 0;
        p.landY = (std::fabs(p.pos.x) <= TABLE_HALF && std::fabs(p.pos.z) <= TABLE_HALF) ? 0.0f : FLOOR_Y;
        if (!g.physicalDrops) for (Bin& b : g.bins) {
            if (std::fabs(p.pos.x - b.pos.x) < 0.42f && std::fabs(p.pos.z - b.pos.z) < 0.42f) {
                p.landY = b.pos.y + 0.02f + (b.count / 4) * PART_SIZE;
                b.count++;
                g.showMessage(b.colorIndex == p.colorIndex ? "Dropped in the correct bin" : "Dropped in the WRONG bin", 2.0f);
                break;
            }
        }
        g.arm.heldPart = -1;
    }
    g.pose = computeFK(g.arm);
}


} // namespace RoboCell
