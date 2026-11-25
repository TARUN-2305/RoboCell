#include "RoboCellGameMode.h"
#include "RoboCellArm.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "RoboCell/arm/PoseDiagnostics.h"
#include "RoboCellSimSubsystem.h"
#include "RoboCellReplaySubsystem.h"
#include "TeachProgram.h"
#include "RoboCellEnvironment.h"
#include "GameDataAssets.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "NavMesh/RecastNavMesh.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "UnrealEngine.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Camera/CameraActor.h"
#include "Engine/GameViewportClient.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "HAL/IConsoleManager.h"
#include "Camera/CameraComponent.h"
#include "Components/LightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

void ARoboCellCamera::CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult) {
    Super::CalcCamera(DeltaTime,OutResult);
    OutResult.PerspectiveNearClipPlane=NearCm;
}
ARoboCellGameMode::ARoboCellGameMode() {
    PlayerControllerClass=ARoboCellPlayerController::StaticClass();
    HUDClass=ARoboCellHUD::StaticClass();
    DefaultPawnClass=nullptr;
}
void ARoboCellGameMode::StartPlay() {
    UEnvironmentThemeAsset* Theme=nullptr;
    for (TActorIterator<ARoboCellEnvironment> It(GetWorld());It;++It) {
        if (!It->Layout) continue;
        FString Name=TEXT("Day");
        FParse::Value(FCommandLine::Get(),TEXT("Theme="),Name);
        if (const auto* Found=It->Layout->Themes.Find(FName(*Name))) Theme=Found->Get();
    }
    if (Theme) {
        auto* Fog=GetWorld()->SpawnActor<AExponentialHeightFog>();
        Fog->GetComponent()->SetFogDensity(Theme->FogDensity);
        Fog->GetComponent()->SetFogInscatteringColor(Theme->FogColor);
    }
    for (int I=0;I<2;++I) {
        auto* L=GetWorld()->SpawnActor<ADirectionalLight>();
        L->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        L->SetActorRotation(I?FRotator(-24,155,0):FRotator(-55,-35,0));
        L->GetLightComponent()->SetIntensity(I?1.4f:4.2f);
        L->GetLightComponent()->SetLightColor(I?FLinearColor(.76f,.86f,1):FLinearColor(1,.94f,.85f));
        L->GetLightComponent()->SetCastShadows(!I);
        if (Theme && !I) {
            L->SetActorRotation(FRotator(Theme->SunPitch,-35,0));
            L->GetLightComponent()->SetIntensity(Theme->SunIntensity);
            L->GetLightComponent()->SetLightColor(Theme->SunColor);
            CastChecked<UDirectionalLightComponent>(L->GetLightComponent())->SetAtmosphereSunLight(true);
        }
        if (Theme && I) {
            L->GetLightComponent()->SetIntensity(Theme->FillIntensity);
            L->GetLightComponent()->SetLightColor(Theme->FillColor);
        }
    }
    if (Theme && !FMath::IsNearlyEqual(Theme->PracticalScale,1.f))
        for (TActorIterator<APointLight> It(GetWorld());It;++It)
            if (UPointLightComponent* Bulb=It->PointLightComponent) Bulb->SetIntensity(Bulb->Intensity*Theme->PracticalScale);
    if (!FParse::Param(FCommandLine::Get(),TEXT("Classic"))) {
        auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
        Sim->Queue({ECellAction::Preset,1});
        Sim->Advance(1);
        if (FParse::Param(FCommandLine::Get(),TEXT("OrderNo1"))) {
            Sim->Queue({ECellAction::Workshop});
            Sim->Advance(1);
        }
    }
    GetWorld()->SpawnActor<ARoboCellArm>();
    Super::StartPlay();
}
ARoboCellPlayerController::ARoboCellPlayerController() {
    bAutoManageActiveCameraTarget=false;
    bShowMouseCursor=true;
}
void ARoboCellPlayerController::SetupInputComponent() {
    Super::SetupInputComponent();
    Context=NewObject<UInputMappingContext>(this);
    auto* Enhanced=CastChecked<UEnhancedInputComponent>(InputComponent);
    auto Map=[&](const TCHAR* Name,FKey Key) {
        auto* Action=NewObject<UInputAction>(Context);
        Context->MapKey(Action,Key);
        Enhanced->BindAction(Action,ETriggerEvent::Started,this,&ARoboCellPlayerController::Press,FName(Name));
    };
    Map(TEXT("Depth"),EKeys::D); Map(TEXT("BackFaces"),EKeys::X);
    Map(TEXT("Bounds"),EKeys::B); Map(TEXT("Axes"),EKeys::A);
    Map(TEXT("Lighting"),EKeys::F);
    Map(TEXT("NearDown"),EKeys::LeftBracket); Map(TEXT("NearUp"),EKeys::RightBracket);
    Map(TEXT("PickView"),EKeys::P); Map(TEXT("Wire"),EKeys::W);
    Map(TEXT("Stress"),EKeys::S); Map(TEXT("Submission"),EKeys::N); Map(TEXT("Stereo"),EKeys::V);
    Map(TEXT("Lab"),EKeys::F1); Map(TEXT("Lab"),EKeys::H);
    Map(TEXT("AutoElbow"),EKeys::F7); Map(TEXT("PoseWarnings"),EKeys::F8);
    Map(TEXT("Swept"),EKeys::Six); Map(TEXT("Self"),EKeys::Seven); Map(TEXT("Registry"),EKeys::Eight);
    Map(TEXT("Emergency"),EKeys::End); Map(TEXT("ReleaseStop"),EKeys::Home);
    Map(TEXT("Acknowledge"),EKeys::Insert); Map(TEXT("Resume"),EKeys::Enter);
    Map(TEXT("TwoTier"),EKeys::F10); Map(TEXT("Interlocks"),EKeys::F11);
    Map(TEXT("Door"),EKeys::Semicolon); Map(TEXT("LogEvents"),EKeys::Apostrophe); Map(TEXT("Bypass"),EKeys::Backslash);
    Map(TEXT("Traffic"),EKeys::Zero);
    Map(TEXT("Conveyor"),EKeys::Comma); Map(TEXT("Scan"),EKeys::Period);
    Map(TEXT("FaultSelect"),EKeys::Tab); Map(TEXT("InjectFault"),EKeys::F12);
    Map(TEXT("PhysicalDrops"),EKeys::Multiply); Map(TEXT("ClearFault"),EKeys::BackSpace); Map(TEXT("Energy"),EKeys::Slash);
    Map(TEXT("Feedback"),EKeys::Nine);
    Map(TEXT("Ghost"),EKeys::Q);
    Map(TEXT("Profile"),EKeys::F6);
    Map(TEXT("ConfiguredLimits"),EKeys::F4);
    Map(TEXT("LineAlgorithm"),EKeys::F2); Map(TEXT("ClipAlgorithm"),EKeys::F3);
    Map(TEXT("MapIn"),EKeys::Equals); Map(TEXT("MapOut"),EKeys::Hyphen);
    Map(TEXT("SaveProgram"),EKeys::F5); Map(TEXT("LoadProgram"),EKeys::F9);
    Map(TEXT("North"),EKeys::I); Map(TEXT("South"),EKeys::K);
    Map(TEXT("West"),EKeys::J); Map(TEXT("East"),EKeys::L);
    Map(TEXT("Patrol"),EKeys::O); Map(TEXT("Zone"),EKeys::Z);
    Map(TEXT("Record"),EKeys::T); Map(TEXT("Playback"),EKeys::Y); Map(TEXT("Clear"),EKeys::U);
    Map(TEXT("Mode"),EKeys::M); Map(TEXT("Auto"),EKeys::SpaceBar);
    Map(TEXT("Grip"),EKeys::G); Map(TEXT("Elbow"),EKeys::E);
    Map(TEXT("Grip"),EKeys::Gamepad_FaceButton_Bottom); Map(TEXT("Record"),EKeys::Gamepad_FaceButton_Left);
    Map(TEXT("Bounds"),EKeys::Gamepad_Special_Right);
    Map(TEXT("Camera"),EKeys::C); Map(TEXT("Reset"),EKeys::R);
    Map(TEXT("Previous"),EKeys::Up); Map(TEXT("Next"),EKeys::Down);
    Map(TEXT("Less"),EKeys::Left); Map(TEXT("More"),EKeys::Right);
    Map(TEXT("J1"),EKeys::One); Map(TEXT("J2"),EKeys::Two); Map(TEXT("J3"),EKeys::Three);
    Map(TEXT("J4"),EKeys::Four); Map(TEXT("J5"),EKeys::Five);
    Map(TEXT("Pick"),EKeys::LeftMouseButton);
    Map(TEXT("ZoomIn"),EKeys::MouseScrollUp); Map(TEXT("ZoomOut"),EKeys::MouseScrollDown);
    Map(TEXT("ZoomIn"),EKeys::PageUp); Map(TEXT("ZoomOut"),EKeys::PageDown);
    if (auto* Sub=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
        Sub->AddMappingContext(Context,0);
}
void ARoboCellPlayerController::BeginPlay() {
    Super::BeginPlay();
    CellCamera=GetWorld()->SpawnActor<ARoboCellCamera>();
    SetViewTarget(CellCamera);
    SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    const TCHAR* Cmd=FCommandLine::Get();
    FParse::Value(Cmd,TEXT("RoboCellShot="),Shot);
    FString Mark;
    FParse::Value(Cmd,TEXT("Cam="),Mark);
    for (TActorIterator<ARoboCellEnvironment> It(GetWorld());It;++It) {
        if (!It->Layout || Mark.IsEmpty() || Mark==TEXT("Gripper_Cam")) continue;
        if (const auto* View=It->Layout->Cameras.Find(FName(*Mark))) {
            const FVector Direction=View->Eye-View->Target;
            Focus=View->Target; Distance=Direction.Size();
            Pitch=Direction.Rotation().Pitch; Yaw=Direction.Rotation().Yaw;
            FactoryTopHeight=View->Eye.Z;
        }
    }
    if ((Mark.IsEmpty() || Mark.StartsWith(TEXT("Game_"))) && GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().claw.enabled) {
        Focus=FVector(0,-30,25); Distance=600; Yaw=-125; Pitch=34;
    }
    if (Mark==TEXT("Cell_Top")) CameraMode=1;
    if (Mark==TEXT("Gripper_Cam")) CameraMode=2;
    LabVisible=FParse::Param(Cmd,TEXT("Lab"));
    if (!Shot.IsEmpty()) {
        auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
        Sim->FrozenForCapture=true;
        if (FParse::Param(Cmd,TEXT("GuardStation")) || FParse::Param(Cmd,TEXT("Traffic"))) {
            Press("LogEvents"); Press("TwoTier"); Press("Interlocks");
            if (FParse::Param(Cmd,TEXT("Traffic"))) { Press("Traffic"); Press("Traffic"); Press("Traffic"); }
            else { Sim->Queue({ECellAction::OperatorMove,0,{1.5f,0,0}}); Press("Emergency"); Press("ReleaseStop"); }
            Sim->Advance(1);
            LabVisible=false;
            if (FParse::Param(Cmd,TEXT("GuardStation"))) {
                Focus=CellPosition({5.5f,-.6f,2.f});
                Distance=380; Yaw=155; Pitch=15;
            } else {
                Focus=CellPosition({1.f,-1.f,-1.5f});
                Distance=1550; Yaw=-70; Pitch=43;
            }
        }
        if (FParse::Param(Cmd,TEXT("PhysicalGrasp"))) {
            Press("PhysicalDrops"); Sim->Advance(1);
            LabVisible=false;
            Focus=CellPosition(Sim->State().parts.front().pos);
            Focus.Z+=28;
            Distance=285;
        }
        if (FParse::Param(Cmd,TEXT("ProgramPuzzle"))) {
            Sim->Queue({ECellAction::Puzzle,2});
            for (int I=0;I<4;++I) Press("Less");
            Press("Record"); Sim->Advance(1);
        }
        if (FParse::Param(Cmd,TEXT("TeachGhost"))) {
            // Ghost at a recorded waypoint reaching out (base 50, shoulder 45 deg) while the real arm
            // stands at base -60, shoulder 65 deg.
            LabVisible=true;
            Press("J1"); for (int I=0;I<25;++I) Press("More");
            Press("J2"); for (int I=0;I<15;++I) Press("Less");
            Press("Record");
            for (int I=0;I<10;++I) Press("More");
            Press("J1"); for (int I=0;I<55;++I) Press("Less");
            Press("Ghost"); Sim->Advance(1);
            Focus=FVector(0,0,80); Distance=640; Yaw=-100; Pitch=30;
        }
        if (FParse::Param(Cmd,TEXT("Feed"))) {
            Press("Conveyor"); Sim->Advance(1);
            LabVisible=false;
        }
        if (FParse::Param(Cmd,TEXT("Motion"))) {
            Press("ConfiguredLimits"); Press("Profile");
            Sim->Queue({ECellAction::Speed,60});
            Sim->Advance(1);
        }
        if (FParse::Param(Cmd,TEXT("Contact"))) {
            Press("J2");
            for (int I=0;I<14;++I) Press("Less");
            Sim->Advance(60);
        }
        if (FParse::Param(Cmd,TEXT("MapDetail"))) {
            for (int I=0;I<5;++I) Press("MapIn");
            Press("LineAlgorithm");
            Press("ClipAlgorithm");
            Sim->Advance(1);
        }
        int PilotSteps=0;
        if (FParse::Value(Cmd,TEXT("Pilot="),PilotSteps) && Sim->State().claw.enabled) {
            RoboCell::Pilot ShotPilot;
            for (int I=0;I<FMath::Clamp(PilotSteps,0,60*600);++I) {
                QueuePilot(RoboCell::pilotStep(Sim->State(),ShotPilot));
                Sim->Advance(1);
            }
            Focus=CellPosition(Sim->State().pose.tip);
            Focus.Z=FMath::Max(Focus.Z-25,12.);
            Distance=330; Pitch=32;
        }
        FString PilotTo;
        if (FParse::Value(Cmd,TEXT("PilotTo="),PilotTo) && Sim->State().claw.enabled) {
            FString DayText,PhaseText;
            PilotTo.Split(TEXT(":"),&DayText,&PhaseText);
            const int Day=FCString::Atoi(*DayText);
            const auto Phase=PhaseText==TEXT("Evening")?RoboCell::DayPhase::Evening:PhaseText==TEXT("Shift")?RoboCell::DayPhase::Shift:RoboCell::DayPhase::Morning;
            RoboCell::Pilot ShotPilot;
            for (int I=0;I<60*60*30;++I) {
                const auto& C=Sim->State().workshop.cycle;
                if (C.day==Day && C.phase==Phase) break;
                QueuePilot(RoboCell::pilotStep(Sim->State(),ShotPilot));
                Sim->Advance(1);
            }
        }
        ProcessStory();
        if (!FParse::Param(Cmd,TEXT("ShowCards"))) UnreadCards.Reset();
        ToastTime=0;
        if (FParse::Param(Cmd,TEXT("Letter"))) { Focus=FVector(420,673,182); Distance=105; Yaw=-90; Pitch=4; }
        if (FParse::Param(Cmd,TEXT("Board"))) { Focus=FVector(310,674,180); Distance=270; Yaw=-90; Pitch=6; }
        if (FParse::Param(Cmd,TEXT("Auto"))) Sim->Queue({ECellAction::Auto});
        float Seconds=0;
        FParse::Value(Cmd,TEXT("Sim="),Seconds);
        Sim->Advance(FMath::RoundToInt(FMath::Clamp(Seconds,0.f,240.f)*60));
        if (FParse::Param(Cmd,TEXT("OperatorIn"))) {
            Sim->Queue({ECellAction::OperatorMove,0,{-3,0,-2.5f}});
            Sim->Advance(1);
        }
    }
    UpdateView();
    if (!Shot.IsEmpty()) {
        if (FParse::Param(Cmd,TEXT("Stereo"))) Press("Stereo");
        if (FParse::Param(Cmd,TEXT("Bounds"))) Press("Bounds");
        if (FParse::Param(Cmd,TEXT("Axes"))) Press("Axes");
        if (FParse::Param(Cmd,TEXT("ManualHit"))) GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->Queue({ECellAction::ManualHitDemo});
        if (FParse::Param(Cmd,TEXT("Bounds")) || FParse::Param(Cmd,TEXT("Axes")) || FParse::Param(Cmd,TEXT("ManualHit")))
            GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->Advance(1);
        if (FParse::Param(Cmd,TEXT("PickView"))) Press("PickView");
        if (FParse::Param(Cmd,TEXT("Depth"))) Press("Depth");
        if (FParse::Param(Cmd,TEXT("BackFaces"))) Press("BackFaces");
        if (FParse::Param(Cmd,TEXT("Wire"))) Press("Wire");
        if (FParse::Param(Cmd,TEXT("Stress"))) {
            Press("Stress");
            int Submission=0;
            FParse::Value(Cmd,TEXT("Submission="),Submission);
            for(int I=0;I<FMath::Clamp(Submission,0,2);++I) Press("Submission");
        }
    }
}
// Teach 2.0, telemetry and replay controls (Lab only). Shift edits the program; Ctrl adjusts
// playback, telemetry and replay. Returning true consumes the key.
bool ARoboCellPlayerController::LabShortcut(FName K,bool Shift,bool Ctrl) {
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    if (Ctrl && K=="Ghost") {
        Sim->Queue({ECellAction::Puzzle,Shift?2:1});
        return true;
    }
    if (Shift && !Ctrl) {
        if (K=="Record") Sim->Queue({ECellAction::TeachReplace});
        else if (K=="Clear") Sim->Queue({ECellAction::TeachDelete});
        else if (K=="Playback") Sim->Queue({ECellAction::TeachStep});
        else return false;
        return true;
    }
    if (Ctrl && !Shift) {
        if (K=="Mode") Sim->Queue({ECellAction::Preset});
        else if (K=="Previous" || K=="Next") Sim->Queue({ECellAction::TeachSelect,K=="Next"?1:-1});
        else if (K=="Less" || K=="More") Sim->Queue({ECellAction::TeachSpeed,K=="More"?1:-1});
        else if (K=="MapIn" || K=="MapOut") Sim->Queue({ECellAction::TeachLoops,K=="MapIn"?1:-1});
        else if (K=="Record") Sim->Queue({ECellAction::Telemetry});
        else if (K=="Elbow") Sim->Queue({ECellAction::TelemetryExport});
        else if (K=="Reset") ToggleReplayRecording();
        else if (K=="Auto") ToggleReplayPlayback();
        else return false;
        return true;
    }
    return false;
}
void ARoboCellPlayerController::RoboCellRename(const FString& Name) {
    GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->Queue({ECellAction::TeachRename,0,{},Name});
}
void ARoboCellPlayerController::ToggleReplayRecording() {
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    auto* Replay=GetWorld()->GetSubsystem<URoboCellReplaySubsystem>();
    if (Replay->Mode()==URoboCellReplaySubsystem::EMode::Recording) {
        Replay->StopRecording(*Sim);
        Sim->Notify("Replay recorded. Ctrl+Space plays it back");
    } else if (Replay->StartRecording(*Sim)) Sim->Notify("Recording inputs for replay");
    else Sim->Notify("Stop the replay before recording");
}
void ARoboCellPlayerController::ToggleReplayPlayback() {
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    auto* Replay=GetWorld()->GetSubsystem<URoboCellReplaySubsystem>();
    if (Replay->Mode()==URoboCellReplaySubsystem::EMode::Playing) { Replay->StopPlayback(); Sim->Notify("Replay stopped"); }
    else if (Replay->StartPlayback(*Sim)) Sim->Notify("Replaying recorded inputs");
    else Sim->Notify(Replay->Mode()==URoboCellReplaySubsystem::EMode::Recording?"Stop recording first (Ctrl+R)":"Record a replay first (Ctrl+R)");
}
bool ARoboCellPlayerController::ClawPress(FName K) {
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    if (!Sim->State().claw.enabled || LabVisible || Walking) return false;
    if (K=="Grip" || K=="Auto" || K=="Pick") {
        if (!UnreadCards.IsEmpty()) UnreadCards.RemoveAt(0);
        else if (Sim->State().workshop.cycle.phase!=RoboCell::DayPhase::Shift) Sim->Queue({ECellAction::NextPhase});
        else Sim->Queue({ECellAction::ClawGrip});
    }
    else if (K=="Record") Sim->Queue({ECellAction::Tool});
    else if (K=="Bounds") ShopOpen=!ShopOpen;
    else if (ShopOpen && (K=="J1" || K=="J2")) Sim->Queue({ECellAction::Buy,K=="J1"?0:1});
    // Keys the claw uses (WASD, Q/E, R/F, Shift) and Classic arm controls are swallowed in claw mode.
    else if (K=="Wire" || K=="Axes" || K=="Stress" || K=="Depth" || K=="Ghost" || K=="Elbow" || K=="Reset" ||
             K=="Lighting" || K=="Mode" || K=="Playback" || K=="Clear" || K=="More" || K=="Less" ||
             K=="Next" || K=="Previous" || K.ToString().StartsWith(TEXT("J"))) {}
    else return false;
    return true;
}
// Claw stick: WASD (or the left stick) relative to the camera, Q/E or triggers lower/raise, R/F or shoulders turn
// the jaws, Shift is gentle. Sent only when it changes, so the replay log stays small.
void ARoboCellPlayerController::UpdateClaw() {
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    if (!Sim->State().claw.enabled || !CellCamera || FParse::Param(FCommandLine::Get(),TEXT("RoboCellWorkshopCheck"))) return;
    // With the Lab or walk mode up, the claw holds still (zero stick) instead of keeping stale input.
    const bool Active=!LabVisible && !Walking;
    auto Key=[&](FKey K) { return Active && IsInputKeyDown(K)?1.f:0.f; };
    auto Axis=[&](FKey K) { return Active?GetInputAnalogKeyState(K):0.f; };
    float Forward=Key(EKeys::W)-Key(EKeys::S)+Axis(EKeys::Gamepad_LeftY);
    float Side=Key(EKeys::D)-Key(EKeys::A)+Axis(EKeys::Gamepad_LeftX);
    const float Up=Key(EKeys::E)-Key(EKeys::Q)+Axis(EKeys::Gamepad_RightTriggerAxis)-Axis(EKeys::Gamepad_LeftTriggerAxis);
    const int Roll=int(Key(EKeys::R)+Key(EKeys::Gamepad_RightShoulder))-int(Key(EKeys::F)+Key(EKeys::Gamepad_LeftShoulder));
    const bool Gentle=Key(EKeys::LeftShift)>0 || Key(EKeys::RightShift)>0;
    if (FMath::Abs(Forward)<.15f) Forward=0;
    if (FMath::Abs(Side)<.15f) Side=0;
    const float ViewYaw=CellCamera->GetActorRotation().Yaw;
    const FVector Move=FRotator(0,ViewYaw,0).Vector()*Forward+FRotator(0,ViewYaw+90,0).Vector()*Side;
    RoboCell::Vec3 Flat=CorePosition(Move);
    const float Length=FMath::Sqrt(Flat.x*Flat.x+Flat.z*Flat.z);
    const float Magnitude=FMath::Min(1.f,FMath::Sqrt(Forward*Forward+Side*Side));
    if (Length>1e-6f) { Flat.x*=Magnitude/Length; Flat.z*=Magnitude/Length; }
    const FVector Stick(Flat.x,FMath::Clamp(Up,-1.f,1.f),Flat.z);
    const int Bits=FMath::Clamp(Roll,-1,1)+1+(Gentle?4:0);
    if (Bits==LastClawBits && Stick.Equals(LastClawStick,.01)) return;
    LastClawBits=Bits; LastClawStick=Stick;
    Sim->Queue({ECellAction::Claw,Bits,{float(Stick.X),float(Stick.Y),float(Stick.Z)}});
}
// Headless Order No. 1 check (-OrderNo1 -RoboCellWorkshopCheck): the Core pilot plays through the same commands a
// player sends, eight fixed steps per frame, until two orders are packed; then the presentation is verified.
// The pilot's command as the same queued actions a player's input produces.
void ARoboCellPlayerController::QueuePilot(const RoboCell::PilotCommand& Cmd) {
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    if (Cmd.buy) Sim->Queue({ECellAction::Buy,int(Cmd.upgrade)});
    if (Cmd.switchTool) Sim->Queue({ECellAction::Tool});
    Sim->Queue({ECellAction::Claw,Cmd.roll+1+(Cmd.gentle?4:0),Cmd.move});
    if (Cmd.grip) Sim->Queue({ECellAction::ClawGrip});
    if (Cmd.advance) Sim->Queue({ECellAction::NextPhase});
}
// New beats since the last look: cards wait to be read, notes raise a toast, a notebook page goes on the receipt.
void ARoboCellPlayerController::ProcessStory() {
    const auto& W=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().workshop;
    for (;SeenBeats<int(W.story.fired.size());++SeenBeats) {
        const int Index=W.story.fired[SeenBeats];
        switch (W.data.beats[Index].kind) {
        case RoboCell::BeatKind::Card: UnreadCards.Add(Index); break;
        case RoboCell::BeatKind::Note: Toast=TEXT("M. left a note on the board"); ToastTime=4; break;
        case RoboCell::BeatKind::Page: LatestPage=Index; LatestPageDay=W.cycle.day; break;
        }
    }
}
// Morning ritual camera (docs/12 §13.3): hold on the order board and Order No. 1, then glide to the player's view.
bool ARoboCellPlayerController::RitualView(FVector& Eye,FRotator& Rotation) const {
    const auto& S=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State();
    const float T=RitualClock(S);
    if (T<0 || T>=RitualGlideEnd || !GetWorld()->GetMapName().Contains(TEXT("L_Factory_Persistent"))) return false;
    const FVector BoardFocus(310,674,180);
    const float A=FMath::SmoothStep(RitualBoardHold,RitualGlideEnd,T);
    const FVector F=FMath::Lerp(BoardFocus,Focus,A);
    const float D=FMath::Lerp(270.f,Distance,A);
    const float Y=-90+FMath::FindDeltaAngleDegrees(-90.f,Yaw)*A;
    const float P=FMath::Lerp(6.f,Pitch,A);
    Eye=F+FRotator(P,Y,0).Vector()*D;
    Rotation=(F-Eye).Rotation();
    return true;
}
bool ARoboCellPlayerController::StepWorkshopCheck() {
    using namespace RoboCell;
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    Sim->FrozenForCapture=true;
    CheckPilot.skipRitual=false;   // the ritual plays to its end, as for a player who waits
    CheckPilot.nextDay=false;      // stop on the evening receipt
    auto Evening=[&]{ return Sim->State().workshop.cycle.phase==DayPhase::Evening; };
    for (int I=0;I<16 && !Evening();++I) {
        QueuePilot(pilotStep(Sim->State(),CheckPilot));
        Sim->Advance(1);
    }
    ProcessStory();
    if (!Evening() && Warmup<6000) return false;
    // Let the arm actor redraw recycled toys and pin new notes (it refreshes on its own tick) before checking.
    if (WorkshopDoneFrame<0) WorkshopDoneFrame=Warmup;
    if (Warmup<WorkshopDoneFrame+3) return false;
    const auto& S=Sim->State();
    int Actors=0, Matching=0;
    for (TActorIterator<ARoboCellPart> It(GetWorld());It;++It) {
        ++Actors;
        if (It->Index<int(S.parts.size()) && It->Kind==S.parts[It->Index].kind) ++Matching;
    }
    ARoboCellArm* Arm=nullptr;
    for (TActorIterator<ARoboCellArm> It(GetWorld());It;++It) Arm=*It;
    const bool Factory=GetWorld()->GetMapName().Contains(TEXT("L_Factory_Persistent"));
    const auto& W=S.workshop;
    const Receipt R=W.cycle.today;
    int NoteBeats=0;
    for (int Index:W.story.fired) NoteBeats+=W.data.beats[Index].kind==BeatKind::Note;
    const int Orders=W.ordersDone, Coins=W.coins;
    const bool Data=Sim->GameData()!=nullptr;
    int Spent=0;
    for (int U=0;U<int(Upgrade::Count);++U) Spent+=W.owned[U]?W.data.upgrades[U].cost:0;
    const bool NightOne=Evening() && W.cycle.day==1 && R.orders==dayPlan(W).orders && R.orders==Orders && Coins==R.net()-Spent &&
        beatFired(W,"listing") && beatFired(W,"note_first_coin") && LatestPage>=0 && UnreadCards.Num()==1;
    const bool Board=!Factory || (Arm && Arm->NoteCount()==NoteBeats && NoteBeats>=2);
    const bool World=Arm && Arm->HasOrderBox() && (!Factory || Arm->HasLetter()) && Arm->ProgramGhostPeak>=1 && Arm->LampLit() &&
        Actors==int(S.parts.size()) && Matching==Actors;
    // The receipt's Space starts night 2: a new morning with balls on the order.
    Sim->Queue({ECellAction::NextPhase});
    Sim->Advance(1);
    const bool NightTwo=S.workshop.cycle.day==2 && S.workshop.cycle.phase==DayPhase::Morning &&
        S.workshop.order.need[int(ToyKind::Ball)]>=1 && beatFired(S.workshop,"note_balls");
    const bool Pass=Data && NightOne && Board && World && NightTwo && W.drops==0 && S.collisionCount==0;
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_WORKSHOP_CHECK pass=%d data=%d night1=%d orders=%d earned=%d power=%d coins=%d stars=%d grips=%d slips=%d drops=%d beats=%d notes=%d page=%d cards=%d toys=%d actors=%d matching=%d box=%d letter=%d ghost=%d lamp=%d night2=%d collisions=%d steps=%lld"),
        Pass,Data,NightOne,Orders,R.earned,R.electricity,Coins,R.stars,W.grips,W.slips,W.drops,int(W.story.fired.size()),
        Arm?Arm->NoteCount():0,LatestPage>=0,UnreadCards.Num(),int(S.parts.size()),Actors,Matching,Arm && Arm->HasOrderBox(),
        Arm && Arm->HasLetter(),Arm?Arm->ProgramGhostPeak:0,Arm && Arm->LampLit(),NightTwo,S.collisionCount,Sim->Steps());
    FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);
    return true;
}
void ARoboCellPlayerController::Press(FName K) {
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    auto& S=Sim->State();
    if (ClawPress(K)) return;
    const bool Shift=IsInputKeyDown(EKeys::LeftShift)||IsInputKeyDown(EKeys::RightShift);
    const bool Ctrl=IsInputKeyDown(EKeys::LeftControl)||IsInputKeyDown(EKeys::RightControl);
    if (!LabVisible && K=="FaultSelect" && GetWorld()->GetMapName().Contains(TEXT("L_Factory_Persistent"))) {
        Walking=!Walking;
        for (TActorIterator<ARoboCellArm> It(GetWorld());It;++It) It->HideLocalOperator(Walking);
        return;
    }
    if (Walking && (K=="Wire" || K=="Axes" || K=="Stress" || K=="Depth")) return;
    if (LabVisible && (Shift||Ctrl) && LabShortcut(K,Shift,Ctrl)) return;
    if (K=="Lab") LabVisible=!LabVisible;
    else if (LabVisible && K=="Ghost") Sim->Queue({ECellAction::TeachPreview});
    else if (K=="Bounds") Sim->Queue({ECellAction::Bounds});
    else if (K=="Axes") Sim->Queue({ECellAction::Axes});
    else if (K=="Lighting") {
        Lighting=!Lighting;
        if (auto* View=GetWorld()->GetGameViewport()) View->SetViewMode(Lighting?VMI_Lit:VMI_Unlit);
    }
    else if ((K=="NearDown" || K=="NearUp") && CellCamera) {
        CellCamera->NearCm=FMath::Clamp(CellCamera->NearCm+(K=="NearUp"?25.f:-25.f),2.5f,1000.f);
        ClientMessage(FString::Printf(TEXT("Near plane %.1f cm"),CellCamera->NearCm));
    }
    else if (K=="Depth" || K=="PickView" || K=="Wire") {
        int Mode=K=="Depth"?1:K=="PickView"?2:3;
        RenderMode=RenderMode==Mode?0:Mode;
        auto* View=GetWorld()->GetGameViewport();
        if (View) {
            const FName Buffer=RenderMode==1?FName("SceneDepth"):FName("CustomStencil");
            if (auto* Target=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget")))
                Target->Set(*Buffer.ToString(),ECVF_SetByConsole);
            View->SetViewMode(RenderMode==3?VMI_Wireframe:Lighting?VMI_Lit:VMI_Unlit);
            View->SetCurrentBufferVisualizationMode(Buffer);
            View->EngineShowFlags.SetVisualizeBuffer(RenderMode==1 || RenderMode==2);
            View->EngineShowFlags.SetWireframe(RenderMode==3);
        }
    }
    else if (K=="BackFaces") {
        TwoSided=!TwoSided;
        for(TActorIterator<ARoboCellPart> It(GetWorld());It;++It) It->SetTwoSided(TwoSided);
    }
    else if (K=="Stress" || K=="Submission") {
        if (K=="Stress") Stress=!Stress; else StressMode=(StressMode+1)%3;
        for(TActorIterator<ARoboCellArm> It(GetWorld());It;++It) It->SetStress(Stress,StressMode);
    }
    else if (K=="Stereo") { Stereo=!Stereo; UpdateStereo(); }
    else if (LabVisible && K=="Swept") Sim->Queue({ECellAction::Swept});
    else if (LabVisible && K=="Self") Sim->Queue({ECellAction::Self});
    else if (LabVisible && K=="Registry") Sim->Queue({ECellAction::Registry});
    else if (K=="Emergency") Sim->Queue({ECellAction::Emergency});
    else if (K=="ReleaseStop") Sim->Queue({ECellAction::ReleaseStop});
    else if (K=="Acknowledge") Sim->Queue({ECellAction::Acknowledge});
    else if (K=="Resume") Sim->Queue({ECellAction::Resume});
    else if (LabVisible && K=="Door") Sim->Queue({ECellAction::Door});
    else if (LabVisible && K=="TwoTier") Sim->Queue({ECellAction::TwoTier});
    else if (LabVisible && K=="Interlocks") Sim->Queue({ECellAction::Interlocks});
    else if (LabVisible && K=="LogEvents") Sim->Queue({ECellAction::LogEvents});
    else if (LabVisible && K=="Bypass") Sim->Queue({ECellAction::Bypass});
    else if (LabVisible && K=="Traffic") Sim->Queue({ECellAction::Traffic});
    else if (LabVisible && K=="Conveyor") Sim->Queue({ECellAction::Conveyor});
    else if (LabVisible && K=="Scan") Sim->Queue({ECellAction::Scan});
    else if (LabVisible && K=="PhysicalDrops") Sim->Queue({ECellAction::PhysicalDrops});
    else if (LabVisible && K=="Energy") Sim->Queue({ECellAction::Energy});
    else if (LabVisible && K=="FaultSelect") SelectedFault=SelectedFault%int(RoboCell::CellFault::BinFull)+1;
    else if (LabVisible && K=="InjectFault") Sim->Queue({ECellAction::InjectFault,SelectedFault});
    else if (LabVisible && K=="ClearFault") Sim->Queue({ECellAction::ClearFault});
    else if (LabVisible && K=="Feedback") {
        FeedbackEnabled=!FeedbackEnabled;
        if (FeedbackEnabled && !ContactBurst)
            ContactBurst=LoadObject<UNiagaraSystem>(nullptr,TEXT("/Game/RoboCell/VFX/NS_ContactBurst.NS_ContactBurst"));
    }
    else if (K=="AutoElbow") Sim->Queue({ECellAction::AutoElbow});
    else if (K=="PoseWarnings") Sim->Queue({ECellAction::PoseWarnings});
    else if (K=="Profile") Sim->Queue({ECellAction::Profile});
    else if (K=="Pick" && LabVisible && UpdateSpeedSlider()) return;
    else if (K=="ConfiguredLimits") Sim->Queue({ECellAction::ConfiguredLimits});
    else if (K=="LineAlgorithm") Sim->Queue({ECellAction::Line});
    else if (K=="ClipAlgorithm") Sim->Queue({ECellAction::Clip});
    else if (K=="MapIn" || K=="MapOut") Sim->Queue({ECellAction::MapZoom,K=="MapIn"?1:-1});
    else if (K=="SaveProgram") Sim->Queue({ECellAction::Save});
    else if (K=="LoadProgram") Sim->Queue({ECellAction::Load});
    else if (LabVisible && Shift && (K=="Previous" || K=="Next" || K=="More" || K=="Less"))
        Sim->Queue({ECellAction::MapPan,0,{float((K=="More")-(K=="Less")),0,float((K=="Next")-(K=="Previous"))}});
    else if (K=="North" || K=="South" || K=="West" || K=="East") {
        RoboCell::Vec3 Delta{};
        if (K=="North") Delta.z=-.25f;
        if (K=="South") Delta.z=.25f;
        if (K=="West") Delta.x=-.25f;
        if (K=="East") Delta.x=.25f;
        Sim->Queue({ECellAction::OperatorMove,0,Delta});
    }
    else if (K=="Patrol") Sim->Queue({ECellAction::Patrol});
    else if (K=="Zone") Sim->Queue({ECellAction::Zone});
    else if (K=="Record") Sim->Queue({ECellAction::Record});
    else if (K=="Playback") Sim->Queue({ECellAction::Playback});
    else if (K=="Clear") Sim->Queue({ECellAction::Clear});
    else if (K=="Camera") CameraMode=(CameraMode+1)%3;
    else if (K=="ZoomIn" || K=="ZoomOut") Distance=FMath::Clamp(Distance*(K=="ZoomIn"?.9f:1.1f),200.f,1500.f);
    else if (K=="Mode") Sim->Queue({ECellAction::Mode});
    else if (K=="Auto") Sim->Queue({ECellAction::Auto});
    else if (K=="Grip") Sim->Queue({ECellAction::Grip});
    else if (K=="Elbow") Sim->Queue({ECellAction::Elbow});
    else if (K=="Reset") Sim->Queue({ECellAction::Reset});
    else if (K=="More" || K=="Less") Sim->Queue({ECellAction::Step,K=="More"?1:-1});
    else if (K=="Next" || K=="Previous") Sim->Queue({ECellAction::Select,S.arm.selectedJoint+(K=="Next"?1:-1)});
    else if (K=="Pick") {
        FHitResult Hit;
        if (GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility),true,Hit)) {
            const auto* Component=Hit.GetComponent();
            if (Component && !Component->ComponentTags.IsEmpty()) {
                const FName Action=Component->ComponentTags[0];
                if (Action=="Emergency" || Action=="Acknowledge" || Action=="Resume" || Action=="Door") {
                    const auto Location=CorePosition(Hit.ImpactPoint);
                    if (FMath::Square(Location.x-S.op.pos.x)+FMath::Square(Location.z-S.op.pos.z)<=4.f) {
                        if (Action=="Emergency" && S.guards.emergency==RoboCell::StopStage::Pressed) Press("ReleaseStop");
                        else Press(Action);
                    }
                    return;
                }
            }
            if (S.arm.mode!=RoboCell::MODE_IK) return;
            auto P=CorePosition(Hit.ImpactPoint);
            if (auto* Part=Cast<ARoboCellPart>(Hit.GetActor())) {
                P=partGraspPoint(S.parts[Part->Index]); P.y+=.02f;
            } else P.y+=.3f;
            Sim->Queue({ECellAction::Target,0,P});
        }
    } else if (K.ToString().StartsWith(TEXT("J"))) Sim->Queue({ECellAction::Select,FCString::Atoi(*K.ToString().Mid(1))-1});
}
bool ARoboCellPlayerController::UpdateSpeedSlider() {
    float X,Y;
    if (!GetMousePosition(X,Y) || X<32 || X>276 || Y<592 || Y>615) return false;
    const int Percent=FMath::RoundToInt(10+90*(X-32)/244.f);
    GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->Queue({ECellAction::Speed,Percent});
    return true;
}
void ARoboCellPlayerController::UpdateView() {
    if (!CellCamera) return;
    auto* C=CellCamera->GetCameraComponent();
    C->SetConstraintAspectRatio(false);
    C->SetProjectionMode(CameraMode==1 ? ECameraProjectionMode::Orthographic : ECameraProjectionMode::Perspective);
    C->SetFieldOfView(CameraMode==2?85:58);
    FVector Eye;
    FRotator Rotation;
    if (Walking) {
        C->SetProjectionMode(ECameraProjectionMode::Perspective);
        C->SetFieldOfView(80);
        Eye=CellPosition(GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().op.pos)+FVector(0,0,155);
        Rotation=FRotator(WalkPitch,WalkYaw,0);
    } else if (CameraMode==2) {
        auto& F=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().pose.frame[4];
        auto Axis=F.column(0),Up=F.column(1);
        Eye=CellPosition(F.translation()-Axis*.55f+Up*.38f);
        Rotation=FRotationMatrix::MakeFromXZ(CellPosition(F.translation()+Axis*1.2f)-Eye,CellPosition(Up)).Rotator();
    } else if (CameraMode==1) {
        C->SetOrthoWidth(Distance*TopWidthFactor);
        Eye=Focus+FVector(0,0,FactoryTopHeight); Rotation=FRotator(-90,0,0);
    } else {
        Eye=Focus+FRotator(Pitch,Yaw,0).Vector()*Distance;
        Rotation=(Focus-Eye).Rotation();
    }
    if (!Walking && RitualView(Eye,Rotation)) {
        C->SetProjectionMode(ECameraProjectionMode::Perspective);
        C->SetFieldOfView(58);
    }
    if (FeedbackEnabled && PulseRemaining>0)
        Eye.Z+=ContactNudgeCm*FMath::Sin(PI*PulseRemaining/ContactPulseSeconds);
    CellCamera->SetActorLocationAndRotation(Eye,Rotation);
    if (Stereo) UpdateStereo();
}
void ARoboCellPlayerController::UpdateStereo() {
    if (!CellCamera) return;
    if (Stereo && Eyes.IsEmpty()) {
        for(int I=0;I<2;++I) {
            auto* Eye=NewObject<USceneCaptureComponent2D>(CellCamera);
            auto* RT=NewObject<UTextureRenderTarget2D>(Eye);
            RT->InitCustomFormat(640,720,PF_B8G8R8A8,false);
            Eye->TextureTarget=RT;
            Eye->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
            Eye->SetupAttachment(CellCamera->GetRootComponent());
            Eye->SetRelativeLocation(FVector(0,(I?1:-1)*3.2,0));
            CellCamera->AddInstanceComponent(Eye);
            Eye->RegisterComponent();
            Eyes.Add(Eye);
        }
    }
    for(USceneCaptureComponent2D* Eye : Eyes) {
        Eye->bCaptureEveryFrame=Stereo; Eye->bCaptureOnMovement=Stereo;
        Eye->ProjectionType=CellCamera->GetCameraComponent()->ProjectionMode;
        Eye->OrthoWidth=CellCamera->GetCameraComponent()->OrthoWidth;
        Eye->FOVAngle=CellCamera->GetCameraComponent()->FieldOfView;
    }
}
void ARoboCellPlayerController::UpdateContactFeedback(float Dt) {
    const auto& S=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State();
    const bool Contact=S.force.smooth>=ContactThresholdN || S.arm.colliding;
    PulseRemaining=FMath::Max(0.f,PulseRemaining-Dt);
    if (FeedbackEnabled && Contact && !WasInContact) {
        ++ContactPulses;
        PulseRemaining=ContactPulseSeconds;
        if (FApp::CanEverRender()) {
            const float Strength=FMath::Clamp(S.force.smooth/S.force.maxForce(),.2f,1.f);
            PlayDynamicForceFeedback(Strength,ContactPulseSeconds,true,true,true,true);
            if (ContactBurst) UNiagaraFunctionLibrary::SpawnSystemAtLocation(this,ContactBurst,CellPosition(S.pose.tip),
                FRotator::ZeroRotator,FVector(.08f));
        }
    }
    WasInContact=FeedbackEnabled && Contact;
}
void ARoboCellPlayerController::PlayerTick(float Dt) {
    Super::PlayerTick(Dt);
    if (!CellCamera) return;
    UpdateContactFeedback(Dt);
    if (LabVisible && IsInputKeyDown(EKeys::LeftMouseButton)) UpdateSpeedSlider();
    if (Walking) {
        float MX,MY; GetInputMouseDelta(MX,MY);
        if (IsInputKeyDown(EKeys::RightMouseButton)) { WalkYaw+=MX*.4f; WalkPitch=FMath::Clamp(WalkPitch+MY*.3f,-75.f,75.f); }
        const float Forward=int(IsInputKeyDown(EKeys::W))-int(IsInputKeyDown(EKeys::S));
        const float Side=int(IsInputKeyDown(EKeys::D))-int(IsInputKeyDown(EKeys::A));
        const FVector Move=FRotator(0,WalkYaw,0).RotateVector(FVector(Forward,Side,0)).GetSafeNormal();
        if (!Move.IsNearlyZero()) GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->Queue(
            {ECellAction::OperatorMove,0,CorePosition(Move*WalkSpeed*FMath::Min(Dt,.1f))});
    } else if (IsInputKeyDown(EKeys::RightMouseButton)) {
        float X,Y; GetInputMouseDelta(X,Y);
        if (CameraMode==0) { Yaw+=X*.4f; Pitch=FMath::Clamp(Pitch-Y*.3f,4.f,87.f); }
        else if (CameraMode==1) Focus+=FVector(Y,-X,0)*Distance*.001;
    }
    UpdateClaw();
    if (GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().workshop.enabled) ProcessStory();
    ToastTime=FMath::Max(0.f,ToastTime-Dt);
    UpdateView();
    ++Warmup;
    if (FParse::Param(FCommandLine::Get(),TEXT("RoboCellWorkshopCheck")) && Warmup>=2 && !WorkshopChecked)
        WorkshopChecked=StepWorkshopCheck();
    if (FParse::Param(FCommandLine::Get(),TEXT("RoboCellFactoryCheck")) && Warmup>=2 && !FactoryChecked) {
        // Runtime navmesh generation is asynchronous; wait for it (bounded) before path queries.
        // Runtime generation only starts after the first ticks, so "not building" on frame 2 means "not started".
        if ((Warmup>=240 && !UNavigationSystemV1::IsNavigationBeingBuilt(GetWorld())) || Warmup>=3600) {
            FactoryChecked=true;
            FPlatformMisc::RequestExitWithStatus(false,CheckFactory()?0:1);
        }
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("RoboCellPerf"))) UpdatePerf(Dt);
    if (FParse::Param(FCommandLine::Get(),TEXT("RoboCellDropCheck"))) {
        auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
        const auto& S=Sim->State();
        if (Warmup==2) {
            Sim->Queue({ECellAction::Auto});
        }
        if (Warmup>2 && (S.fsm.state==RoboCell::FSM_DONE || Warmup>=5000)) {
            const bool Success=S.enhancedPreset && S.arm.autoElbow && S.registryEnabled && S.sweptCollision && S.selfCollision && S.collisionCount==0 && S.physicalLandings==9 && S.wrongBinCount==0 &&
                S.bins[0].count==3 && S.bins[1].count==3 && S.bins[2].count==3 && Warmup<=4010;
            UE_LOG(LogTemp,Display,TEXT("ROBOCELL_CHAOS_CHECK pass=%d settled=%d bins=%d/%d/%d wrong=%d collisions=%d frames=%d state=%d"),
                Success,S.physicalLandings,S.bins[0].count,S.bins[1].count,S.bins[2].count,S.wrongBinCount,S.collisionCount,Warmup,S.fsm.state);
            FPlatformMisc::RequestExitWithStatus(false,Success?0:1);
        }
    }
    if (Warmup==2 && FParse::Param(FCommandLine::Get(),TEXT("RoboCellWorldCheck"))) CheckWorld();
    if (!Shot.IsEmpty() && !ShotRequested && Warmup>=90) Capture();
}
void ARoboCellPlayerController::Capture() {
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) return;
#endif
    FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/(FParse::Param(FCommandLine::Get(),TEXT("GameShot")) ? TEXT("docs/reviews/GATE-07") :
        FParse::Param(FCommandLine::Get(),TEXT("FactoryShot")) ? TEXT("docs/reviews/GATE-06") : FParse::Param(FCommandLine::Get(),TEXT("EnhancedShot")) ? TEXT("docs/reviews/GATE-05") : LabVisible ? TEXT("docs/reviews/GATE-04") : TEXT("docs/reviews/GATE-03")));
    IFileManager::Get().MakeDirectory(*Dir,true);
    FString File=Dir/(FPaths::GetBaseFilename(Shot)+TEXT(".png"));
    ShotRequested=true;
    FScreenshotRequest::OnScreenshotRequestProcessed().AddWeakLambda(this,[File](){
        FPlatformMisc::RequestExitWithStatus(false,IFileManager::Get().FileSize(*File)>0?0:1);
    });
    FScreenshotRequest::RequestScreenshot(File,false,false);
}
void ARoboCellPlayerController::CheckWorld() {
    using namespace RoboCell;
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    const auto& S=Sim->State();
    Press("J1"); Press("More"); Sim->Advance(1);
    bool Manual=S.arm.theta[J_BASE]==2;
    Press("Mode"); Sim->Advance(1);
    Sim->Queue({ECellAction::Target,0,{2.6f,.16f,0}});
    Sim->Advance(240);
    bool IK=(S.pose.tip-Vec3(2.6f,.16f,0)).length()<1.e-3f;
    Sim->Queue({ECellAction::Target,0,{10,.5f,0}}); Sim->Advance(1);
    bool Rejected=S.message.find("unreachable")!=std::string::npos;
    auto First=partGraspPoint(S.parts[0]);
    Sim->Queue({ECellAction::Target,0,First}); Sim->Advance(240);
    Press("Grip"); Sim->Advance(1);
    bool Grip=S.arm.heldPart==0;
    Press("Grip"); Sim->Advance(1);
    Grip=Grip && S.arm.heldPart==-1;
    Press("Reset"); Sim->Advance(1); Press("Auto"); Sim->Advance(3000);
    int Sorted=0,Views=0,Bins=0;
    for (auto& P:S.parts) {
        auto& B=S.bins[P.colorIndex];
        if (P.state==PART_BIN && FMath::Abs(P.pos.x-B.pos.x)<.42f && FMath::Abs(P.pos.z-B.pos.z)<.42f) ++Sorted;
    }
    for (TActorIterator<ARoboCellArm> It(GetWorld());It;++It) It->Refresh();
    for (TActorIterator<ARoboCellPart> It(GetWorld());It;++It)
        if (It->GetActorLocation().Equals(CellPosition(S.parts[It->Index].pos),.001)) ++Views;
    for (TActorIterator<ARoboCellBin> It(GetWorld());It;++It)
        if (It->MatchingPartsInside()==3) ++Bins;
    bool Success=Manual && IK && Rejected && Grip && Sorted==9 && Views==9 && Bins==3 && S.collisionCount==0;
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_WORLD_CHECK manual=%d ik=%d unreachable=%d grip=%d sorted=%d views=%d bins=%d collisions=%d"),Manual,IK,Rejected,Grip,Sorted,Views,Bins,S.collisionCount);
    Press("Reset"); Sim->Advance(1); Press("Auto"); Sim->Advance(12);
    const int Pending=S.fsm.state;
    const unsigned BeforeEntry=S.beepSerial;
    for (int I=0;I<12;++I) Press("West");
    for (int I=0;I<10;++I) Press("North");
    Sim->Advance(1);
    const auto Tip=S.pose.tip;
    const auto Beeps=S.beepSerial;
    Sim->Advance(90);
    bool Halt=S.arm.halted && S.fsm.state==FSM_HALT && S.fsm.resumeState==Pending &&
        (S.pose.tip-Tip).length()<1.e-6f && S.beepSerial==Beeps && Beeps==BeforeEntry+1;
    for (int I=0;I<12;++I) Press("East");
    Sim->Advance(12);
    bool Resume=!S.arm.halted && S.fsm.state!=FSM_HALT && (S.pose.tip-Tip).length()>1.e-4f;
    Press("Patrol"); Sim->Advance(1);
    bool Patrol=S.op.patrol;
    Press("East"); Sim->Advance(1); Patrol=Patrol && !S.op.patrol;
    Press("Reset"); Sim->Advance(1); Press("J1"); Press("Record"); Press("More"); Press("Record");
    Sim->Advance(1); Press("Less"); Press("Playback"); Sim->Advance(240);
    bool Teach=S.teach.waypoints.size()==2 && !S.teach.playing && S.arm.theta[J_BASE]==2;
    Press("Clear"); Sim->Advance(1); Teach=Teach && S.teach.waypoints.empty();
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_SAFETY_CHECK halt=%d resume=%d patrol=%d teach=%d"),Halt,Resume,Patrol,Teach);
    Press("Reset"); Sim->Advance(1);
    Press("ConfiguredLimits"); Sim->Advance(1);
    bool LimitSwitch=S.arm.useConfiguredLimits;
    Press("ConfiguredLimits"); Sim->Advance(1);
    LimitSwitch=LimitSwitch && !S.arm.useConfiguredLimits;
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_LIMITS_CHECK toggle=%d"),LimitSwitch);
    auto TimeSort=[&]() {
        Press("Reset"); Sim->Advance(1);
        const int InitialCollisions=S.collisionCount;
        Press("Auto");
        int Ticks=0;
        do { Sim->Advance(1); ++Ticks; } while (S.fsm.state!=FSM_DONE && Ticks<6000);
        for (const auto& Bin:S.bins) if (Bin.count!=3) return -1;
        return S.fsm.state==FSM_DONE && S.collisionCount==InitialCollisions ? Ticks : -1;
    };
    const int ClassicTicks=TimeSort();
    Press("Reset"); Sim->Advance(1);
    Press("ConfiguredLimits"); Press("Profile"); Sim->Advance(1);
    Sim->Queue({ECellAction::Speed,50}); Sim->Advance(1);
    const bool Speed=S.arm.boundedMotion && S.arm.speedOverride==.5f;
    Sim->Queue({ECellAction::Speed,100}); Sim->Advance(1);
    const int TrapezoidTicks=TimeSort();
    Press("Reset"); Sim->Advance(1); Press("Profile"); Sim->Advance(1);
    const int SCurveTicks=TimeSort();
    LabVisible=true;
    Press("Reset"); Sim->Advance(1); Press("Conveyor"); Sim->Advance(1);
    const bool Feeding=S.feed.enabled;
    Press("Energy"); Sim->Advance(1);
    const int FeedTicks=TimeSort();
    const bool Conveyor=Feeding && FeedTicks>0 && FeedTicks<=ClassicTicks*1.5 && S.feed.scannedColour>=0 && S.energy.total>0;
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_FEED_CHECK pass=%d ticks=%d"),Conveyor,FeedTicks);
    Press("Reset"); Sim->Advance(1);
    Sim->Queue({ECellAction::InjectFault,int(CellFault::Jam)}); Press("Auto"); Sim->Advance(3);
    bool FaultRecovery=S.feed.active==CellFault::Jam && S.fsm.state==FSM_FAULT;
    Press("ClearFault"); Sim->Advance(180);
    FaultRecovery=FaultRecovery && S.feed.active==CellFault::None && S.fsm.state!=FSM_FAULT;
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_FAULT_CHECK recovery=%d"),FaultRecovery);
    Press("Reset"); Sim->Advance(1); Press("Conveyor"); Sim->Advance(1);
    Press("Reset"); Sim->Advance(1); Press("PoseWarnings"); Press("AutoElbow"); Sim->Advance(1);
    const bool Assist=S.arm.warnNearLimits && S.arm.autoElbow;
    Press("Elbow"); Sim->Advance(1);
    LabVisible=true;
    Press("Swept"); Press("Self"); Press("Registry"); Sim->Advance(1);
    auto* Obstacle=GetWorld()->SpawnActor<ARoboCellFixture>();
    Obstacle->Tags.Add(TEXT("RoboCell.Obstacle"));
    Obstacle->Shape(TEXT("Cube"),CellPosition(S.pose.tip),{10,10,10},FColor::White);
    Sim->Advance(1);
    bool Hits[3]; std::string Reason;
    const bool Registered=S.sweptCollision && S.selfCollision && S.registeredBoxes.size()==1 &&
        armPoseCollides(S,S.arm.theta,Hits,&Reason);
    Obstacle->Destroy(); Sim->Advance(1);
    Press("Feedback"); Press("Reset"); Sim->Advance(1); UpdateContactFeedback(0);
    Press("J2"); for (int I=0;I<14;++I) Press("Less"); Sim->Advance(60);
    UpdateContactFeedback(1.f/60); UpdateContactFeedback(1.f/60);
    const bool Feedback=ContactBurst!=nullptr && ContactPulses==1 && PulseRemaining>0;
    Press("TwoTier"); Press("Interlocks"); Press("LogEvents"); Sim->Advance(1);
    Press("Emergency"); Sim->Advance(1); Press("Resume"); Sim->Advance(1);
    bool GuardCheck=S.arm.halted && S.guards.emergency==StopStage::Pressed;
    Press("ReleaseStop"); Press("Acknowledge"); Press("Resume"); Sim->Advance(1);
    GuardCheck=GuardCheck && !S.arm.halted && !S.guards.events.empty();
    Press("Door"); Sim->Advance(1); GuardCheck=GuardCheck && S.arm.halted;
    Press("Door"); Sim->Advance(1);
    Sim->Queue({ECellAction::OperatorMove,0,{-1.5f,0,-3.5f}}); Sim->Advance(1);
    GuardCheck=GuardCheck && S.guards.curtainBroken && S.arm.halted;
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_GUARDS_CHECK reset_door_curtain=%d"),GuardCheck);
    const bool Motion=GuardCheck && Feedback && Registered && S.registeredBoxes.empty() && Assist && !S.arm.autoElbow && Speed && ClassicTicks>0 && TrapezoidTicks>0 && SCurveTicks>0 &&
        TrapezoidTicks<=ClassicTicks*1.5 && SCurveTicks<=ClassicTicks*1.5;
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_MOTION_CHECK pass=%d classic=%d trapezoid=%d scurve=%d"),Motion,ClassicTicks,TrapezoidTicks,SCurveTicks);
    const bool TeachProgram=CheckTeachProgram();
    const bool TelemetryExport=CheckTelemetry();
    const bool Replayed=CheckReplay();
    FPlatformMisc::RequestExitWithStatus(false,(Success && Halt && Resume && Patrol && Teach && LimitSwitch && Motion && Conveyor && FaultRecovery &&
        TeachProgram && TelemetryExport && Replayed)?0:1);
}
// Phase 6 factory check (L_Factory_Persistent, NullRHI). Environment obstacles are registered into
// Core collision and stay outside the arm's reach envelope (fence beyond the restricted space); an
// object left inside the cell blocks the arm; a prop swap replaces one prop id end to end; the
// operator can path on the navmesh to every interior zone (docs/06 A-I, F is overhead-only).
bool ARoboCellPlayerController::CheckFactory() {
    using namespace RoboCell;
    UWorld* World=GetWorld();
    auto* Sim=World->GetSubsystem<URoboCellSimSubsystem>();
    const auto& S=Sim->State();
    int Environments=0, Instances=0;
    TArray<FBox> Expected;
    const UEnvironmentLayoutAsset* Campus=nullptr;
    for (TActorIterator<ARoboCellEnvironment> It(World);It;++It) {
        if (!It->Layout) continue;
        ++Environments; Instances+=It->InstanceCount;
        if (!It->Layout->Obstacles.IsEmpty()) Campus=It->Layout;
        for (const FBox& Box:It->Layout->Obstacles) Expected.Add(Box.TransformBy(It->GetActorTransform()));
    }
    LabVisible=true;
    if (!S.registryEnabled) Press("Registry");
    Sim->Advance(1);
    int Registered=0;
    double Clearance=TNumericLimits<double>::Max();
    const Vec3 Shoulder=S.pose.shoulder;
    const float Reach=S.arm.L1+S.arm.L2+S.arm.L3;
    for (const FBox& Box:Expected) {
        const Vec3 Centre=CorePosition(Box.GetCenter());
        for (const auto& R:S.registeredBoxes) {
            if ((R.c-Centre).length()>.02f) continue;
            ++Registered;
            const float Dx=FMath::Max(std::abs(Shoulder.x-R.c.x)-R.h.x,0.f);
            const float Dy=FMath::Max(std::abs(Shoulder.y-R.c.y)-R.h.y,0.f);
            const float Dz=FMath::Max(std::abs(Shoulder.z-R.c.z)-R.h.z,0.f);
            Clearance=FMath::Min(Clearance,double(FMath::Sqrt(Dx*Dx+Dy*Dy+Dz*Dz)-Reach));
            break;
        }
    }
    const double ClearanceCm=Clearance*Frames{}.LegacyUnitToCm;
    // A crate left at the tool tip must stop a joint step; removing it frees the arm.
    Press("J1"); Sim->Advance(1);
    auto* Crate=World->SpawnActor<ARoboCellFixture>();
    Crate->Tags.Add(TEXT("RoboCell.Obstacle"));
    Crate->Shape(TEXT("Cube"),CellPosition(S.pose.tip),{30,30,30},FColor(173,132,86));
    const float Before=S.arm.theta[J_BASE];
    Press("More"); Sim->Advance(1);
    const bool Blocked=S.arm.theta[J_BASE]==Before && S.arm.linkHit[2];
    Crate->Destroy(); Sim->Advance(1);
    Press("More"); Sim->Advance(1);
    const bool Released=S.arm.theta[J_BASE]!=Before;
    // Swap one prop id through a fresh environment actor: cartons become a 1 cm engine cube that must be
    // fitted back to the carton size with its own material, and the tape strips are hidden.
    bool Swapped=false;
    if (Campus) {
        auto* Layout=NewObject<UEnvironmentLayoutAsset>(this);
        auto* Swaps=NewObject<UPropSwapTable>(Layout);
        UStaticMesh* Art=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/EngineMeshes/s_cube_1cm.s_cube_1cm"));
        Swaps->Meshes.Add(TEXT("carton"),Art);
        Swaps->Hidden.Add(TEXT("packing_tape"));
        Layout->Swaps=Swaps;
        TArray<const FFactoryBatch*> Cartons;  // one batch per carton material
        int CartonCount=0;
        for (TActorIterator<ARoboCellEnvironment> It(World);It;++It)
            if (It->Layout) for (const auto& Batch:It->Layout->Batches)
                if (Batch.PropId==TEXT("carton") || Batch.PropId==TEXT("packing_tape")) {
                    Layout->Batches.Add(Batch);
                    if (Batch.PropId==TEXT("carton")) { Cartons.Add(&Batch); CartonCount+=Batch.Instances.Num(); }
                }
        auto* Probe=World->SpawnActorDeferred<ARoboCellEnvironment>(ARoboCellEnvironment::StaticClass(),FTransform::Identity);
        Probe->Layout=Layout;
        Probe->FinishSpawning(FTransform::Identity);
        TInlineComponentArray<UInstancedStaticMeshComponent*> Groups;
        Probe->GetComponents(Groups);
        Swapped=Art && !Cartons.IsEmpty() && Groups.Num()==Cartons.Num() && Probe->InstanceCount==CartonCount;
        for (int I=0;Swapped && I<Groups.Num();++I) {
            FTransform First;
            Swapped=Groups[I]->GetStaticMesh()==Art && Groups[I]->GetInstanceTransform(0,First,true);
            const FBox Got=Swapped ? Art->GetBoundingBox().TransformBy(First) : FBox(ForceInit);
            // Component order is not guaranteed, so match each group to the carton batch it fits.
            bool Fitted=false;
            for (const FFactoryBatch* Carton:Cartons) {
                const FBox Want=Carton->Mesh->GetBoundingBox().TransformBy(Carton->Instances[0]);
                Fitted|=Groups[I]->GetMaterial(0)!=Carton->Material && Want.Min.Equals(Got.Min,.1) && Want.Max.Equals(Got.Max,.1);
            }
            if (Swapped && !Fitted) UE_LOG(LogTemp,Warning,TEXT("Swap fit: no carton batch matches %s"),*Got.ToString());
            Swapped=Swapped && Fitted;
        }
        Probe->Destroy();
    }
    // Operator reachability on the navmesh. B is the loading side of the feed, outside the north fence:
    // inside the fence the strip east of the guard station is cut off (BACKLOG: align safety devices).
    struct FZone { const TCHAR* Name; FVector Point; };
    const FZone Zones[]={{TEXT("A_cell"),{-300,-290,-125}},{TEXT("B_feed_loading"),{0,420,-125}},{TEXT("C_hall"),{0,-900,-125}},
        {TEXT("D_neighbours"),{-900,-150,-125}},{TEXT("E_storage"),{-1325,-940,-125}},{TEXT("G_control_room"),{-1000,1020,166}},
        {TEXT("H_dock"),{1800,0,-125}},{TEXT("I_training"),{1090,1060,-125}}};
    const FVector Start=CellPosition(S.op.pos);
    auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
    FNavLocation StartOnMesh;
    const bool StartProjected=Nav && Nav->ProjectPointToNavigation(Start,StartOnMesh,FVector(50,50,120));
    const auto* Mesh=Nav?Cast<ARecastNavMesh>(Nav->GetDefaultNavDataInstance()):nullptr;
    UE_LOG(LogTemp,Display,TEXT("Factory navigation: tiles=%d start_projected=%d building=%d frames=%d"),
        Mesh?Mesh->GetNumActiveTiles():-1,StartProjected,UNavigationSystemV1::IsNavigationBeingBuilt(World),Warmup);
    int Reachable=0;
    FString Missing;
    for (const auto& Zone:Zones) {
        UNavigationPath* Path=UNavigationSystemV1::FindPathToLocationSynchronously(World,Start,Zone.Point);
        if (Path && Path->IsValid() && !Path->IsPartial()) ++Reachable;
        else Missing+=FString(Zone.Name)+TEXT(" ");
    }
    const int ZoneCount=UE_ARRAY_COUNT(Zones);
    const bool Pass=Environments>=4 && Instances>1000 && Expected.Num()>0 && Registered==Expected.Num() && Clearance>0 &&
        Blocked && Released && Swapped && Reachable==ZoneCount;
    if (!Missing.IsEmpty()) UE_LOG(LogTemp,Warning,TEXT("Unreachable factory zones: %s"),*Missing);
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_FACTORY_CHECK pass=%d environments=%d instances=%d obstacles=%d/%d clearance_cm=%.0f blocked=%d released=%d swap=%d zones=%d/%d"),
        Pass,Environments,Instances,Registered,Expected.Num(),ClearanceCm,Blocked,Released,Swapped,Reachable,ZoneCount);
    return Pass;
}
// GPU frame timing for docs/10 (-RoboCellPerf, real RHI). Starts Auto, skips warm-up, samples 900 frames.
void ARoboCellPlayerController::UpdatePerf(float Dt) {
    constexpr int Settle=300, Samples=900;
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    if (Warmup==Settle/2) Sim->Queue({ECellAction::Auto});
    if (Warmup==Settle && FParse::Param(FCommandLine::Get(),TEXT("PerfProfile"))) GEngine->Exec(GetWorld(),TEXT("ProfileGPU"));
    if (Warmup<=Settle || PerfFrameMs.Num()>=Samples) return;
    PerfFrameMs.Add(Dt*1000);
    PerfGameMs.Add(FPlatformTime::ToMilliseconds(GGameThreadTime));
    PerfRenderMs.Add(FPlatformTime::ToMilliseconds(GRenderThreadTime));
    PerfGpuMs.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
    if (PerfFrameMs.Num()<Samples) return;
    auto Mean=[](const TArray<float>& V) { double Sum=0; for (float X:V) Sum+=X; return V.IsEmpty()?0.:Sum/V.Num(); };
    TArray<float> Sorted=PerfFrameMs;
    Sorted.Sort();
    const double P95=Sorted[FMath::Min(Sorted.Num()-1,int(Sorted.Num()*.95))];
    // Core step cost: 600 fixed steps of a copy of the live state (arm, collision, safety, feed, score).
    RoboCell::App Copy=Sim->State();
    const double T0=FPlatformTime::Seconds();
    for (int I=0;I<600;++I) RoboCell::updateSimulation(Copy,1.f/60);
    const double CoreMs=(FPlatformTime::Seconds()-T0)*1000/600;
    const double FrameMs=Mean(PerfFrameMs);
    const int32 ResX=GSystemResolution.ResX, ResY=GSystemResolution.ResY;
    const bool Pass=1000/FrameMs>=30 && CoreMs<1;
    auto Var=[](const TCHAR* Name) { auto* V=IConsoleManager::Get().FindConsoleVariable(Name); return V?V->GetString():FString(TEXT("?")); };
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_PERF_SETTINGS sg.ResolutionQuality=%s r.ScreenPercentage=%s sg.ShadowQuality=%s r.Shadow.Virtual.Enable=%s r.DynamicGlobalIlluminationMethod=%s r.AntiAliasingMethod=%s"),
        *Var(TEXT("sg.ResolutionQuality")),*Var(TEXT("r.ScreenPercentage")),*Var(TEXT("sg.ShadowQuality")),*Var(TEXT("r.Shadow.Virtual.Enable")),
        *Var(TEXT("r.DynamicGlobalIlluminationMethod")),*Var(TEXT("r.AntiAliasingMethod")));
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_PERF pass=%d res=%dx%d fps=%.1f frame_ms=%.2f p95_ms=%.2f game_ms=%.2f render_ms=%.2f gpu_ms=%.2f core_step_ms=%.4f frames=%d"),
        Pass,ResX,ResY,1000/FrameMs,FrameMs,P95,Mean(PerfGameMs),Mean(PerfRenderMs),Mean(PerfGpuMs),CoreMs,PerfFrameMs.Num());
    FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);
}
// Teach 2.0 in the running world: edit, rename, persist (JSON + SaveGame), loop playback, ghost.
bool ARoboCellPlayerController::CheckTeachProgram() {
    using namespace RoboCell;
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    const auto& S=Sim->State();
    LabVisible=true;
    Press("Reset"); Press("Clear"); Sim->Advance(1);
    Press("J1"); Press("Record"); Press("More"); Press("Record"); Press("More"); Press("Record"); Sim->Advance(1);
    Sim->Queue({ECellAction::TeachSelect,-1}); Sim->Queue({ECellAction::TeachDelete});
    Sim->Queue({ECellAction::TeachLoops,1}); Sim->Queue({ECellAction::TeachSpeed,-2});
    RoboCellRename(TEXT("Smoke Run"));
    Sim->Advance(1);
    const bool Edit=S.teach.waypoints.size()==2 && S.teach.waypoints[1][J_BASE]==4 && S.teach.loops==2 &&
        S.teach.speed==.5f && S.teach.name=="Smoke Run";
    const FString File=FPaths::ProjectSavedDir()/TEXT("Programs/Smoke Run.json");
    const FString Slot=ProgramSlotName(S.teach);
    Press("SaveProgram"); Press("Clear"); Press("LoadProgram"); Sim->Advance(1);
    bool Persist=FPaths::FileExists(File) && UGameplayStatics::DoesSaveGameExist(Slot,0) &&
        S.teach.waypoints.size()==2 && S.teach.loops==2 && S.teach.speed==.5f;
    IFileManager::Get().Delete(*File);
    Press("Clear"); Press("LoadProgram"); Sim->Advance(1);
    Persist=Persist && S.teach.waypoints.size()==2;   // read back from the SaveGame slot
    UGameplayStatics::DeleteGameInSlot(Slot,0);
    Press("Ghost"); Sim->Advance(1);
    bool Ghost=false;
    for (TActorIterator<ARoboCellArm> It(GetWorld());It;++It) { It->Refresh(); Ghost=It->GhostVisible(); }
    Press("Ghost"); Sim->Advance(1);
    for (TActorIterator<ARoboCellArm> It(GetWorld());It;++It) { It->Refresh(); Ghost=Ghost && !It->GhostVisible(); }
    Press("Playback");
    int Moves=0, Last=-1, Ticks=0;
    do {
        Sim->Advance(1); ++Ticks;
        if (S.teach.index!=Last) { ++Moves; Last=S.teach.index; }
    } while ((S.teach.playing || S.arm.moving) && Ticks<4000);
    const bool Playback=!S.teach.playing && S.arm.theta[J_BASE]==4 && Moves>=4;
    Sim->Queue({ECellAction::TeachRename,0,{},TEXT("Classic")}); Press("Clear"); Press("Reset"); Sim->Advance(1);
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_TEACH_CHECK edit=%d persist=%d ghost=%d playback=%d"),Edit,Persist,Ghost,Playback);
    bool Puzzles=true;
    for (int Level:{1,2}) {
        Sim->Queue({ECellAction::Puzzle,Level}); Sim->Advance(1);
        const float Base=S.arm.theta[J_BASE];
        Press("Auto"); Press("Mode"); Press("More"); Press("Record"); Press("Playback"); Sim->Advance(100);
        Puzzles=Puzzles && !S.puzzle.complete && !S.fsm.running && S.arm.theta[J_BASE]==Base+2;
        Press("Clear"); Sim->Advance(1);
        for (float Target:S.puzzle.targets) {
            const int Delta=FMath::RoundToInt((Target-S.puzzle.draft[J_BASE])/2);
            for (int I=0;I<FMath::Abs(Delta);++I) Press(Delta>0?"More":"Less");
            Press("Record"); Sim->Advance(1);
        }
        Puzzles=Puzzles && S.arm.theta[J_BASE]==Base+2;
        Press("Playback"); Sim->Advance(500);
        Puzzles=Puzzles && S.puzzle.level==Level && S.puzzle.complete;
        Sim->Queue({ECellAction::Puzzle}); Sim->Advance(1);
        Puzzles=Puzzles && !S.puzzle.level && S.teach.waypoints.empty();
    }
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_PROGRAM_PUZZLES pass=%d"),Puzzles);
    return Edit && Persist && Ghost && Playback && Puzzles;
}
bool ARoboCellPlayerController::CheckTelemetry() {
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    const auto& S=Sim->State();
    Sim->Queue({ECellAction::TelemetryExport}); Sim->Advance(1);
    bool Pass=Sim->LastTelemetryFile.IsEmpty();   // nothing recorded yet, nothing written
    Sim->Queue({ECellAction::Telemetry}); Press("Auto"); Sim->Advance(600);
    Sim->Queue({ECellAction::TelemetryExport}); Sim->Advance(1);
    TArray<FString> Rows;
    Pass=Pass && S.telemetry.enabled && FFileHelper::LoadFileToStringArray(Rows,*Sim->LastTelemetryFile) &&
        Rows.Num()==601 && Rows[0].StartsWith(TEXT("step,time_s,Base yaw")) &&
        Rows.ContainsByPredicate([](const FString& Row){return Row.Contains(TEXT("\"state "));});
    if (!Sim->LastTelemetryFile.IsEmpty()) IFileManager::Get().Delete(*Sim->LastTelemetryFile);
    Sim->Queue({ECellAction::Telemetry}); Press("Auto"); Press("Reset"); Sim->Advance(1);
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_TELEMETRY_CHECK pass=%d rows=%d"),Pass,Rows.Num());
    return Pass;
}
// Record an Enhanced segment (conveyor, traffic, two-tier zone, jam + recovery, operator moves),
// then play it back twice and require the identical final state hash both times.
bool ARoboCellPlayerController::CheckReplay() {
    using namespace RoboCell;
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    auto* Replay=GetWorld()->GetSubsystem<URoboCellReplaySubsystem>();
    const auto& S=Sim->State();
    LabVisible=true;
    Press("Reset"); Sim->Advance(1);
    if (!S.feed.enabled) { Press("Conveyor"); Sim->Advance(1); }
    const uint64 Initial=stateHash(S);
    ToggleReplayRecording();
    Press("Traffic"); Press("Traffic"); Press("TwoTier"); Press("Auto"); Sim->Advance(300);
    Sim->Queue({ECellAction::InjectFault,int(CellFault::Jam)}); Sim->Advance(120);
    Press("ClearFault"); Sim->Advance(200);
    for (int I=0;I<6;++I) Press("West");
    Sim->Advance(240);
    for (int I=0;I<6;++I) Press("East");
    Sim->Advance(600);
    ToggleReplayRecording();
    const uint64 Recorded=stateHash(S);
    bool Pass=Replay->HasRecording() && Replay->RecordedHash()==Recorded && Recorded!=Initial && Replay->LengthSteps()>1400;
    int Matches=0;
    for (int Run=0;Run<2;++Run) {
        ToggleReplayPlayback();
        Press("Zone");   // live input during playback must be ignored
        Sim->Advance(int(Replay->LengthSteps())+5);
        if (Replay->LastResult()==URoboCellReplaySubsystem::EResult::Matched && Replay->PlayedHash()==Recorded && Replay->PlayedScore()==Replay->RecordedScore()) ++Matches;
    }
    Pass=Pass && Matches==2 && S.set.safetyEnabled;
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_REPLAY_CHECK pass=%d matches=%d steps=%lld hash=%016llx"),Pass,Matches,Replay->LengthSteps(),Recorded);
    return Pass;
}
void ARoboCellHUD::DrawHUD() {
    Super::DrawHUD();
    if (!Canvas) return;
    auto* PC=Cast<ARoboCellPlayerController>(PlayerOwner);
    if (!PC) return;
    if (PC->Stereo && PC->Eyes.Num()==2) {
        for (int I=0;I<2;++I) DrawTexture(PC->Eyes[I]->TextureTarget,Canvas->ClipX*.5f*I,0,Canvas->ClipX*.5f,Canvas->ClipY,0,0,1,1,FLinearColor::White,BLEND_Opaque);
    }
    auto& S=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State();
    if (FParse::Param(FCommandLine::Get(),TEXT("NoHud"))) return;   // review shots of the world alone
    if (S.workshop.enabled && !PC->LabVisible) { DrawWorkshop(S,PC); return; }
    const TCHAR* Modes[]={TEXT("Manual"),TEXT("IK"),TEXT("Auto")};
    const TCHAR* Cameras[]={TEXT("Orbit"),TEXT("Top"),TEXT("Gripper")};
    auto Ink=FLinearColor::White;
    DrawRect(FLinearColor(.016f,.031f,.036f,.9f),20,18,318,80);
    DrawRect(FLinearColor(.98f,.46f,.07f),20,18,4,80);
    DrawText(TEXT("ROBOCELL   /   OPERATOR ACADEMY"),Ink,36,27,nullptr,1.1f);
    DrawText(FString::Printf(TEXT("%s    /    %s    /    %s"),Modes[S.arm.mode],Cameras[PC->CameraMode],UTF8_TO_TCHAR(RoboCell::fsmStateName(S.fsm.state))),Ink,36,57);
    float Y=Canvas->ClipY-60;
    DrawRect(FLinearColor(.016f,.031f,.036f,.88f),20,Y,Canvas->ClipX-40,42);
    DrawText(S.puzzle.level?TEXT("C  Camera     RMB  Orbit     Shift+T  Replace waypoint     Shift+U  Delete waypoint"):TEXT("M  Mode     Space  Auto     C  Camera     RMB  Orbit     1-5  Joint     Arrows  Move     G  Gripper     E  Elbow"),Ink,34,Y+12);
    FString Status=S.messageTime>0?FString(UTF8_TO_TCHAR(S.message.c_str())):
        FString::Printf(TEXT("%s   %.2f"),UTF8_TO_TCHAR(RoboCell::JOINT_NAMES[S.arm.selectedJoint]),S.arm.theta[S.arm.selectedJoint]);
    DrawText(Status,Ink,34,Y-28);
    if (S.arm.warnNearLimits) {
        const auto Warning=RoboCell::poseWarning(S.arm,S.arm.warningDegrees);
        if (!Warning.empty()) DrawText(UTF8_TO_TCHAR(Warning.c_str()),FLinearColor::Yellow,340,75);
    }
    if (PC->LabVisible) {
        DrawLab(S);
        if (S.puzzle.level) {
            FString Route;
            for (float Target:S.puzzle.targets) Route+=FString::Printf(TEXT("  %.0f"),Target);
            const float Top=132;
            const float Left=Canvas->ClipX*.5f-245;
            DrawRect(FLinearColor(.02f,.04f,.05f,.95f),Left,Top,490,55);
            DrawText(FString::Printf(TEXT("Program %d  |  Base route%s  |  Ghost %.0f"),S.puzzle.level,*Route,S.puzzle.draft[0]),FLinearColor::White,Left+8,Top+4);
            DrawText(S.puzzle.complete?TEXT("Route complete. Ctrl+Q returns to Lab."):TEXT("Arrows edit ghost   T records   Y runs   U clears   Ctrl+Q exits"),FLinearColor::White,Left+8,Top+26);
        }
        const TCHAR* Cost[]={TEXT("individual actors"),TEXT("instanced mesh"),TEXT("merged mesh")};
        DrawRect(FLinearColor(.016f,.031f,.036f,.92f),20,401,272,215);
        DrawText(FString::Printf(TEXT("%s  /  %.1f fps"),Cost[PC->StressMode],1.f/FMath::Max(GetWorld()->GetDeltaSeconds(),.0001f)),Ink,32,409);
        DrawText(PC->Stress?TEXT("225 extra pyramids"):TEXT("S  Add 225 pyramids"),Ink,32,431);
        DrawText(TEXT("N  Submission    D  Depth    P  Pick IDs"),Ink,32,453);
        DrawText(PC->TwoSided?TEXT("X  Faces: both sides"):TEXT("X  Faces: front only"),Ink,32,475);
        const auto& Arm=S.arm;
        const TCHAR* Profile=!Arm.boundedMotion?TEXT("Classic"):Arm.profile==RoboCell::MotionProfile::SCurve?
            TEXT("S-curve"):Arm.profile==RoboCell::MotionProfile::Trapezoidal?TEXT("Trapezoidal"):TEXT("Smoothstep");
        DrawText(FString::Printf(TEXT("F6  %s     Speed %.0f%%"),Profile,Arm.speedOverride*100),Ink,32,542);
        DrawText(FString::Printf(TEXT("Peak  %.0f deg/s    %.0f deg/s²"),Arm.peakVelocity*Arm.speedOverride,
            Arm.peakAcceleration*Arm.speedOverride*Arm.speedOverride),Ink,32,564);
        DrawRect(FLinearColor(.28f,.33f,.34f),32,597,244,8);
        DrawRect(FLinearColor(.98f,.46f,.07f),32+240*(Arm.speedOverride-.1f)/.9f,593,4,16);
        DrawText(S.arm.useConfiguredLimits?TEXT("F4  Enhanced joint limits"):TEXT("F4  Classic joint limits"),Ink,32,519);
        DrawText(TEXT("F2  Line    F3  Clip    V  Stereo"),Ink,32,497);
    }
    if (S.energy.enabled || S.guards.bypass || S.shiftScore.incidents) DrawText(FString::Printf(TEXT("Training score   %d"),S.shiftScore.total(S)),Ink,610,18);
    if (S.energy.enabled) DrawText(FString::Printf(TEXT("Energy proxy   %.2f"),S.energy.total),Ink,355,18);
    if (PC->LabVisible && S.feed.enabled)
        DrawText(FString::Printf(TEXT("Tab  %s    F12  Inject    Backspace  Recover"),
            UTF8_TO_TCHAR(RoboCell::faultName(RoboCell::CellFault(PC->SelectedFault)))),Ink,355,64);
    if (S.feed.enabled) {
        const TCHAR* Colours[]={TEXT("Red"),TEXT("Green"),TEXT("Blue")};
        const TCHAR* Reading=!S.feed.scan?TEXT("Disabled"):S.feed.scannedColour<0?TEXT("Waiting"):Colours[S.feed.scannedColour];
        DrawText(FString::Printf(TEXT("Conveyor    /    Vision: %s"),Reading),Ink,355,42);
    }
    float X=Canvas->ClipX-212;
    DrawRect(FLinearColor(.016f,.031f,.036f,.9f),X,18,192,83);
    DrawText(S.arm.halted?TEXT("SAFETY STOP"):S.set.safetyEnabled?TEXT("ZONE CLEAR"):TEXT("ZONE DISABLED"),
        S.arm.halted?FLinearColor(1,.35f,.25f):Ink,X+12,26);
    if (S.guards.twoTier || S.guards.interlocks || S.guards.logging || S.guards.emergency!=RoboCell::StopStage::Ready) {
        const TCHAR* Signals[]={TEXT("Run"),TEXT("Slow"),TEXT("Stop"),TEXT("Acknowledge")};
        DrawRect(FLinearColor(.016f,.031f,.036f,.94f),X,103,192,54);
        DrawText(FString::Printf(TEXT("Stack light   %s"),Signals[int(S.guards.light)]),Ink,X+12,108);
        if (!S.guards.events.empty()) {
            const auto& Event=S.guards.events.back();
            DrawText(FString::Printf(TEXT("%.1fs  %s"),Event.tick/60.,UTF8_TO_TCHAR(RoboCell::safetyEventName(Event.event))),Ink,X+12,131);
        }
    }
    if (PC->LabVisible) {
        const auto& T=S.teach;
        const auto* Replay=GetWorld()->GetSubsystem<URoboCellReplaySubsystem>();
        const auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
        FString ReplayLine=TEXT("Ctrl+R  Record replay");
        if (Replay->Mode()==URoboCellReplaySubsystem::EMode::Recording)
            ReplayLine=FString::Printf(TEXT("REC  %.1f s"),Replay->Elapsed(*Sim)/60.);
        else if (Replay->Mode()==URoboCellReplaySubsystem::EMode::Playing)
            ReplayLine=FString::Printf(TEXT("Replay  %.0f%%"),100.*Replay->Elapsed(*Sim)/FMath::Max<int64>(1,Replay->LengthSteps()));
        else if (Replay->LastResult()!=URoboCellReplaySubsystem::EResult::None)
            ReplayLine=Replay->LastResult()==URoboCellReplaySubsystem::EResult::Matched?TEXT("Replay matched"):TEXT("Replay DIVERGED");
        else if (Replay->HasRecording()) ReplayLine=TEXT("Ctrl+Space  Play replay");
        const float Top=163;
        DrawRect(FLinearColor(.016f,.031f,.036f,.94f),X,Top,192,126);
        DrawText(FString::Printf(TEXT("Program  %s"),UTF8_TO_TCHAR(T.name.c_str())),Ink,X+12,Top+6);
        DrawText(T.waypoints.empty()?FString(TEXT("T  Record waypoint")):
            FString::Printf(TEXT("Point %d/%d%s"),T.selected+1,int(T.waypoints.size()),T.playing?TEXT("  playing"):TEXT("")),Ink,X+12,Top+26);
        DrawText(FString::Printf(TEXT("Loops %d   Speed %.0f%%"),T.loops,T.speed*100),Ink,X+12,Top+46);
        DrawText(S.puzzle.level?TEXT("Ghost editor active"):T.preview?TEXT("Q  Ghost shown"):TEXT("Q  Ghost hidden"),Ink,X+12,Top+66);
        DrawText(S.telemetry.enabled?FString::Printf(TEXT("Telemetry  %d samples"),int(S.telemetry.size())):
            FString(TEXT("Ctrl+T  Telemetry off")),Ink,X+12,Top+86);
        DrawText(ReplayLine,Replay->LastResult()==URoboCellReplaySubsystem::EResult::Diverged?FLinearColor(1,.35f,.25f):Ink,X+12,Top+106);
    }
    DrawText(FString::Printf(TEXT("Contact  %.1f N"),S.force.smooth),Ink,X+12,49);
    DrawRect(FLinearColor(.2f,.24f,.25f),X+12,77,168,8);
    float RGB[3]; RoboCell::forceColour(S.force,RGB);
    DrawRect(FLinearColor(RGB[0],RGB[1],RGB[2]),X+12,77,168*FMath::Clamp(S.force.smooth/S.force.maxForce(),0.f,1.f),8);
}
// Order No. 1 HUD (docs/12): title, coins, the order ticket, tool, grip readout, workbench and the Program 001 note.
void ARoboCellHUD::DrawWorkshop(const RoboCell::App& S,ARoboCellPlayerController* PC) {
    using namespace RoboCell;
    const auto& W=S.workshop;
    const FLinearColor Ink=FLinearColor::White, Panel(.016f,.031f,.036f,.9f), Amber(.98f,.62f,.16f), Dim(.62f,.68f,.7f);
    const FLinearColor Print(FColor(28,30,44)), Faint(FColor(110,108,118));
    DrawRect(Panel,20,18,318,80);
    DrawRect(Amber,20,18,4,80);
    const UOrderNo1Data* Data=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->GameData();
    auto Title=[&](int Day) { return Data?Data->DayTitle(Day).ToString():FString::Printf(TEXT("Night %d"),Day); };
    const auto& Cycle=W.cycle;
    DrawText(TEXT("ORDER No. 1"),Ink,36,27,nullptr,1.25f);
    DrawText(FString::Printf(TEXT("%s    /    Coins  %d"),*Title(Cycle.day),W.coins),Ink,36,60);
    // Order ticket.
    float Y=112;
    const int Lines=[&]{ int N=0; for (int K=0;K<TOY_KINDS;++K) N+=W.order.need[K]>0; return N; }();
    const FString Shop=Data?Data->ShopName(W.order.shop).ToString():FString();
    DrawRect(FLinearColor(.95f,.92f,.84f,.95f),20,Y,268,62+22*Lines);
    DrawText(FString::Printf(TEXT("ORDER  #%d"),W.order.number),Print,32,Y+8,nullptr,1.05f);
    DrawText(FString::Printf(TEXT("box %d of %d"),FMath::Min(Cycle.ordersToday+1,dayPlan(W).orders),dayPlan(W).orders),Faint,190,Y+11);
    DrawText(Shop,FLinearColor(FColor(112,92,76)),32,Y+32);
    Y+=56;
    for (int K=0;K<TOY_KINDS;++K) {
        if (!W.order.need[K]) continue;
        const bool Done=W.order.have[K]>=W.order.need[K];
        DrawText(FString::Printf(TEXT("%s  %d / %d   %s"),Done?TEXT("[x]"):TEXT("[ ]"),W.order.have[K],W.order.need[K],
            UTF8_TO_TCHAR(W.data.catalog.toys[K].name.c_str())),Done?FLinearColor(FColor(40,120,60)):Print,32,Y);
        Y+=22;
    }
    Y+=14;
    if (W.ordersDone>0)
        DrawText(FString::Printf(TEXT("Last box  %s  +%d"),W.lastStars==3?TEXT("***"):W.lastStars==2?TEXT("** "):TEXT("*  "),W.lastPayout),Dim,24,Y);
    // Tool and grip readout (right).
    const float X=Canvas->ClipX-262;
    DrawRect(Panel,X,18,242,106);
    DrawText(FString::Printf(TEXT("Tool   %s%s"),UTF8_TO_TCHAR(W.data.catalog.tool(W.tool).name.c_str()),W.padLevel?TEXT(" + pads"):TEXT("")),Ink,X+12,26);
    int Toy;
    const auto Grip=previewGrip(S,Toy);
    if (S.arm.heldPart>=0) DrawText(TEXT("Holding   Space to drop in the box"),Ink,X+12,50);
    else if (Cycle.phase!=DayPhase::Shift) DrawText(Cycle.phase==DayPhase::Morning?TEXT("Morning"):TEXT("Evening"),Dim,X+12,50);
    else if (Toy>=0) {
        const TCHAR* Word=Grip.outcome==GripOutcome::Secure?TEXT("secure"):Grip.outcome==GripOutcome::Wobbly?TEXT("wobbly"):TEXT("will slip");
        const FLinearColor C=Grip.outcome==GripOutcome::Secure?FLinearColor(.3f,.9f,.45f):Grip.outcome==GripOutcome::Wobbly?Amber:FLinearColor(1,.35f,.25f);
        DrawText(FString::Printf(TEXT("Grip  %d%%  %s"),FMath::RoundToInt(Grip.quality*100),Word),C,X+12,50);
        DrawText(FString::Printf(TEXT("centre %d%%   angle %d%%   tool %d%%"),FMath::RoundToInt(Grip.centre*100),
            FMath::RoundToInt(Grip.alignment*100),FMath::RoundToInt(Grip.fit*100)),Dim,X+12,72);
    } else DrawText(TEXT("Move over a toy"),Dim,X+12,50);
    DrawText(W.owned[int(Upgrade::VJaws)]?TEXT("T  Swap tool     B  Workbench"):TEXT("B  Workbench"),Dim,X+12,96);
    if (PC->ShopOpen) {
        DrawRect(Panel,X,130,242,30+28*int(Upgrade::Count));
        DrawText(TEXT("WORKBENCH"),Amber,X+12,136);
        for (int U=0;U<int(Upgrade::Count);++U)
            DrawText(W.owned[U]?FString::Printf(TEXT("%d  %s   owned"),U+1,UTF8_TO_TCHAR(W.data.upgrades[U].name.c_str())):
                !upgradeAvailable(W,Upgrade(U))?FString::Printf(TEXT("%d  %s   from %s"),U+1,UTF8_TO_TCHAR(W.data.upgrades[U].name.c_str()),*Title(W.data.upgrades[U].fromDay)):
                FString::Printf(TEXT("%d  %s   %d coins"),U+1,UTF8_TO_TCHAR(W.data.upgrades[U].name.c_str()),W.data.upgrades[U].cost),
                W.owned[U]||(upgradeAvailable(W,Upgrade(U)) && W.coins>=W.data.upgrades[U].cost)?Ink:Dim,X+12,160+28*U);
    }
    // Message line (grip results, slip reasons, payouts).
    if (S.messageTime>0) {
        const FString Message=UTF8_TO_TCHAR(S.message.c_str());
        float W2,H2; GetTextSize(Message,W2,H2,nullptr,1.15f);
        DrawRect(Panel,Canvas->ClipX*.5f-W2*.5f-14,Canvas->ClipY-112,W2+28,34);
        DrawText(Message,Ink,Canvas->ClipX*.5f-W2*.5f,Canvas->ClipY-105,nullptr,1.15f);
    }
    for (TActorIterator<ARoboCellArm> It(GetWorld());It;++It)
        if (const int Ghost=It->ProgramGhostState())
            DrawText(Ghost==1?TEXT("PROGRAM 001   playing"):TEXT("PROGRAM 001   INTERRUPTED"),Amber,Canvas->ClipX*.5f-110,26,nullptr,1.1f);
    if (PC->ToastTime>0 && !PC->Toast.IsEmpty()) {
        float TW,TH; GetTextSize(PC->Toast,TW,TH);
        DrawRect(Panel,Canvas->ClipX*.5f-TW*.5f-12,58,TW+24,28);
        DrawText(PC->Toast,Amber,Canvas->ClipX*.5f-TW*.5f,63);
    }
    // Morning: the day's title over the ritual. Evening: the receipt and, some nights, a notebook page.
    const FLinearColor Paper(.96f,.94f,.88f,.97f);
    if (Cycle.phase==DayPhase::Morning && PC->UnreadCards.IsEmpty()) {
        const FString Name=Title(Cycle.day);
        float TW,TH; GetTextSize(Name,TW,TH,nullptr,2.2f);
        DrawText(Name,Ink,Canvas->ClipX*.5f-TW*.5f,Canvas->ClipY*.72f,nullptr,2.2f);
    }
    if (!PC->UnreadCards.IsEmpty()) {
        const UStoryBeatAsset* Card=Data?Data->Beat(PC->UnreadCards[0]):nullptr;
        TArray<FString> Body;
        (Card?Card->Body.ToString():FString(UTF8_TO_TCHAR(W.data.beats[PC->UnreadCards[0]].id.c_str()))).ParseIntoArray(Body,TEXT("\n"));
        const float CW=520, CH=124+26*Body.Num(), CX=Canvas->ClipX*.5f-CW*.5f, CY=Canvas->ClipY*.5f-CH*.5f-30;
        DrawRect(Paper,CX,CY,CW,CH);
        DrawRect(Amber,CX,CY,CW,4);
        if (Card) DrawText(Card->Title.ToString(),Print,CX+28,CY+22,nullptr,1.45f);
        for (int L=0;L<Body.Num();++L) DrawText(Body[L],Print,CX+28,CY+64+26*L,nullptr,1.1f);
        if (Card && !Card->Signature.IsEmpty()) DrawText(TEXT("- ")+Card->Signature.ToString(),Print,CX+CW-90,CY+CH-50,nullptr,1.1f);
        DrawText(TEXT("Space  Close"),Faint,CX+28,CY+CH-30);
    } else if (Cycle.phase==DayPhase::Evening) {
        const Receipt& R=Cycle.today;
        const UStoryBeatAsset* Page=Data && PC->LatestPageDay==Cycle.day?Data->Beat(PC->LatestPage):nullptr;
        TArray<FString> PageLines;
        if (Page) Page->Body.ToString().ParseIntoArray(PageLines,TEXT("\n"));
        const float RW=470, RH=236+(Page?52+22*PageLines.Num():0), RX=Canvas->ClipX*.5f-RW*.5f, RY=FMath::Max(110.f,Canvas->ClipY*.5f-RH*.5f-20);
        DrawRect(Paper,RX,RY,RW,RH);
        DrawRect(Amber,RX,RY,RW,4);
        DrawText(FString::Printf(TEXT("%s   RECEIPT"),*Title(Cycle.day).ToUpper()),Print,RX+24,RY+18,nullptr,1.3f);
        auto Row=[&](float RowY,const TCHAR* Label,const FString& Value) {
            DrawText(Label,Print,RX+24,RowY,nullptr,1.05f);
            float VW,VH; GetTextSize(Value,VW,VH,nullptr,1.05f);
            DrawText(Value,Print,RX+RW-24-VW,RowY,nullptr,1.05f);
        };
        Row(RY+60,TEXT("Boxes packed"),FString::FromInt(R.orders));
        Row(RY+84,TEXT("Stars"),FString::Printf(TEXT("%d of %d"),R.stars,3*R.orders));
        Row(RY+108,TEXT("Earned"),FString::Printf(TEXT("+%d"),R.earned));
        Row(RY+132,TEXT("Arm power"),FString::Printf(TEXT("-%d"),R.electricity));
        DrawRect(FLinearColor(.5f,.5f,.52f),RX+24,RY+158,RW-48,1);
        Row(RY+166,TEXT("Tonight"),FString::Printf(TEXT("+%d"),R.net()));
        Row(RY+190,TEXT("Coins"),FString::FromInt(W.coins));
        if (Page) {
            DrawText(FString::Printf(TEXT("From the founder's notebook:  %s"),*Page->Title.ToString()),FLinearColor(FColor(150,96,40)),RX+24,RY+228,nullptr,1.05f);
            for (int L=0;L<PageLines.Num();++L) DrawText(PageLines[L],Print,RX+24,RY+254+22*L);
        }
    }
    const float Bottom=Canvas->ClipY-60;
    DrawRect(Panel,20,Bottom,Canvas->ClipX-40,42);
    const FString Help=!PC->UnreadCards.IsEmpty()?FString(TEXT("Space  Close the card")):
        Cycle.phase==DayPhase::Morning?FString(TEXT("Space  Start the shift")):
        Cycle.phase==DayPhase::Evening?FString::Printf(TEXT("B  Workbench     Space  Start %s"),*Title(Cycle.day+1)):
        FString(TEXT("WASD  Move     Q / E  Lower / Raise     R / F  Turn jaws     Space  Grip / Release     Shift  Gentle     C  Camera     RMB  Orbit"));
    DrawText(Help,Ink,34,Bottom+12);
}
