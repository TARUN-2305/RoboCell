#include "RoboCellSimSubsystem.h"
#include <algorithm>
#include "TeachProgram.h"
#include "Misc/Paths.h"

void URoboCellSimSubsystem::Initialize(FSubsystemCollectionBase& Collection) {
    Super::Initialize(Collection);
    RoboCell::resetWorld(WorldState);
}
TStatId URoboCellSimSubsystem::GetStatId() const {
    RETURN_QUICK_DECLARE_CYCLE_STAT(URoboCellSimSubsystem,STATGROUP_Tickables);
}
void URoboCellSimSubsystem::Tick(float Dt) {
    if (FrozenForCapture || !GetWorld()->IsGameWorld()) return;
    Remainder+=Dt;
    const int Steps=int(Remainder*60);
    Remainder-=Steps/60.0;
    Advance(Steps);
}
void URoboCellSimSubsystem::Advance(int Steps) {
    for (int I=0; I<Steps; ++I) {
        for (const auto& Cmd:Commands) Apply(Cmd);
        Commands.Reset();
        RoboCell::updateSimulation(WorldState,1.f/60);
    }
}
void URoboCellSimSubsystem::Apply(const FCellCommand& Cmd) {
    using namespace RoboCell;
    auto& S=WorldState;
    auto& A=S.arm;
    switch(Cmd.Action) {
    case ECellAction::Bounds: S.set.bounds=!S.set.bounds; break;
    case ECellAction::Axes: S.set.axes=!S.set.axes; break;
    case ECellAction::ManualHitDemo:
        // Replay the original capture's sequence through the collision gate.
        for (int I=0; I<200; ++I) {
            float Angles[J_COUNT];
            std::copy_n(A.theta,J_COUNT,Angles);
            if (Angles[J_BASE]>-66) Angles[J_BASE]-=3;
            else if (Angles[J_WRIST]<35) Angles[J_WRIST]+=5;
            else { Angles[J_SHOULDER]-=1; Angles[J_WRIST]+=1; }
            if (!tryApplyAngles(S,Angles)) break;
        }
        break;
    case ECellAction::Save:
        S.showMessage(SaveWaypoints(FPaths::ProjectSavedDir()/TEXT("Programs/Classic.json"),S.teach)?"Program saved":"Could not save program");
        break;
    case ECellAction::Load:
        S.showMessage(LoadWaypoints(FPaths::ProjectSavedDir()/TEXT("Programs/Classic.json"),S.teach)?"Program loaded":"Cannot read program");
        break;
    case ECellAction::Line: S.set.lineAlgo=1-S.set.lineAlgo; break;
    case ECellAction::Clip: S.set.clipAlgo=1-S.set.clipAlgo; break;
    case ECellAction::MapZoom: S.mmHalf=FMath::Clamp(S.mmHalf*(Cmd.Value>0?1.f/1.15f:1.15f),1.5f,30.f); break;
    case ECellAction::MapPan: S.mmCx+=Cmd.Target.x*S.mmHalf*.1f; S.mmCz+=Cmd.Target.z*S.mmHalf*.1f; break;
    case ECellAction::OperatorMove:
        S.op.patrol=false;
        S.op.pos+=Cmd.Target;
        break;
    case ECellAction::Patrol: S.op.patrol=!S.op.patrol; break;
    case ECellAction::Zone: S.set.safetyEnabled=!S.set.safetyEnabled; break;
    case ECellAction::Record:
        S.teach.waypoints.emplace_back(A.theta,A.theta+J_COUNT);
        S.showMessage("Waypoint recorded");
        break;
    case ECellAction::Playback:
        if (S.teach.waypoints.empty()) { S.showMessage("Record a waypoint first"); break; }
        S.fsm.running=false;
        A.mode=MODE_MANUAL;
        S.teach.playing=true;
        S.teach.index=0;
        break;
    case ECellAction::Clear:
        S.teach.waypoints.clear(); S.teach.playing=false;
        S.showMessage("Waypoints cleared");
        break;
    case ECellAction::Reset: resetWorld(S); break;
    case ECellAction::Mode:
        A.mode=(A.mode+1)%MODE_COUNT;
        S.teach.playing=false;
        if (A.mode==MODE_AUTO) behaviourStart(S);
        else S.fsm.running=false;
        break;
    case ECellAction::Auto:
        if (S.fsm.running) behaviourStop(S); else behaviourStart(S);
        break;
    case ECellAction::Select: A.selectedJoint=(Cmd.Value+J_COUNT)%J_COUNT; break;
    case ECellAction::Elbow: A.elbowUp=!A.elbowUp; break;
    case ECellAction::Target:
        if (A.mode==MODE_IK) commandIK(S,Cmd.Target);
        break;
    case ECellAction::Step:
    case ECellAction::Grip:
        if (A.mode!=MODE_MANUAL) {
            A.mode=MODE_MANUAL;
            A.moving=S.fsm.running=S.teach.playing=false;
        }
        if (A.halted) break;
        if (Cmd.Action==ECellAction::Grip) { toggleManualGripper(S); break; }
        float Angles[J_COUNT];
        std::copy_n(A.theta,J_COUNT,Angles);
        Angles[A.selectedJoint]+=Cmd.Value*(A.selectedJoint==J_GRIPPER ? .05f : 2.f);
        tryApplyAngles(S,Angles);
        break;
    }
}
