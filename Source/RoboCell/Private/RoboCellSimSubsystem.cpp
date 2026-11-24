#include "RoboCellSimSubsystem.h"
#include <algorithm>
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "TeachProgram.h"
#include "ArmConfigAsset.h"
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
void URoboCellSimSubsystem::RefreshObstacles() {
    auto& S=WorldState;
    S.registeredBoxes.clear();
    S.registeredCapsules.clear();
    for (TActorIterator<AActor> It(GetWorld());It;++It) {
        if (!It->ActorHasTag(TEXT("RoboCell.Obstacle"))) continue;
        TInlineComponentArray<UPrimitiveComponent*> Shapes;
        It->GetComponents(Shapes);
        for (auto* Shape:Shapes) {
            if (!Shape->IsRegistered() || Shape->GetCollisionEnabled()==ECollisionEnabled::NoCollision) continue;
            if (auto* Capsule=Cast<UCapsuleComponent>(Shape)) {
                const FVector Offset=Capsule->GetUpVector()*Capsule->GetScaledCapsuleHalfHeight_WithoutHemisphere();
                const FVector Center=Capsule->GetComponentLocation();
                S.registeredCapsules.push_back({CorePosition(Center-Offset),CorePosition(Center+Offset),
                    CorePosition(FVector(0,0,Capsule->GetScaledCapsuleRadius())).y});
            } else {
                const auto Center=CorePosition(Shape->Bounds.Origin);
                const auto Extent=CorePosition(Shape->Bounds.BoxExtent);
                S.registeredBoxes.push_back({Center,{std::abs(Extent.x),std::abs(Extent.y),std::abs(Extent.z)}});
            }
        }
    }
}
void URoboCellSimSubsystem::Advance(int Steps) {
    if (Steps>0 && WorldState.registryEnabled) RefreshObstacles();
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
    case ECellAction::Traffic:
        S.traffic.workers=(S.traffic.workers+1)%4;
        S.traffic.elapsed=0;
        S.traffic.pace=1.f+.1f*S.traffic.workers;
        break;
    case ECellAction::TwoTier: S.guards.twoTier=!S.guards.twoTier; break;
    case ECellAction::Interlocks: S.guards.interlocks=!S.guards.interlocks; break;
    case ECellAction::Emergency: S.guards.pressEmergency(); S.showMessage("E-stop latched"); break;
    case ECellAction::ReleaseStop: S.showMessage(S.guards.release()?"Released. Acknowledge on panel":"Clear the guarded area before release"); break;
    case ECellAction::Acknowledge: S.showMessage(S.guards.acknowledge()?"Acknowledged. Press resume":"Release the stop in a clear cell"); break;
    case ECellAction::Resume: S.showMessage(S.guards.resume()?"Restart authorised":"Clear the area, release and acknowledge"); break;
    case ECellAction::Door: S.guards.setDoor(!S.guards.doorOpen); break;
    case ECellAction::LogEvents: S.guards.logging=!S.guards.logging; break;
    case ECellAction::Bypass: S.guards.setBypass(!S.guards.bypass); break;
    case ECellAction::Swept: S.sweptCollision=!S.sweptCollision; break;
    case ECellAction::Self: S.selfCollision=!S.selfCollision; break;
    case ECellAction::Registry:
        S.registryEnabled=!S.registryEnabled;
        if (S.registryEnabled) RefreshObstacles();
        break;
    case ECellAction::PoseWarnings: A.warnNearLimits=!A.warnNearLimits; break;
    case ECellAction::AutoElbow: A.autoElbow=!A.autoElbow; break;
    case ECellAction::Profile: {
        if (A.moving) { S.showMessage("Finish the move before changing profiles"); break; }
        if (!A.boundedMotion) {
            A.profile=MotionProfile::Trapezoidal;
            A.boundedMotion=true;
        } else if (A.profile==MotionProfile::Trapezoidal) A.profile=MotionProfile::SCurve;
        else if (A.profile==MotionProfile::SCurve) A.profile=MotionProfile::Smoothstep;
        else { A.boundedMotion=false; A.speedOverride=1; }
        break;
    }
    case ECellAction::Speed:
        if (A.boundedMotion) A.speedOverride=FMath::Clamp(Cmd.Value,10,100)/100.f;
        else S.showMessage("Select a bounded profile to adjust speed");
        break;
    case ECellAction::ConfiguredLimits:
        if (A.moving || S.fsm.running || S.teach.playing) {
            S.showMessage("Finish the move before changing limits");
        } else if (A.useConfiguredLimits) {
            A.useConfiguredLimits=false;
            S.showMessage("Classic joint limits");
        } else {
            const auto* Config=LoadObject<UArmConfigAsset>(nullptr,TEXT("/Game/RoboCell/Data/DA_ArmConfig.DA_ArmConfig"));
            S.showMessage(Config && Config->Apply(A) ? "Enhanced joint limits" : "Invalid limits for current pose");
        }
        break;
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
    case ECellAction::Elbow: A.autoElbow=false; A.elbowUp=!A.elbowUp; break;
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
