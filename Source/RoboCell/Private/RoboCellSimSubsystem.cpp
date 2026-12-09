#include "RoboCellSimSubsystem.h"
#include "RoboCell/game/Save.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include <algorithm>
#include "EngineUtils.h"
#include "NavigationSystem.h"
#include "Components/CapsuleComponent.h"
#include "TeachProgram.h"
#include "ArmConfigAsset.h"
#include "GameDataAssets.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/DateTime.h"
#include "RoboCellReplaySubsystem.h"

void URoboCellSimSubsystem::Initialize(FSubsystemCollectionBase& Collection) {
    Super::Initialize(Collection);
    ConfigureState();
}
void URoboCellSimSubsystem::ConfigureState() {
    auto& Score=WorldState.shiftScore;
    Score.correctPoints=CorrectPartPoints; Score.wrongPenalty=WrongBinPenalty;
    Score.bypassGain=ProductiveBypassBonus; Score.incidentPenalty=BypassIncidentPenalty;
    Score.efficiencyMax=MaxEfficiencyBonus; Score.energyPar=EnergyPar;
    WorldState.partMassKg=FMath::Max(.001f,PartMassKg);
    WorldState.graspRadius=FMath::Max(0.f,GraspRadius);
    WorldState.graspHeight=FMath::Max(0.f,GraspHeight);
    WorldState.graspHalfAngle=FMath::Clamp(GraspHalfAngle,0.f,89.f);
    WorldState.graspAngleTolerance=FMath::Clamp(GraspAngleTolerance,0.f,180.f);
    WorldState.energy.gain=FMath::Max(0.f,EnergyGain);
    WorldState.feed.seed=uint32(FeedSeed);
    WorldState.feed.beltSpeed=FMath::Max(.01f,BeltSpeed);
    WorldState.feed.scanSeconds=FMath::Max(0.f,ScanSeconds);
    WorldState.telemetry.capacity=size_t(FMath::Clamp(TelemetryCapacity,60,60*60*10));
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
    AutoSave();
}
void URoboCellSimSubsystem::Deinitialize() {
    if (!SaveTo.IsEmpty() && WorldState.workshop.enabled) WriteSave(SaveTo);   // quitting keeps the night as it stands
    Super::Deinitialize();
}
FString URoboCellSimSubsystem::SaveFile(const FString& Slot) {
    return FPaths::ProjectSavedDir()/TEXT("SaveGames")/(Slot+TEXT(".json"));
}
void URoboCellSimSubsystem::EnableSaves(const FString& Path) {
    SaveTo=Path;
    SavedSignature.Reset();
    AutoSave();
}
void URoboCellSimSubsystem::AutoSave() {
    const auto& W=WorldState.workshop;
    if (SaveTo.IsEmpty() || !W.enabled) return;
    // What a keeper would mind losing: the night and its phase, boxes, coins, upgrades, the tool, the post, the notes, the
    // dock, and the clock in half hours.
    int Owned=0;
    for (int U=0;U<int(RoboCell::Upgrade::Count);++U) Owned|=int(W.owned[U])<<U;
    const FString Signature=FString::Printf(TEXT("%d.%d.%d.%d.%d.%d.%d.%d.%d.%d.%d.%d.%d.%d"),W.cycle.day,int(W.cycle.phase),
        W.ordersDone,W.coins,Owned,W.padLevel,int(W.tool),W.post.unread(),int(W.post.arrived)+2*int(W.post.loaded),
        int(W.story.fired.size()),W.dockBoxes,W.shipped,int(W.cycle.minutes/30),W.resumes)+
        FString::Printf(TEXT(".%u.%s.%s"),W.pendant.serial,UTF8_TO_TCHAR(W.keeperName.c_str()),UTF8_TO_TCHAR(W.armName.c_str()));
    if (Signature==SavedSignature) return;
    if (WriteSave(SaveTo)) SavedSignature=Signature;
}
bool URoboCellSimSubsystem::WriteSave(const FString& Path) const {
    const FString Text=UTF8_TO_TCHAR(RoboCell::saveGame(WorldState).c_str());
    const FString Temp=Path+TEXT(".tmp");
    IFileManager& Files=IFileManager::Get();
    if (!FFileHelper::SaveStringToFile(Text,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) {
        UE_LOG(LogTemp,Warning,TEXT("Could not write the save %s"),*Temp);
        return false;
    }
    if (Files.FileExists(*Path)) Files.Copy(*(Path+TEXT(".bak")),*Path);
    if (!Files.Move(*Path,*Temp,true,true)) {
        UE_LOG(LogTemp,Warning,TEXT("Could not move the save into %s"),*Path);
        return false;
    }
    return true;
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
    auto* Replay=GetWorld()->GetSubsystem<URoboCellReplaySubsystem>();
    for (int I=0; I<Steps; ++I) {
        if (Replay && Replay->Mode()==URoboCellReplaySubsystem::EMode::Playing) {
            if (!Commands.IsEmpty()) WorldState.showMessage("Replay running: input ignored");
            Commands.Reset();
            Replay->FeedStep(*this);
        } else {
            // Apply may queue nothing; iterate a copy so a command can never invalidate the loop.
            TArray<FCellCommand> Pending=MoveTemp(Commands);
            Commands.Reset();
            for (const auto& Cmd:Pending) {
                Apply(Cmd);
                if (Replay) Replay->NoteCommand(*this,Cmd);
            }
        }
        RoboCell::updateSimulation(WorldState,1.f/60);
        ++StepCount;
        if (Replay) Replay->AfterStep(*this);
    }
}
void URoboCellSimSubsystem::ObserveDrop(int Index,RoboCell::Vec3 Position,bool Settled) {
    auto* Replay=GetWorld()->GetSubsystem<URoboCellReplaySubsystem>();
    if (Replay && Replay->Mode()==URoboCellReplaySubsystem::EMode::Playing) return;  // recorded drops drive the replay
    RoboCell::observeDrop(WorldState,Index,Position,Settled);
    if (Replay) Replay->NoteDrop(*this,Index,Position,Settled);
}
void URoboCellSimSubsystem::RestoreState(const RoboCell::App& Snapshot) {
    WorldState=Snapshot;
    Commands.Reset();
}
void URoboCellSimSubsystem::ApplyRecordedCommand(const FCellCommand& Cmd) {
    TGuardValue<bool> Guard(bReplaying,true);
    Apply(Cmd);
}
void URoboCellSimSubsystem::ApplyRecordedDrop(int Index,RoboCell::Vec3 Position,bool Settled) {
    RoboCell::observeDrop(WorldState,Index,Position,Settled);
}
void URoboCellSimSubsystem::Apply(const FCellCommand& Cmd) {
    using namespace RoboCell;
    auto& S=WorldState;
    auto& A=S.arm;
    // Claw mode owns the joints: actions that would start other motion or rebuild the cell are refused.
    if (S.claw.enabled) switch (Cmd.Action) {
    case ECellAction::Auto: case ECellAction::Mode: case ECellAction::Grip: case ECellAction::Target:
    case ECellAction::Step: case ECellAction::Reset: case ECellAction::Preset: case ECellAction::Puzzle:
    case ECellAction::Conveyor: case ECellAction::PhysicalDrops: case ECellAction::Playback: case ECellAction::Record:
        S.showMessage("Not available in claw mode"); return;
    default: break;
    }
    if (ApplyPuzzle(Cmd)) return;
    const FString ProgramFile=FPaths::ProjectSavedDir()/TEXT("Programs")/(FString(UTF8_TO_TCHAR(S.teach.name.c_str()))+TEXT(".json"));
    switch(Cmd.Action) {
    // Order No. 1 grab prototype (docs/12). Claw input: Target = (x, vertical, z) stick; Value bits 0-1 roll+1, bit 2 gentle.
    case ECellAction::Workshop:
        if (!S.workshop.enabled) {
            // Gate 07: the game runs on the DataAssets; Core defaults only if they are missing or broken.
            OrderNo1Data=LoadObject<UOrderNo1Data>(nullptr,UOrderNo1Data::Path);
            RoboCell::GameData Data;
            FString Error=TEXT("not found (run Tools/smoke.ps1)");
            if (OrderNo1Data && OrderNo1Data->Build(Data,Error)) configureGame(S,Data);
            else {
                UE_LOG(LogTemp,Warning,TEXT("DA_OrderNo1 %s: using Core defaults"),*Error);
                OrderNo1Data=nullptr;
            }
            startWorkshop(S);
        }
        break;
    // Morning: start the shift (once the mail is read). Evening: start the next day.
    case ECellAction::NextPhase:
        if (S.workshop.cycle.phase==DayPhase::Morning) startShift(S);
        else if (S.workshop.cycle.phase==DayPhase::Evening) nextDay(S);
        break;
    case ECellAction::ReadMail: readLetter(S,Cmd.Value); break;   // the dock terminal (play-test 5, stage 3)
    case ECellAction::LoadProgress: {   // Gate 07: a save, carried in the command so a replay loads the same one
        std::string Error;
        if (!S.workshop.enabled || !RoboCell::loadGame(S,TCHAR_TO_UTF8(*Cmd.Text),&Error)) {
            UE_LOG(LogTemp,Warning,TEXT("The save could not be loaded: %s"),UTF8_TO_TCHAR(Error.c_str()));
            S.showMessage(("The save could not be read (" + Error + "). Starting a new game").c_str(),6);
        }
        break;
    }
    case ECellAction::Claw: setClawInput(S,Cmd.Target,(Cmd.Value&3)-1,(Cmd.Value&4)!=0); break;
    // The grip button while a program plays stops the program (the keeper always has the last word).
    case ECellAction::ClawGrip:
        if (S.workshop.pendant.playing) pendantStop(S,"You took the controls. The program stopped");
        else clawGrip(S);
        break;
    case ECellAction::Pendant: pendantCommand(S,RoboCell::PendantOp(FMath::Clamp(Cmd.Value,0,int(RoboCell::PendantOp::Speed))),int(Cmd.Target.x)); break;
    case ECellAction::Name: setName(S,Cmd.Value?RoboCell::NameKind::Arm:RoboCell::NameKind::Keeper,std::string(TCHAR_TO_UTF8(*Cmd.Text))); break;
    case ECellAction::Tool: cycleTool(S); break;
    case ECellAction::Buy: buyUpgrade(S,Upgrade(FMath::Clamp(Cmd.Value,0,int(Upgrade::Count)-1))); break;
    case ECellAction::Preset: {
        if (A.moving || S.fsm.running || S.teach.playing || A.heldPart>=0 ||
            S.guards.emergency!=StopStage::Ready || S.guards.stop ||
            std::any_of(S.parts.begin(),S.parts.end(),[](const Part& P){return P.state==PART_FALLING;})) {
            S.showMessage("Finish the operation and clear the guards before restarting the cell");
            break;
        }
        const bool Enhanced=Cmd.Value>0 || (Cmd.Value==0 && !S.enhancedPreset);
        const auto* Config=Enhanced?LoadObject<UArmConfigAsset>(nullptr,TEXT("/Game/RoboCell/Data/DA_ArmConfig.DA_ArmConfig")):nullptr;
        ArmState Configured;
        if (Enhanced && (!Config || !Config->Apply(Configured))) { S.showMessage("Invalid Enhanced arm configuration"); break; }
        auto Program=std::move(S.teach);
        S=App{};
        ConfigureState();
        S.teach=std::move(Program);
        if (Enhanced) {
            S.arm=Configured;
            S.arm.boundedMotion=S.arm.autoElbow=S.arm.warnNearLimits=true;
            S.arm.profile=MotionProfile::Trapezoidal;
            S.enhancedPreset=S.sweptCollision=S.selfCollision=S.registryEnabled=true;
            S.guards.twoTier=S.guards.interlocks=S.guards.logging=true;
            S.energy.enabled=S.feed.enabled=S.physicalDrops=true;
            resetWorld(S);
            RefreshObstacles();
        }
        S.showMessage(Enhanced?"Enhanced workcell ready":"Classic workcell ready");
        break;
    }
    case ECellAction::TeachSelect:
        if (!S.teach.select(Cmd.Value)) S.showMessage(S.teach.playing?"Stop playback to edit the program":"Record a waypoint first");
        break;
    case ECellAction::TeachReplace:
        S.showMessage(S.teach.replace(A.theta)?"Waypoint " + std::to_string(S.teach.selected+1) + " updated":"Select a waypoint while stopped");
        break;
    case ECellAction::TeachDelete:
        S.showMessage(S.teach.erase()?"Waypoint deleted":"Select a waypoint while stopped");
        break;
    case ECellAction::TeachLoops:
        if (!S.teach.setLoops(S.teach.loops+Cmd.Value)) S.showMessage("Loops range from 1 to 9 while stopped");
        break;
    case ECellAction::TeachSpeed:
        if (!S.teach.setSpeed(S.teach.speed+Cmd.Value*TeachState::SpeedStep)) S.showMessage("Playback speed ranges from 25 to 100 percent while stopped");
        break;
    case ECellAction::TeachPreview: S.teach.preview=!S.teach.preview; break;
    case ECellAction::TeachRename:
        S.showMessage(S.teach.rename(TCHAR_TO_UTF8(*Cmd.Text.TrimStartAndEnd()))?"Program renamed":
            "Names use 1-32 letters, digits, spaces, - or _");
        break;
    case ECellAction::TeachStep:
    case ECellAction::Playback:
        if (S.teach.waypoints.empty()) { S.showMessage("Record a waypoint first"); break; }
        S.fsm.running=false;
        A.mode=MODE_MANUAL;
        S.teach.start(Cmd.Action==ECellAction::TeachStep);
        break;
    case ECellAction::Telemetry:
        S.telemetry.enabled=!S.telemetry.enabled;
        if (S.telemetry.enabled) S.telemetry.clear();
        S.showMessage(S.telemetry.enabled?"Telemetry recording":"Telemetry paused");
        break;
    case ECellAction::TelemetryExport: {
        if (bReplaying) break;
        if (S.telemetry.size()==0) { S.showMessage("Enable telemetry and run the cell first"); break; }
        const FString File=FPaths::ProjectSavedDir()/TEXT("Telemetry")/FString::Printf(TEXT("RoboCell-%s-%lld.csv"),
            *FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S")),StepCount);
        if (FFileHelper::SaveStringToFile(UTF8_TO_TCHAR(S.telemetry.csv().c_str()),*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) {
            LastTelemetryFile=File;
            S.showMessage("Telemetry exported to Saved/Telemetry");
        } else S.showMessage("Could not write telemetry");
        break;
    }
    case ECellAction::PhysicalDrops:
        if (S.fsm.running || A.heldPart>=0 || std::any_of(S.parts.begin(),S.parts.end(),[](const Part& P){return P.state==PART_FALLING;}))
            S.showMessage("Finish the current operation before changing drop physics");
        else {
            S.physicalDrops=!S.physicalDrops;
            S.showMessage(S.physicalDrops?"Chaos drop physics enabled":"Classic drop physics enabled");
        }
        break;
    case ECellAction::Energy:
        S.energy.enabled=!S.energy.enabled; S.energy.sampled=false;
        break;
    case ECellAction::InjectFault:
        if (Cmd.Value<1 || Cmd.Value>int(CellFault::BinFull) || !requestFault(S,CellFault(Cmd.Value)))
            S.showMessage("Enable the conveyor and clear the existing fault first");
        else S.showMessage(std::string("Queued: ")+faultName(CellFault(Cmd.Value)));
        break;
    case ECellAction::ClearFault:
        if (!resolveFault(S)) S.showMessage("Fault recovery is not ready");
        break;
    case ECellAction::Conveyor:
        if (S.fsm.running || S.arm.moving || S.arm.heldPart>=0 ||
            std::any_of(S.bins.begin(),S.bins.end(),[](const auto& bin){return bin.count!=0;})) {
            S.showMessage("Reset the cell before changing feed mode");
            break;
        }
        S.feed.enabled=!S.feed.enabled;
        resetWorld(S);
        S.showMessage(S.feed.enabled?"Conveyor feed enabled":"Classic tray loaded");
        break;
    case ECellAction::Scan: S.feed.scan=!S.feed.scan; break;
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
        if (bReplaying) break;
        S.showMessage(SaveWaypoints(ProgramFile,S.teach) && SaveProgramSlot(ProgramSlotName(S.teach),S.teach)?
            "Program saved":"Could not save program");
        break;
    case ECellAction::Load:
        if (S.teach.playing) { S.showMessage("Stop playback before loading"); break; }
        S.showMessage(LoadWaypoints(ProgramFile,S.teach) || LoadProgramSlot(ProgramSlotName(S.teach),S.teach)?
            "Program loaded":"Cannot read program");
        break;
    case ECellAction::Line: S.set.lineAlgo=1-S.set.lineAlgo; break;
    case ECellAction::Clip: S.set.clipAlgo=1-S.set.clipAlgo; break;
    case ECellAction::MapZoom: S.mmHalf=FMath::Clamp(S.mmHalf*(Cmd.Value>0?1.f/1.15f:1.15f),1.5f,30.f); break;
    case ECellAction::MapPan: S.mmCx+=Cmd.Target.x*S.mmHalf*.1f; S.mmCz+=Cmd.Target.z*S.mmHalf*.1f; break;
    case ECellAction::OperatorMove:
        S.op.patrol=false;
        if (GetWorld()->GetMapName().Contains(TEXT("L_Factory_Persistent"))) {
            auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
            const auto Next=CellPosition(S.op.pos+Cmd.Target);
            FNavLocation OnFloor;
            if (Nav && Nav->ProjectPointToNavigation(Next,OnFloor,FVector(26,26,40)) &&
                FVector::DistSquared2D(Next,OnFloor.Location)<64)
                S.op.pos=CorePosition(OnFloor.Location);
        } else S.op.pos+=Cmd.Target;
        break;
    case ECellAction::Patrol: S.op.patrol=!S.op.patrol; break;
    case ECellAction::Zone: S.set.safetyEnabled=!S.set.safetyEnabled; break;
    case ECellAction::Record:
        S.teach.record(A.theta);
        S.showMessage("Waypoint recorded");
        break;
    case ECellAction::Clear:
        S.teach.clear();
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

bool URoboCellSimSubsystem::ApplyPuzzle(const FCellCommand& Cmd) {
    using namespace RoboCell;
    auto& S=WorldState;
    auto& P=S.puzzle;
    if (Cmd.Action==ECellAction::Puzzle) {
        if (S.arm.moving || S.teach.playing || S.arm.heldPart>=0 || S.fsm.running) {
            S.showMessage("Stop the arm before changing puzzles");
            return true;
        }
        if (P.level) {
            S.teach=std::move(P.previous);
            P={};
            S.showMessage("Returned to the Lab");
        } else {
            const auto& Route=Cmd.Value==2?PuzzleTwoRoute:PuzzleOneRoute;
            if (Route.IsEmpty()) { S.showMessage("Puzzle has no configured route"); return true; }
            P.previous=std::move(S.teach);
            S.teach=TeachState{};
            P.level=Cmd.Value==2?2:1;
            for (int Target:Route) P.targets.push_back(float(Target));
            std::copy_n(S.arm.theta,J_COUNT,P.draft);
            S.showMessage("Teach the displayed base angles in order");
        }
        return true;
    }
    if (!P.level) return false;
    switch (Cmd.Action) {
    case ECellAction::Step:
        if (!S.teach.playing) P.draft[J_BASE]=clampf(P.draft[J_BASE]+2*Cmd.Value,-180.f,180.f);
        return true;
    case ECellAction::Record:
        if (!S.teach.playing) S.teach.record(P.draft);
        return true;
    case ECellAction::TeachReplace:
        S.teach.replace(P.draft); return true;
    case ECellAction::Playback:
        if (S.teach.playing || S.arm.moving) return true;
        P.reached=0; P.awaitingArrival=P.complete=P.failed=false;
        return false;
    case ECellAction::Clear: case ECellAction::TeachDelete: case ECellAction::TeachSelect:
        return S.teach.playing;
    case ECellAction::Emergency: case ECellAction::ReleaseStop: case ECellAction::Acknowledge:
    case ECellAction::Resume: case ECellAction::OperatorMove:
        return false;
    default:
        S.showMessage("Puzzle control: edit the ghost and play the taught route");
        return true;
    }
}
