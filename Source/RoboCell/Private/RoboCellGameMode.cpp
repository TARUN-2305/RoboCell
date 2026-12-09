#include "RoboCellGameMode.h"
#include "RoboCellArm.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "RoboCell/arm/PoseDiagnostics.h"
#include "RoboCellSimSubsystem.h"
#include "RoboCellReplaySubsystem.h"
#include "TeachProgram.h"
#include "RoboCellEnvironment.h"
#include "RoboCellKeeper.h"
#include "RoboCellSky.h"
#include "RoboCellDock.h"
#include "RoboCellLines.h"
#include "RoboCell/game/Save.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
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
#include "RoboCell/game/Contact.h"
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
    FString ThemeName=TEXT("Day");
    FParse::Value(FCommandLine::Get(),TEXT("Theme="),ThemeName);
    for (TActorIterator<ARoboCellEnvironment> It(GetWorld());It;++It) {
        if (!It->Layout) continue;
        if (const auto* Found=It->Layout->Themes.Find(FName(*ThemeName))) Theme=Found->Get();
    }
    const bool OrderNo1=FParse::Param(FCommandLine::Get(),TEXT("OrderNo1"));
    const bool GameNight=OrderNo1 && Theme && ThemeName==TEXT("Night");
    if (GameNight) {
        // Order No. 1's 24-hour clock drives the sky (play-test 5): a sun that rises and sets, the tuned night look
        // (a cool moon and fills from both sides, play-test 2) through the night, and the Day theme at noon.
        UEnvironmentThemeAsset* DayTheme=Theme;
        for (TActorIterator<ARoboCellEnvironment> It(GetWorld());It;++It)
            if (It->Layout) if (const auto* Found=It->Layout->Themes.Find(TEXT("Day"))) DayTheme=Found->Get();
        float FillScale=8.f;
        FParse::Value(FCommandLine::Get(),TEXT("FillScale="),FillScale);
        GetWorld()->SpawnActor<ARoboCellSky>()->Setup(Theme,DayTheme,FillScale);
    }
    if (Theme && !GameNight) {
        auto* Fog=GetWorld()->SpawnActor<AExponentialHeightFog>();
        Fog->GetComponent()->SetFogDensity(Theme->FogDensity);
        Fog->GetComponent()->SetFogInscatteringColor(Theme->FogColor);
    }
    // Sun and fill (the sky above replaces them in Order No. 1 at night).
    for (int I=0;I<(GameNight?0:2);++I) {
        auto* L=GetWorld()->SpawnActor<ADirectionalLight>();
        L->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        L->SetActorRotation(I?FRotator(-24,155,0):FRotator(-55,-35,0));
        L->GetLightComponent()->SetIntensity(I?1.4f:4.2f);
        L->GetLightComponent()->SetLightColor(I?FLinearColor(.76f,.86f,1):FLinearColor(1,.94f,.85f));
        L->GetLightComponent()->SetCastShadows(!I);
        CastChecked<UDirectionalLightComponent>(L->GetLightComponent())->SetForwardShadingPriority(I?0:1);
        if (Theme && !I) {
            L->SetActorRotation(FRotator(Theme->SunPitch,-35,0));
            L->GetLightComponent()->SetIntensity(Theme->SunIntensity);
            L->GetLightComponent()->SetLightColor(Theme->SunColor);
            CastChecked<UDirectionalLightComponent>(L->GetLightComponent())->SetAtmosphereSunLight(true);
        }
        if (Theme && I) {
            float FillScale=1.f;
            FParse::Value(FCommandLine::Get(),TEXT("FillScale="),FillScale);
            L->GetLightComponent()->SetIntensity(Theme->FillIntensity*FillScale);
            L->GetLightComponent()->SetLightColor(Theme->FillColor);
        }
    }
    if (Theme && !FMath::IsNearlyEqual(Theme->PracticalScale,1.f))
        for (TActorIterator<APointLight> It(GetWorld());It;++It)
            if (UPointLightComponent* Bulb=It->PointLightComponent) Bulb->SetIntensity(Bulb->Intensity*Theme->PracticalScale);
    // Order No. 1 (docs/12 §13.3, "one lamp, one arm"): the work lamp lights the cell, so the practical over it is off,
    // and at night the hall keeps only a low glow (play-test 2: the cell was brighter than in daylight).
    if (OrderNo1) {
        float HallGlow=GameNight?.35f:1.f;
        FParse::Value(FCommandLine::Get(),TEXT("HallGlow="),HallGlow);
        for (TActorIterator<APointLight> It(GetWorld());It;++It)
            if (UPointLightComponent* Bulb=It->PointLightComponent) {
                if (It->GetActorLocation().Size2D()<400) Bulb->SetVisibility(false);
                else Bulb->SetIntensity(Bulb->Intensity*HallGlow);
            }
    }
    if (!FParse::Param(FCommandLine::Get(),TEXT("Classic"))) {
        auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
        Sim->Queue({ECellAction::Preset,1});
        Sim->Advance(1);
        if (FParse::Param(FCommandLine::Get(),TEXT("OrderNo1"))) {
            Sim->Queue({ECellAction::Workshop});
            Sim->Advance(1);
            ResumeOrderNo1(*Sim);
        }
    }
    GetWorld()->SpawnActor<ARoboCellArm>();
    Super::StartPlay();
}
// Checks, review shots and the scripted player: they never touch the player's save and never ask for names.
static bool ScriptedOrderNo1Run() {
    const FString Line(FCommandLine::Get());
    return Line.Contains(TEXT("-RoboCell")) || Line.Contains(TEXT("-Pilot")) || Line.Contains(TEXT("-ClockTo")) ||
        Line.Contains(TEXT("-SkyAt")) || Line.Contains(TEXT("-RitualAt")) || Line.Contains(TEXT("-LinesRun")) || GIsAutomationTesting;
}
// Gate 07: a real game continues from its save and saves as it goes. Review shots, the headless checks and the scripted
// player never touch it (they would load the player's nights, or write over them); -SaveSlot=<name> saves to another
// slot even then, -NoSave turns saving off and -NewGame starts again (the old save is kept as <slot>.previous.json).
void ARoboCellGameMode::ResumeOrderNo1(URoboCellSimSubsystem& Sim) {
    const TCHAR* Cmd=FCommandLine::Get();
    FString Slot=TEXT("OrderNo1");
    const bool Chosen=FParse::Value(Cmd,TEXT("SaveSlot="),Slot);
    const bool Scripted=ScriptedOrderNo1Run();
    if (FParse::Param(Cmd,TEXT("NoSave")) || (Scripted && !Chosen)) return;
    const FString Path=URoboCellSimSubsystem::SaveFile(Slot);
    IFileManager& Files=IFileManager::Get();
    if (FParse::Param(Cmd,TEXT("NewGame"))) {
        if (Files.FileExists(*Path)) Files.Move(*(FPaths::GetPath(Path)/Slot+TEXT(".previous.json")),*Path,true,true);
    } else if (Files.FileExists(*Path)) {
        FString Text;
        const int Before=Sim.State().workshop.resumes;
        if (FFileHelper::LoadFileToString(Text,*Path)) {
            Sim.Queue({ECellAction::LoadProgress,0,{},Text});
            Sim.Advance(1);
        }
        if (Sim.State().workshop.resumes==Before) {   // unreadable: keep it aside, start afresh
            Files.Move(*(FPaths::GetPath(Path)/Slot+TEXT(".unreadable.json")),*Path,true,true);
            UE_LOG(LogTemp,Warning,TEXT("The save %s could not be read; kept as %s.unreadable.json"),*Path,*Slot);
        } else UE_LOG(LogTemp,Display,TEXT("ROBOCELL_SAVE loaded %s night=%d"),*Path,Sim.State().workshop.cycle.day);
    }
    Sim.EnableSaves(Path);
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
    Map(TEXT("FaultSelect"),EKeys::Tab); Map(TEXT("Back"),EKeys::Escape); Map(TEXT("InjectFault"),EKeys::F12);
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
    // Order No. 1's teach pendant on a gamepad (night 3): d-pad up marks, right plays or stops, down undoes, left
    // changes the speed; Y the loops.
    Map(TEXT("PadUp"),EKeys::Gamepad_DPad_Up); Map(TEXT("PadDown"),EKeys::Gamepad_DPad_Down);
    Map(TEXT("PadLeft"),EKeys::Gamepad_DPad_Left); Map(TEXT("PadRight"),EKeys::Gamepad_DPad_Right);
    Map(TEXT("PadTop"),EKeys::Gamepad_FaceButton_Top);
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
    if ((Mark.IsEmpty() || Mark.StartsWith(TEXT("Game_"))) && GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().claw.enabled)
        ResetGameView();
    if (Mark==TEXT("Cell_Top") || FParse::Param(Cmd,TEXT("Top"))) CameraMode=1;
    if (Mark==TEXT("Gripper_Cam")) CameraMode=2;
    LabVisible=FParse::Param(Cmd,TEXT("Lab"));
    bNamesAsked=!ScriptedOrderNo1Run();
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
        RoboCell::Pilot ShotPilot;
        ShotPilot.teach=FParse::Param(Cmd,TEXT("PilotTeach"));   // the teach pendant from night 3
        if (FParse::Value(Cmd,TEXT("Pilot="),PilotSteps) && Sim->State().claw.enabled) {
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
            for (int I=0;I<60*60*30;++I) {
                const auto& C=Sim->State().workshop.cycle;
                if (C.day==Day && C.phase==Phase) break;
                QueuePilot(RoboCell::pilotStep(Sim->State(),ShotPilot));
                Sim->Advance(1);
            }
            int Then=0;   // -PilotThen=<steps>: the same player on, e.g. teaching and playing a program on night 3
            if (FParse::Value(Cmd,TEXT("PilotThen="),Then))
                for (int I=0;I<FMath::Clamp(Then,0,60*600);++I) {
                    QueuePilot(RoboCell::pilotStep(Sim->State(),ShotPilot));
                    Sim->Advance(1);
                }
            Focus=CellPosition(Sim->State().pose.tip);
            Focus.Z=FMath::Max(Focus.Z-25,12.);
        }
        // -Names=<badge>,<arm>: the names a keeper chose; -ShowNaming=1|2 holds a naming card up (-NameDraft= typed).
        FString Names;
        if (FParse::Value(Cmd,TEXT("Names="),Names,false) && Sim->State().workshop.enabled) {
            FString Badge,ArmName;
            if (Names.Split(TEXT(","),&Badge,&ArmName)) {
                Sim->Queue({ECellAction::Name,0,{},Badge});
                Sim->Queue({ECellAction::Name,1,{},ArmName});
                Sim->Advance(1);
            }
        }
        FParse::Value(Cmd,TEXT("ShowNaming="),Naming);
        FParse::Value(Cmd,TEXT("NameDraft="),NameDraft);
        // -ClockTo=<hour>: the night runs on with no inputs until this time (19.1: the lorry at the dock, the mail in).
        float ClockTo=-1;
        if (FParse::Value(Cmd,TEXT("ClockTo="),ClockTo) && Sim->State().workshop.enabled) {
            const auto& K=Sim->State().workshop.data.clock;
            for (int I=0;I<60*60*30 && Sim->State().workshop.cycle.minutes/60.f<K.sinceWake(ClockTo);++I) Sim->Advance(1);
        }
        // -ReadMail=<letter>: the post reader open on that letter (it is read, as a player's look would).
        int MailAt=-1;
        if (FParse::Value(Cmd,TEXT("ReadMail="),MailAt) && Sim->State().workshop.post.arrived) {
            ReadingMail=true;
            ShowLetter(MailAt);
            Sim->Advance(1);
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
    SpawnKeeper();
    if (!Shot.IsEmpty() || FParse::Param(Cmd,TEXT("RoboCellWorkshopCheck"))) PlaceKeeperForShot(Cmd);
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
    if (Keeper && (K=="FaultSelect" || K=="Back")) { UseConsole(false); return true; }   // Tab or Esc: step away
    if (K=="Grip" || K=="Auto" || K=="Pick") {
        if (!UnreadCards.IsEmpty()) UnreadCards.RemoveAt(0);
        else if (Sim->State().workshop.cycle.phase!=RoboCell::DayPhase::Shift) Sim->Queue({ECellAction::NextPhase});
        else Sim->Queue({ECellAction::ClawGrip});
    }
    else if (K=="Record") Sim->Queue({ECellAction::Tool});
    else if (K=="Bounds") ShopOpen=!ShopOpen;
    // The teach pendant (night 3; loops and speed night 4): P marks a waypoint, Enter plays or stops, Backspace undoes
    // (Shift+Backspace clears), [ and ] set the loops, - and = the speed. Core refuses what is not owned yet.
    else if (K=="PickView" || K=="PadUp") PendantPress(RoboCell::PendantOp::Record);
    else if (K=="Resume" || K=="PadRight")
        PendantPress(Sim->State().workshop.pendant.playing?RoboCell::PendantOp::Stop:RoboCell::PendantOp::Play);
    else if (K=="ClearFault" || K=="PadDown")
        PendantPress(IsInputKeyDown(EKeys::LeftShift)||IsInputKeyDown(EKeys::RightShift)?RoboCell::PendantOp::Clear:RoboCell::PendantOp::Undo);
    else if (K=="NearDown" || K=="NearUp" || K=="PadTop") {
        const int Loops=Sim->State().workshop.pendant.loops;
        PendantPress(RoboCell::PendantOp::Loops,K=="PadTop"?Loops%9+1:FMath::Clamp(Loops+(K=="NearUp"?1:-1),1,9));
    }
    else if (K=="MapOut" || K=="MapIn" || K=="PadLeft") {
        const int Speed=Sim->State().workshop.pendant.speedPercent;
        PendantPress(RoboCell::PendantOp::Speed,K=="PadLeft"?(Speed<=25?100:Speed-25):FMath::Clamp(Speed+(K=="MapIn"?25:-25),25,100));
    }
    else if (ShopOpen && (K=="J1" || K=="J2")) Sim->Queue({ECellAction::Buy,K=="J1"?0:1});
    // Only the camera and the Lab overlay pass through. Every other Classic key is swallowed: the claw uses some of
    // them (WASD, Q/E, R/F), and the rest would move the operator, toggle the zone or inject faults (play-test 2:
    // I/J/K/L walked the operator into the zone and the safety stop froze the claw).
    else if (K=="ReleaseStop") { ResetGameView(); CameraMode=0; }   // Home: back to the home view
    else if (K=="Camera" || K=="ZoomIn" || K=="ZoomOut" || K=="Lab") return false;
    return true;
}
void ARoboCellPlayerController::PendantPress(RoboCell::PendantOp Op,int Value) {
    GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->Queue({ECellAction::Pendant,int(Op),{float(Value),0,0}});
}
// Claw stick: WASD (or the left stick) relative to the camera, Q/E or triggers lower/raise, R/F or shoulders turn
// the jaws, Shift is gentle. Sent only when it changes, so the replay log stays small.
void ARoboCellPlayerController::UpdateClaw() {
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    if (!Sim->State().claw.enabled || !CellCamera || FParse::Param(FCommandLine::Get(),TEXT("RoboCellWorkshopCheck"))) return;
    // With the Lab or walk mode up, the claw holds still (zero stick) instead of keeping stale input.
    const bool Active=!LabVisible && !Walking && !Strolling() && Naming==0;
    auto Key=[&](FKey K) { return Active && IsInputKeyDown(K)?1.f:0.f; };
    auto Axis=[&](FKey K) { return Active?GetInputAnalogKeyState(K):0.f; };
    float Forward=Key(EKeys::W)-Key(EKeys::S)+Axis(EKeys::Gamepad_LeftY);
    float Side=Key(EKeys::D)-Key(EKeys::A)+Axis(EKeys::Gamepad_LeftX);
    const float Up=Key(EKeys::E)-Key(EKeys::Q)+Axis(EKeys::Gamepad_RightTriggerAxis)-Axis(EKeys::Gamepad_LeftTriggerAxis);
    const int Roll=int(Key(EKeys::R)+Key(EKeys::Gamepad_RightShoulder))-int(Key(EKeys::F)+Key(EKeys::Gamepad_LeftShoulder));
    const bool Gentle=Key(EKeys::LeftShift)>0 || Key(EKeys::RightShift)>0;
    if (FMath::Abs(Forward)<.15f) Forward=0;
    if (FMath::Abs(Side)<.15f) Side=0;
    // Fixed to the bench, not the camera (play-test 4): orbiting never changes which way W goes.
    const FVector Move=FRotator(0,ClawAxesYaw,0).Vector()*Forward+FRotator(0,ClawAxesYaw+90,0).Vector()*Side;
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
    if (Cmd.read>=0) Sim->Queue({ECellAction::ReadMail,Cmd.read});
    if (Cmd.pendant>=0) Sim->Queue({ECellAction::Pendant,Cmd.pendant,{float(Cmd.pendantValue),0,0}});
    if (Cmd.advance) Sim->Queue({ECellAction::NextPhase});
}
// New beats since the last look: cards wait to be read, notes raise a toast, a notebook page goes on the receipt.
void ARoboCellPlayerController::ProcessStory() {
    const auto& W=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().workshop;
    if (W.resumes!=SeenResumes) {
        // A loaded save: its notes are already on the board and its cards were read. Tonight's notebook page, if the
        // receipt is up, still goes on it.
        SeenResumes=W.resumes;
        SeenBeats=int(W.story.fired.size());
        UnreadCards.Reset();
        LatestPage=-1;
        for (int Index:W.story.fired)
            if (W.data.beats[Index].kind==RoboCell::BeatKind::Page && W.data.beats[Index].day==W.cycle.day &&
                W.cycle.phase==RoboCell::DayPhase::Evening) { LatestPage=Index; LatestPageDay=W.cycle.day; }
    }
    for (;SeenBeats<int(W.story.fired.size());++SeenBeats) {
        const int Index=W.story.fired[SeenBeats];
        switch (W.data.beats[Index].kind) {
        case RoboCell::BeatKind::Card: UnreadCards.Add(Index); break;
        case RoboCell::BeatKind::Note: {
            // Play-test 5, stage 4: a note that wakes one of the hall's arm lines says so.
            const FString World=UTF8_TO_TCHAR(W.data.beats[Index].world.c_str());
            Toast=World.StartsWith(TEXT("line_"))?
                FString::Printf(TEXT("Listen: the %s line starts up.  M.'s note is on the board"),
                    World==TEXT("line_south")?TEXT("stacking"):*World.RightChop(5)):
                FString(TEXT("M.'s note goes up on the board"));
            ToastTime=5;
            break;
        }
        case RoboCell::BeatKind::Page: LatestPage=Index; LatestPageDay=W.cycle.day; break;
        }
    }
}
// Names (docs/12 §21): the badge once the listing card is read on night 1, the arm once M.'s pendant note is up on
// night 3. A save from before names (version 2) asks on loading. Never while another card or letter is open.
void ARoboCellPlayerController::UpdateNaming() {
    if (Naming || !bNamesAsked || !UnreadCards.IsEmpty() || ReadingBoard || ReadingMail || SleepTime>=0) return;
    const auto& W=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().workshop;
    if (!W.enabled) return;
    if (W.keeperName.empty() && RoboCell::beatFired(W,"listing")) Naming=1;
    else if (W.armName.empty() && RoboCell::storyWorld(W,"pendant")) Naming=2;
    if (Naming) NameDraft.Reset();
}
bool ARoboCellPlayerController::InputKey(const FInputKeyEventArgs& Params) {
    if (!Naming) return Super::InputKey(Params);
    if (Params.Event==IE_Pressed || Params.Event==IE_Repeat) NameKey(Params.Key);
    return true;   // a naming card takes every key while it is up
}
void ARoboCellPlayerController::NameKey(const FKey& Key) {
    if (Key==EKeys::Enter || Key==EKeys::Gamepad_FaceButton_Bottom) { ConfirmName(false); return; }
    if (Key==EKeys::Escape || Key==EKeys::Gamepad_FaceButton_Right) { ConfirmName(true); return; }
    if (Key==EKeys::BackSpace) { NameDraft.LeftChopInline(1); return; }
    TCHAR Ch=0;
    const FString Name=Key.GetFName().ToString();
    static const TCHAR* Digits[]={TEXT("Zero"),TEXT("One"),TEXT("Two"),TEXT("Three"),TEXT("Four"),TEXT("Five"),TEXT("Six"),TEXT("Seven"),TEXT("Eight"),TEXT("Nine")};
    if (Name.Len()==1 && FChar::IsAlpha(Name[0])) {
        // Words start with a capital; Shift capitalises any letter.
        const bool Start=NameDraft.IsEmpty() || NameDraft.EndsWith(TEXT(" ")) || NameDraft.EndsWith(TEXT("-"));
        const bool Shift=IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
        Ch=Start||Shift?FChar::ToUpper(Name[0]):FChar::ToLower(Name[0]);
    }
    for (int D=0;D<10 && !Ch;++D)
        if (Name==Digits[D] || Name==FString(TEXT("NumPad"))+Digits[D]) Ch=TCHAR('0'+D);
    if (Key==EKeys::SpaceBar && !NameDraft.IsEmpty() && !NameDraft.EndsWith(TEXT(" "))) Ch=' ';
    if (Key==EKeys::Hyphen || Key==EKeys::Subtract) Ch='-';
    if (Key==EKeys::Period || Key==EKeys::Decimal) Ch='.';
    if (Key==EKeys::Apostrophe) Ch='\'';
    if (Ch && NameDraft.Len()<16) NameDraft.AppendChar(Ch);
}
void ARoboCellPlayerController::ConfirmName(bool bKeepSuggestion) {
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    const UOrderNo1Data* Data=Sim->GameData();
    const bool bArm=Naming==2;
    const FString Suggested=Data?Data->SuggestedName(bArm).ToString():FString(bArm?TEXT("Moth"):TEXT("Keeper"));
    FString Chosen=bKeepSuggestion?FString():NameDraft.TrimStartAndEnd();
    if (RoboCell::cleanName(TCHAR_TO_UTF8(*Chosen)).empty()) Chosen=Suggested;
    Sim->Queue({ECellAction::Name,bArm?1:0,{},Chosen});
    Toast=bArm?(Chosen==Suggested?FString::Printf(TEXT("%s it is. M. would be glad"),*Chosen):
                                   FString::Printf(TEXT("The arm is %s now"),*Chosen)):
               FString::Printf(TEXT("Your badge reads %s"),*Chosen);
    ToastTime=4;
    Naming=0;
    NameDraft.Reset();
}
// Morning ritual camera (docs/12 §13.3): hold on the order board and Order No. 1, then glide to the player's view.
bool ARoboCellPlayerController::RitualView(FVector& Eye,FRotator& Rotation) const {
    const auto& S=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State();
    const float T=RitualClock(S);
    if (T<0 || T>=RitualGlideEnd || !GetWorld()->GetMapName().Contains(TEXT("L_Factory_Persistent"))) return false;
    const FVector BoardFocus(310,674,180);
    const float A=FMath::SmoothStep(RitualBoardHold,RitualGlideEnd,T);
    if (Strolling()) {
        // Play-test 5: the glide ends on the keeper's follow camera, wherever the keeper stands.
        const FVector BoardEye=BoardFocus+FRotator(6,-90,0).Vector()*270;
        Eye=FMath::Lerp(BoardEye,Keeper->Eye->GetComponentLocation(),A);
        Rotation=FQuat::Slerp((BoardFocus-BoardEye).Rotation().Quaternion(),Keeper->Eye->GetComponentQuat(),A).Rotator();
        return true;
    }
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
    // Play-test 5, stage 3: the lorry brought the mail at 19:00 (M.'s lamp note and five orders, opened when the shift started at 20:00) and left with
    // nothing; the night's boxes wait at the dock, queued on the belt.
    ARoboCellDock* Dock=nullptr;
    for (TActorIterator<ARoboCellDock> It(GetWorld());It;++It) Dock=*It;
    const int AtDock=W.dockBoxes, Letters=int(W.post.letters.size());
    const bool Lorry=W.post.arrived && W.post.loaded && W.post.unread()==0 && Letters==R.orders+1 && AtDock==R.orders && W.shipped==0;
    const bool Belts=!Factory || (Dock && Dock->CartonCount()==AtDock && Dock->EmptyCount()==3);
    // Play-test 5, stage 4: night 1's first coin woke the east line (its two lamps lit); the others still sleep.
    ARoboCellLines* Lines=nullptr;
    for (TActorIterator<ARoboCellLines> It(GetWorld());It;++It) Lines=*It;
    const bool HallLines=!Factory || (Lines && Lines->ArmCount()==8 && Lines->AwakeCount()==1 && Lines->LitLamps()==2);
    // Gate 07: the bot saves at the end of night 1 (pads bought), reads the file back the way the game does, loads it
    // and plays on from it: night 2 and its lorry below run on the loaded game.
    // Gate 07: the badge and the arm's name go into the save and come back with it.
    Sim->Queue({ECellAction::Name,0,{},TEXT("  Robin  ")});
    Sim->Queue({ECellAction::Name,1,{},TEXT("Moth")});
    Sim->Advance(1);
    const bool Named=W.keeperName=="Robin" && W.armName=="Moth";
    const FString SavePath=URoboCellSimSubsystem::SaveFile(TEXT("SmokeCheck"));
    const std::string SavedBefore=RoboCell::saveGame(S);
    FString SavedText;
    const bool Wrote=Sim->WriteSave(SavePath) && FFileHelper::LoadFileToString(SavedText,*SavePath);
    RoboCell::App Copy=S;
    const bool RoundTrip=Wrote && RoboCell::loadGame(Copy,TCHAR_TO_UTF8(*SavedText)) && RoboCell::saveGame(Copy)==SavedBefore;
    const int CoinsBefore=W.coins, ResumesBefore=W.resumes;
    const bool Pads=W.owned[int(RoboCell::Upgrade::RubberPads)];
    Sim->Queue({ECellAction::LoadProgress,0,{},SavedText});
    Sim->Advance(1);
    const bool Reloaded=W.resumes==ResumesBefore+1 && W.coins==CoinsBefore && W.owned[int(RoboCell::Upgrade::RubberPads)]==Pads &&
        W.cycle.phase==DayPhase::Evening && W.dockBoxes==AtDock && W.keeperName=="Robin" && W.armName=="Moth";
    const bool Saved=RoundTrip && Reloaded && Pads && Named;
    // The receipt's Space starts night 2: a new morning with balls on the order.
    Sim->Queue({ECellAction::NextPhase});
    Sim->Advance(1);
    const auto& Mail=S.workshop.post;
    const bool NightTwo=S.workshop.cycle.day==2 && S.workshop.cycle.phase==DayPhase::Morning &&
        S.workshop.order.need[int(ToyKind::Ball)]>=1 && !beatFired(S.workshop,"note_balls") && !Mail.letters.empty() &&
        Mail.letters[0].kind==LetterKind::Note && S.workshop.data.beats[Mail.letters[0].ref].id=="note_balls";
    // Night 2's lorry takes night 1's boxes.
    for (int I=0;I<60*60 && !Mail.loaded;++I) Sim->Advance(1);
    const bool Shipped=Mail.loaded && S.workshop.dockBoxes==0 && S.workshop.shipped==Orders;
    const bool Pass=Data && NightOne && Board && World && Lorry && Belts && HallLines && Saved && NightTwo && Shipped && W.drops==0 && S.collisionCount==0;
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_WORKSHOP_CHECK pass=%d data=%d night1=%d orders=%d earned=%d power=%d coins=%d stars=%d grips=%d slips=%d drops=%d beats=%d notes=%d page=%d cards=%d toys=%d actors=%d matching=%d box=%d letter=%d ghost=%d lamp=%d letters=%d dock=%d cartons=%d lorry=%d arms=%d awake=%d line_lamps=%d line_ran=%d pads=%d names=%d save=%d reload=%d night2=%d shipped=%d collisions=%d steps=%lld"),
        Pass,Data,NightOne,Orders,R.earned,R.electricity,Coins,R.stars,W.grips,W.slips,W.drops,int(W.story.fired.size()),
        Arm?Arm->NoteCount():0,LatestPage>=0,UnreadCards.Num(),int(S.parts.size()),Actors,Matching,Arm && Arm->HasOrderBox(),
        Arm && Arm->HasLetter(),Arm?Arm->ProgramGhostPeak:0,Arm && Arm->LampLit(),Letters,AtDock,Dock?Dock->CartonCount():-1,Lorry,
        Lines?Lines->ArmCount():-1,Lines?Lines->AwakeCount():-1,Lines?Lines->LitLamps():-1,Lines?Lines->PeakRunning:-1,
        Pads,Named,RoundTrip,Reloaded,NightTwo,S.workshop.shipped,S.collisionCount,Sim->Steps());
    FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);
    return true;
}
void ARoboCellPlayerController::Press(FName K) {
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    auto& S=Sim->State();
    if (Strolling() && KeeperPress(K)) return;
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
// The game's home view: from the side of the cell, looking along +X (the way W moves), with the hopper to the right
// and the order box to the left, so the arm stands between neither and the camera.
void ARoboCellPlayerController::ResetGameView() {
    Focus=FVector(-10,20,25); Distance=600; Yaw=180; Pitch=34;
}
// --- The keeper (play-test 5) ---------------------------------------------------------------------------------------
namespace {
// The controls desk stands at the open south-west corner of the cell (factory_layout.py DESK, its front rail at
// y=-245); the keeper stands on its mat facing the bench. The order board hangs north of the cell, its face toward -Y.
const FVector ConsolePendant(-285,-215,-125), ConsoleSpot(-285,-286,-125);
constexpr float ConsoleYaw=90;
const FVector BoardFace(270,674,-125);
constexpr float BoardHalfWidth=220;
const FVector KeeperStart(-470,-560,-125);
// The cot along the west wall (factory_layout.py COT); the keeper wakes standing on its east side.
const FVector Cot(-1940,-1050,-125), CotWake(-1850,-1000,-125);
// The post terminal by the dock (factory_layout.py TERMINAL); its screen faces west, where the keeper stands to read.
const FVector PostFace(1745,-330,-125);
}
void ARoboCellPlayerController::SpawnKeeper() {
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    if (!Sim->State().claw.enabled || !GetWorld()->GetMapName().Contains(TEXT("L_Factory_Persistent"))) return;
    // Hidden, collision-only copies of the factory props, on an actor of their own (see AddWalkSolids).
    WalkSolids=GetWorld()->SpawnActor<AActor>();
    int Solids=0;
    for (TActorIterator<ARoboCellEnvironment> It(GetWorld());It;++It) Solids+=It->AddWalkSolids(WalkSolids);
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    Keeper=GetWorld()->SpawnActor<ARoboCellKeeper>(KeeperStart+FVector(0,0,98),FRotator(0,Look.Yaw,0),Params);
    if (!Keeper) return;
    Possess(Keeper);
    SetControlRotation(Look);
    bShowMouseCursor=false;
    SetInputMode(FInputModeGameOnly());
    KeeperSolids=Solids;
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_KEEPER body=%d solids=%d"),Keeper->HasBody(),Solids);
}
// Headless keeper check (-OrderNo1 -RoboCellKeeperCheck, smoke.ps1): the keeper walks into a hall wall, out through the
// staff door, into the boundary fence and the lorry's gate, into the bench and the controls desk, then uses the desk
// and steps away. Each leg stands the keeper somewhere and pushes it one way for a while; where it ends up is checked.
bool ARoboCellPlayerController::StepKeeperCheck(float Dt) {
    struct FLeg { const TCHAR* Name; FVector2D Start, Way; float Seconds; };
    static const FLeg Legs[]={
        {TEXT("wall"),{-800,-1200},{0,-1},2.f},     // the south wall's inside face is at y=-1389
        {TEXT("door"),{-225,-1250},{0,-1},3.f},     // the staff door: x -305..-145
        {TEXT("fence"),{-225,-2450},{0,-1},2.5f},   // the boundary at y=-2700
        {TEXT("gate"),{3750,0},{1,0},2.5f},         // the lorry's gate at x=4050: closed to the keeper
        {TEXT("bench"),{-330,0},{1,0},1.5f},        // the bench's west edge at x=-225
        {TEXT("desk"),{-285,-300},{0,1},1.f},       // the desk's front rail at y=-245
        {TEXT("cot"),{-1780,-1050},{-1,0},1.5f},    // the cot's east side at x=-1898
        {TEXT("belt"),{1000,-420},{0,1},1.5f},      // the packing line's south rail at y=-171
        {TEXT("post"),{1580,-330},{1,0},1.5f}};     // the post terminal's plinth at x=1745
    constexpr int LegCount=UE_ARRAY_COUNT(Legs);
    if (!Keeper) {
        UE_LOG(LogTemp,Display,TEXT("ROBOCELL_KEEPER_CHECK pass=0 keeper=0"));
        FPlatformMisc::RequestExitWithStatus(false,1);
        return true;
    }
    if (KeeperLeg<LegCount) {
        const FLeg& Leg=Legs[KeeperLeg];
        if (KeeperLegTime<0) {
            Keeper->StandAt(FVector(Leg.Start.X,Leg.Start.Y,-125),FMath::RadiansToDegrees(FMath::Atan2(Leg.Way.Y,Leg.Way.X)));
            KeeperLegTime=0;
            return false;
        }
        Keeper->AddMovementInput(FVector(Leg.Way.X,Leg.Way.Y,0),1.f);
        KeeperLegTime+=Dt;
        if (KeeperLegTime<Leg.Seconds) return false;
        KeeperEnds.Add(Keeper->Feet());
        {   // what the keeper ran into, for the log
            FHitResult Hit;
            FCollisionQueryParams Params(TEXT("KeeperLeg"),false,Keeper);
            const FVector From=Keeper->GetActorLocation(), To=From+FVector(Leg.Way.X,Leg.Way.Y,0)*80;
            const bool Blocked=GetWorld()->SweepSingleByChannel(Hit,From,To,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(30),Params);
            UE_LOG(LogTemp,Display,TEXT("ROBOCELL_KEEPER_LEG %s end=(%.0f,%.0f,%.0f) ahead=%s"),Leg.Name,KeeperEnds.Last().X,KeeperEnds.Last().Y,
                KeeperEnds.Last().Z,Blocked && Hit.GetComponent()?*FString::Printf(TEXT("%s/%s"),*GetNameSafe(Hit.GetActor()),*Hit.GetComponent()->GetName()):TEXT("none"));
        }
        if (Leg.Name==FString(TEXT("desk"))) KeeperReach=InReach==EReach::Console;
        if (Leg.Name==FString(TEXT("post"))) KeeperPost=InReach==EReach::Post;
        if (Leg.Name==FString(TEXT("cot"))) {
            // Before the shift the cot refuses: sleep comes after the shift.
            KeeperCot=InReach==EReach::Cot;
            Toast.Reset();
            TrySleep();
            KeeperCot=KeeperCot && SleepTime<0 && !Toast.IsEmpty();
        }
        ++KeeperLeg;
        KeeperLegTime=-1;
        return false;
    }
    // Use the desk, then step away: the view moves to the bench camera and back to the keeper.
    const int Step=KeeperLeg++-LegCount;
    if (Step==0) { UseConsole(true); return false; }
    if (Step==1) {
        KeeperDeskView=AtConsole && GetViewTarget()==CellCamera && FVector::Dist2D(Keeper->Feet(),ConsoleSpot)<5;
        UseConsole(false);
        return false;
    }
    const bool WalkView=Strolling() && GetViewTarget()==Keeper;
    const FVector* E=KeeperEnds.GetData();
    const bool Wall=E[0].Y>-1365 && E[0].Y<-1300, Door=E[1].Y<-1480, Fence=E[2].Y>-2700 && E[2].Y<-2550,
        Gate=E[3].X<4050 && E[3].X>3880, Bench=E[4].X<-250 && E[4].X>-300, Desk=E[5].Y<-276 && E[5].Y>-296,
        CotStop=E[6].X>-1880 && E[6].X<-1840 && E[6].Z<-115,   // beside the cot, not on it
        Belt=E[7].Y<-190 && E[7].Y>-240, PostStop=E[8].X>1680 && E[8].X<1745;
    const bool Pass=Keeper->HasBody() && KeeperSolids>500 && Wall && Door && Fence && Gate && Bench && Desk && KeeperReach &&
        KeeperDeskView && WalkView && CotStop && KeeperCot && Belt && PostStop && KeeperPost;
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_KEEPER_CHECK pass=%d body=%d solids=%d wall=%.0f door=%.0f fence=%.0f gate=%.0f bench=%.0f desk=%.0f cot=%.0f cot_z=%.0f belt=%.0f post=%.0f reach=%d desk_view=%d walk_view=%d rest=%d mail=%d"),
        Pass,Keeper->HasBody(),KeeperSolids,E[0].Y,E[1].Y,E[2].Y,E[3].X,E[4].X,E[5].Y,E[6].X,E[6].Z,E[7].Y,E[8].X,KeeperReach,KeeperDeskView,
        WalkView,KeeperCot,KeeperPost);
    FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);
    return true;
}
// Review shots and the headless checks drive the claw, so the keeper stands at the desk; -Walk=x,y,yaw places the
// keeper on the floor instead, for a shot of the walk.
bool ARoboCellPlayerController::PlaceKeeperForShot(const TCHAR* Cmd) {
    if (!Keeper) return false;
    FString Spot;
    if (FParse::Value(Cmd,TEXT("Walk="),Spot,false)) {
        TArray<FString> Parts;
        Spot.ParseIntoArray(Parts,TEXT(","));
        if (Parts.Num()>=3) {
            AtConsole=false;
            Look=FRotator(Parts.Num()>3?FCString::Atof(*Parts[3]):-14.f,FCString::Atof(*Parts[2]),0);
            Keeper->StandAt(FVector(FCString::Atof(*Parts[0]),FCString::Atof(*Parts[1]),-125),Look.Yaw);
            SetControlRotation(Look);
            if (Parts.Num()>4) Keeper->Boom->TargetArmLength=FCString::Atof(*Parts[4]);   // a closer look
            return true;
        }
    }
    AtConsole=true;
    Keeper->SetLantern(false);
    Keeper->StandAt(ConsoleSpot,ConsoleYaw);
    return true;
}
void ARoboCellPlayerController::UseConsole(bool bEnter) {
    if (!Keeper) return;
    AtConsole=bEnter;
    ReadingBoard=ReadingMail=false;
    Keeper->SetLantern(!bEnter);   // the work lamp lights the bench at the desk
    if (bEnter) {
        Keeper->StandAt(ConsoleSpot,ConsoleYaw);
        ResetGameView();
        CameraMode=0;
        bShowMouseCursor=true;
        SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    } else {
        Look=FRotator(-14,ConsoleYaw,0);   // behind the keeper, the bench ahead
        SetControlRotation(Look);
        bShowMouseCursor=false;
        SetInputMode(FInputModeGameOnly());
    }
    LastClawBits=-1;
    LastClawStick=FVector(1e9);   // the claw stick re-sends (zero, while walking) next tick
}
// Sleep is for after the shift: before it the cot says when the shift starts, during it when it ends.
void ARoboCellPlayerController::TrySleep() {
    using namespace RoboCell;
    const auto& W=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().workshop;
    const ClockPlan& K=W.data.clock;
    if (W.cycle.phase==DayPhase::Evening) { SleepTime=0; Slept=false; return; }
    Toast=W.cycle.phase==DayPhase::Morning?
        FString::Printf(TEXT("The shift starts at %s. Sleep after it."),*ARoboCellSky::ClockText(K.shiftStart)):
        FString::Printf(TEXT("Not during the shift. It ends at %s."),*ARoboCellSky::ClockText(K.shiftEnd));
    ToastTime=3.5f;
}
// Fade out, sleep through to the next wake (the same NextPhase the receipt's Space sends), wake by the cot, fade in.
void ARoboCellPlayerController::UpdateSleep(float Dt) {
    if (SleepTime<0) return;
    SleepTime+=Dt;
    if (!Slept && SleepTime>=SleepOut) {
        Slept=true;
        GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->Queue({ECellAction::NextPhase});
        if (Keeper) Keeper->StandAt(CotWake,0);
        Look=FRotator(-12,10,0);
        SetControlRotation(Look);
    }
    if (SleepTime>=SleepOut+SleepIn) SleepTime=-1;
}
float ARoboCellPlayerController::SleepDark() const {
    if (SleepTime<0) return 0;
    return SleepTime<SleepOut?SleepTime/SleepOut:FMath::Clamp(1.f-(SleepTime-SleepOut-.4f)/(SleepIn-.4f),0.f,1.f);
}
void ARoboCellPlayerController::ShowLetter(int Page) {
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    const auto& Post=Sim->State().workshop.post;
    if (Post.letters.empty()) return;
    MailPage=FMath::Clamp(Page,0,int(Post.letters.size())-1);
    if (!Post.letters[MailPage].read) Sim->Queue({ECellAction::ReadMail,MailPage});   // through Core, so replays keep it
}
TArray<int> ARoboCellPlayerController::BoardNotes() const {
    TArray<int> Notes;
    const auto& W=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().workshop;
    for (int Index:W.story.fired)
        if (W.data.beats[Index].kind==RoboCell::BeatKind::Note) Notes.Add(Index);
    return Notes;
}
float ARoboCellPlayerController::RitualAge() const {
    return RitualClock(GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State());
}
void ARoboCellPlayerController::UpdateKeeper(float Dt) {
    InReach=EReach::None;
    if (!Keeper || AtConsole) return;
    // Cards, the board and the Lab overlay hold you still; you can still look around.
    const bool Free=!Reading() && UnreadCards.IsEmpty() && !LabVisible && SleepTime<0;
    float MX=0,MY=0;
    GetInputMouseDelta(MX,MY);
    Look.Yaw+=MX*LookDegreesPerUnit+GetInputAnalogKeyState(EKeys::Gamepad_RightX)*StickLookDegrees*Dt;
    Look.Pitch=FMath::Clamp(Look.Pitch+MY*LookDegreesPerUnit+GetInputAnalogKeyState(EKeys::Gamepad_RightY)*StickLookDegrees*Dt,-65.f,35.f);
    SetControlRotation(Look);
    auto Key=[&](FKey K) { return Free && IsInputKeyDown(K)?1.f:0.f; };
    auto Stick=[&](FKey K) { return Free?GetInputAnalogKeyState(K):0.f; };
    const float Forward=FMath::Clamp(Key(EKeys::W)-Key(EKeys::S)+Stick(EKeys::Gamepad_LeftY),-1.f,1.f);
    const float Side=FMath::Clamp(Key(EKeys::D)-Key(EKeys::A)+Stick(EKeys::Gamepad_LeftX),-1.f,1.f);
    const FRotationMatrix Heading(FRotator(0,Look.Yaw,0));
    Keeper->AddMovementInput(Heading.GetUnitAxis(EAxis::X),Forward);
    Keeper->AddMovementInput(Heading.GetUnitAxis(EAxis::Y),Side);
    Keeper->SetRunning(Key(EKeys::LeftShift)>0 || Key(EKeys::RightShift)>0 || Key(EKeys::Gamepad_LeftThumbstick)>0);
    // What E would use: the desk within reach, else the board when you stand in front of it.
    const FVector At=Keeper->Feet();
    if (FVector::Dist2D(At,ConsolePendant)<ConsoleReachCm) InReach=EReach::Console;
    else if (FVector::Dist2D(At,Cot)<CotReachCm) InReach=EReach::Cot;
    else if (FVector::Dist2D(At,PostFace)<PostReachCm && At.X<PostFace.X) InReach=EReach::Post;
    else if (FMath::Abs(At.X-BoardFace.X)<BoardHalfWidth+40 && At.Y<BoardFace.Y && BoardFace.Y-At.Y<BoardReachCm) InReach=EReach::Board;
}
// Keys while walking. Returning true consumes the key: the Lab's single-letter shortcuts stay off.
bool ARoboCellPlayerController::KeeperPress(FName K) {
    if (SleepTime>=0) return true;   // asleep
    if (K=="Lab") return false;
    if (K=="ZoomIn" || K=="ZoomOut") {
        Keeper->Boom->TargetArmLength=FMath::Clamp(Keeper->Boom->TargetArmLength*(K=="ZoomIn"?.9f:1.1f),140.f,700.f);
        return true;
    }
    if (ReadingMail) {
        const int Pages=int(GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().workshop.post.letters.size());
        if (K=="Less" || K=="Axes") ShowLetter(FMath::Max(0,MailPage-1));                // Left or A
        else if (K=="More" || K=="Depth") ShowLetter(FMath::Min(Pages-1,MailPage+1));   // Right or D
        else if (K=="Elbow" || K=="FaultSelect" || K=="Back" || K=="Auto") ReadingMail=false;
        return true;
    }
    if (ReadingBoard) {
        const int Pages=BoardNotes().Num();
        if (K=="Less" || K=="Axes") BoardPage=FMath::Max(0,BoardPage-1);           // Left or A
        else if (K=="More" || K=="Depth") BoardPage=FMath::Min(Pages-1,BoardPage+1);   // Right or D
        else if (K=="Elbow" || K=="FaultSelect" || K=="Back" || K=="Auto") ReadingBoard=false;
        return true;
    }
    if (K=="Auto" || K=="Grip") {   // Space, or the gamepad's A
        if (!UnreadCards.IsEmpty()) UnreadCards.RemoveAt(0);
        else Keeper->Jump();
        return true;
    }
    if (K=="Elbow" || K=="Record") {   // E, or the gamepad's X
        if (!UnreadCards.IsEmpty()) return true;
        if (InReach==EReach::Console) UseConsole(true);
        else if (InReach==EReach::Cot) TrySleep();
        else if (InReach==EReach::Post) {
            const auto& Post=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().workshop.post;
            if (!Post.arrived || Post.letters.empty()) {
                Toast=FString::Printf(TEXT("No post yet. The lorry comes at %s"),
                    *ARoboCellSky::ClockText(GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().workshop.data.clock.lorry));
                ToastTime=3;
            } else {
                // Open on the first unread letter, or the first letter once all are read.
                int First=0;
                while (First<int(Post.letters.size()) && Post.letters[First].read) ++First;
                ReadingMail=true;
                ShowLetter(First<int(Post.letters.size())?First:0);
            }
        }
        else if (InReach==EReach::Board) {
            const int Pages=BoardNotes().Num();
            if (Pages) { ReadingBoard=true; BoardPage=Pages-1; }
            else { Toast=TEXT("Nothing is pinned on the board yet"); ToastTime=2.5f; }
        }
        return true;
    }
    return true;
}
void ARoboCellPlayerController::UpdateView() {
    if (!CellCamera) return;
    if (Strolling()) {
        // Walking: the keeper's own follow camera, except while the morning ritual glides from the board to it.
        FVector Eye;
        FRotator Rotation;
        if (RitualView(Eye,Rotation)) {
            auto* C=CellCamera->GetCameraComponent();
            C->SetProjectionMode(ECameraProjectionMode::Perspective);
            C->SetFieldOfView(FMath::Lerp(58.f,Keeper->Eye->FieldOfView,FMath::SmoothStep(RitualBoardHold,RitualGlideEnd,RitualAge())));
            CellCamera->SetActorLocationAndRotation(Eye,Rotation);
            if (GetViewTarget()!=CellCamera) SetViewTarget(CellCamera);
        } else if (GetViewTarget()!=Keeper) SetViewTarget(Keeper);
        return;
    }
    if (Keeper && GetViewTarget()!=CellCamera) SetViewTarget(CellCamera);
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
        if (Keeper) {
            // Order No. 1 (play-test 5): look down from under the crane runways and the lamp rows, with fixed clip
            // planes. Auto planes pulled the view origin back up through the hall and drew the crane over the cell.
            Eye.Z=Focus.Z+400;
            C->SetAutoCalculateOrthoPlanes(false);
            C->SetOrthoNearClipPlane(0);
            C->SetOrthoFarClipPlane(3000);
        }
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
    if (Strolling()) UpdateKeeper(Dt);
    else if (Walking) {
        float MX,MY; GetInputMouseDelta(MX,MY);
        if (IsInputKeyDown(EKeys::RightMouseButton)) { WalkYaw+=MX*.4f; WalkPitch=FMath::Clamp(WalkPitch+MY*.3f,-75.f,75.f); }
        const float Forward=int(IsInputKeyDown(EKeys::W))-int(IsInputKeyDown(EKeys::S));
        const float Side=int(IsInputKeyDown(EKeys::D))-int(IsInputKeyDown(EKeys::A));
        const FVector Move=FRotator(0,WalkYaw,0).RotateVector(FVector(Forward,Side,0)).GetSafeNormal();
        if (!Move.IsNearlyZero()) GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->Queue(
            {ECellAction::OperatorMove,0,CorePosition(Move*WalkSpeed*FMath::Min(Dt,.1f))});
    } else {
        // Drags measured in screen pixels. Right-drag orbits; middle-drag (or Ctrl + right-drag) pans the view over
        // the bench; the overhead view pans with right-drag.
        FVector2D Mouse;
        const bool HaveMouse=GetMousePosition(Mouse.X,Mouse.Y);
        const bool Right=IsInputKeyDown(EKeys::RightMouseButton), Middle=IsInputKeyDown(EKeys::MiddleMouseButton);
        const bool Ctrl=IsInputKeyDown(EKeys::LeftControl)||IsInputKeyDown(EKeys::RightControl);
        const FVector2D Drag=(Right||Middle) && HaveMouse && HadMouse?Mouse-LastMouse:FVector2D::ZeroVector;
        LastMouse=Mouse; HadMouse=HaveMouse;
        if (CameraMode==0 && Right && !Ctrl) {
            Yaw+=Drag.X*OrbitDegreesPerPixel;
            Pitch=FMath::Clamp(Pitch+Drag.Y*OrbitDegreesPerPixel*.75f,4.f,87.f);
        } else if ((CameraMode==0 && (Middle || (Right && Ctrl))) || (CameraMode==1 && (Right || Middle))) {
            const FVector Ahead=CameraMode==1?FVector(1,0,0):FRotator(0,Yaw+180,0).Vector();
            const FVector Across=CameraMode==1?FVector(0,1,0):FRotator(0,Yaw+270,0).Vector();
            Focus+=(Ahead*Drag.Y-Across*Drag.X)*Distance*PanPerPixel;   // grab the bench and drag it
            Focus.X=FMath::Clamp(Focus.X,-700.,700.); Focus.Y=FMath::Clamp(Focus.Y,-700.,700.);
        }
    }
    UpdateClaw();
    UpdateSleep(Dt);
    if (GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().workshop.enabled) { ProcessStory(); UpdateNaming(); }
    ToastTime=FMath::Max(0.f,ToastTime-Dt);
    UpdateView();
    ++Warmup;
    if (FParse::Param(FCommandLine::Get(),TEXT("RoboCellWorkshopCheck")) && Warmup>=2 && !WorkshopChecked)
        WorkshopChecked=StepWorkshopCheck();
    if (FParse::Param(FCommandLine::Get(),TEXT("RoboCellKeeperCheck")) && Warmup>=2 && !KeeperChecked)
        KeeperChecked=StepKeeperCheck(Dt);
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
// Crisp HUD text (play-test 5).
FSlateFontInfo ARoboCellHUD::FontAt(float Size,bool bBold) const {
    const UObject* Face=Roboto?static_cast<const UObject*>(Roboto.Get()):static_cast<const UObject*>(GEngine->GetMediumFont());
    return FSlateFontInfo(Face,FMath::Max(1.f,FMath::RoundToFloat(Size*Ui)),bBold?FName(TEXT("Bold")):FName(TEXT("Regular")));
}
void ARoboCellHUD::Write(const FString& Text,const FLinearColor& Color,float X,float Y,float Size,bool bBold) {
    if (!Canvas || Text.IsEmpty()) return;
    FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(X*Ui),FMath::RoundToFloat(Y*Ui)),FText::FromString(Text),FontAt(Size,bBold),Color);
    Canvas->DrawItem(Item);
}
FVector2D ARoboCellHUD::Measure(const FString& Text,float Size,bool bBold) const {
    if (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetRenderer()) {
        const FVector2D Pixels=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,FontAt(Size,bBold));
        return Pixels/Ui;
    }
    return FVector2D(Text.Len()*Size*.55f,Size*1.4f);
}
float ARoboCellHUD::Wide() const { return Canvas?Canvas->ClipX/Ui:1280; }
float ARoboCellHUD::Tall() const { return Canvas?Canvas->ClipY/Ui:720; }

// Order No. 1 HUD (docs/12): title, coins, the order ticket, tool, grip readout, workbench and the Program 001 note.
// Play-test 5: drawn in crisp Roboto at 720p units times Ui; walking shows the order, what E would use and where
// the desk and board are; the claw readout, receipt and compass show at the controls desk.
void ARoboCellHUD::DrawWorkshop(const RoboCell::App& S,ARoboCellPlayerController* PC) {
    using namespace RoboCell;
    if (!Roboto) Roboto=LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/Roboto.Roboto"));
    Ui=FMath::Clamp(Canvas->ClipY/720.f,.75f,3.f);
    const float WX=Wide(), HY=Tall();
    const auto& W=S.workshop;
    const FLinearColor Ink=FLinearColor::White, Panel(.016f,.031f,.036f,.88f), Amber(.98f,.62f,.16f), Dim(.66f,.71f,.73f);
    const FLinearColor Print(FColor(28,30,44)), Faint(FColor(110,108,118)), Green(.3f,.9f,.45f), Red(1,.35f,.25f);
    const UOrderNo1Data* Data=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->GameData();
    auto Title=[&](int Day) { return Data?Data->DayTitle(Day).ToString():FString::Printf(TEXT("Night %d"),Day); };
    const auto& Cycle=W.cycle;
    const bool Walk=PC->Strolling();
    const bool Card=!PC->UnreadCards.IsEmpty();
    // Title, night and coins.
    Box(Panel,20,18,318,72);
    Box(Amber,20,18,4,72);
    Write(TEXT("ORDER No. 1"),Ink,36,25,17,true);
    if (!W.keeperName.empty()) {   // the badge
        const FString Badge=UTF8_TO_TCHAR(W.keeperName.c_str());
        Write(Badge,Dim,326-Measure(Badge,12).X,28,12);
    }
    const ClockPlan& Clock=W.data.clock;
    Write(FString::Printf(TEXT("%s    %s    /    Coins  %d"),*Title(Cycle.day),*ARoboCellSky::ClockText(ARoboCellSky::ShownHour(W)),W.coins),Ink,36,58,12.5f);
    // Order ticket: today's task. Before the shift the night's orders are in the post (play-test 5, stage 3): until
    // they are read the ticket says where they are, and once read it lists tonight's tasks.
    float Y=104;
    const FLinearColor Ticket(.95f,.92f,.84f,.95f), ShopInk(FColor(112,92,76));
    auto ShopOf=[&](int Shop) { return Data?Data->ShopName(Shop).ToString():FString(); };
    if (Cycle.phase==DayPhase::Morning && W.post.unread()) {
        Box(Ticket,20,Y,268,62);
        Write(TEXT("TONIGHT"),Print,32,Y+8,13.5f,true);
        Write(W.post.arrived?FString::Printf(TEXT("%d letters at the post, by the dock"),W.post.unread()):
            FString::Printf(TEXT("The lorry brings them at %s"),*ARoboCellSky::ClockText(Clock.lorry)),ShopInk,32,Y+34,12);
        Y+=76;
    } else if (Cycle.phase==DayPhase::Morning) {
        const int N=int(W.tonight.size());
        Box(Ticket,20,Y,268,44+20*N);
        Write(FString::Printf(TEXT("TONIGHT   %d boxes"),N),Print,32,Y+8,13.5f,true);
        for (int I=0;I<N;++I) {
            const RoboCell::Order& O=W.tonight[I];
            Write(FString::Printf(TEXT("#%d   %s"),O.number,*ShopOf(O.shop)),ShopInk,32,Y+34+20*I,11.5f);
            const FString Toys=FString::Printf(TEXT("%d toys"),O.items());
            Write(Toys,Faint,276-Measure(Toys,11.5f).X,Y+34+20*I,11.5f);
        }
        Y+=58+20*N;
    } else {
        const int Lines=[&]{ int N=0; for (int K=0;K<TOY_KINDS;++K) N+=W.order.need[K]>0; return N; }();
        Box(Ticket,20,Y,268,62+22*Lines);
        Write(FString::Printf(TEXT("ORDER  #%d"),W.order.number),Print,32,Y+8,13.5f,true);
        Write(FString::Printf(TEXT("box %d of %d"),FMath::Min(Cycle.ordersToday+1,dayPlan(W).orders),dayPlan(W).orders),Faint,190,Y+11,11.5f);
        Write(ShopOf(W.order.shop),ShopInk,32,Y+32,12);
        Y+=56;
        for (int K=0;K<TOY_KINDS;++K) {
            if (!W.order.need[K]) continue;
            const bool Done=W.order.have[K]>=W.order.need[K];
            Write(FString::Printf(TEXT("%s  %d / %d   %s"),Done?TEXT("[x]"):TEXT("[ ]"),W.order.have[K],W.order.need[K],
                UTF8_TO_TCHAR(W.data.catalog.toys[K].name.c_str())),Done?FLinearColor(FColor(40,120,60)):Print,32,Y,12.5f);
            Y+=22;
        }
        Y+=14;
    }
    // The shift's hours (play-test 5, stage 2): when it starts, when it ends, or that you are off duty.
    const FString Hours=Cycle.phase==DayPhase::Morning?FString::Printf(TEXT("Shift  %s - %s   target %d boxes"),
            *ARoboCellSky::ClockText(Clock.shiftStart),*ARoboCellSky::ClockText(Clock.shiftEnd),dayPlan(W).orders):
        Cycle.phase==DayPhase::Shift?FString::Printf(TEXT("Shift ends  %s   %d of %d boxes"),*ARoboCellSky::ClockText(Clock.shiftEnd),
            Cycle.ordersToday,dayPlan(W).orders):
        FString::Printf(TEXT("Off duty   the next shift starts at %s"),*ARoboCellSky::ClockText(Clock.shiftStart));
    Write(Hours,Dim,24,Y,12);
    Y+=22;
    if (W.ordersDone>0)
        Write(FString::Printf(TEXT("Last box  %s  +%d"),W.lastStars==3?TEXT("***"):W.lastStars==2?TEXT("** "):TEXT("*  "),W.lastPayout),Dim,24,Y,12);
    if (!Walk) {
        // Tool and grip readout, at the desk.
        const float X=WX-292;   // 272 wide: "Holding   move it over the box" fits (play-test 5)
        Box(Panel,X,18,272,106);
        Write(FString::Printf(TEXT("Tool   %s%s"),UTF8_TO_TCHAR(W.data.catalog.tool(W.tool).name.c_str()),W.padLevel?TEXT(" + pads"):TEXT("")),Ink,X+12,26,12.5f);
        int Toy;
        const auto Grip=previewGrip(S,Toy);
        if (S.arm.heldPart>=0) {
            // Play-test 4: say plainly whether a drop now lands in the box (the guide on the bench shows where).
            const bool Over=overOrderBox(S,S.parts[S.arm.heldPart].pos);
            Write(Over?TEXT("Over the box   Space to drop"):TEXT("Holding   move it over the box"),Over?Green:Amber,X+12,50,12.5f);
        }
        else if (Cycle.phase!=DayPhase::Shift) Write(Cycle.phase==DayPhase::Morning?TEXT("Before the shift"):TEXT("Off duty"),Dim,X+12,50,12.5f);
        else if (Toy>=0) {
            const TCHAR* Word=Grip.outcome==GripOutcome::Secure?TEXT("secure"):Grip.outcome==GripOutcome::Wobbly?TEXT("wobbly"):TEXT("will slip");
            const FLinearColor C=Grip.outcome==GripOutcome::Secure?Green:Grip.outcome==GripOutcome::Wobbly?Amber:Red;
            Write(FString::Printf(TEXT("Grip  %d%%  %s"),FMath::RoundToInt(Grip.quality*100),Word),C,X+12,50,12.5f);
            if (clawResting(S) && S.pose.tip.y>S.parts[Toy].pos.y+W.data.catalog.toy(ToyKind(S.parts[Toy].kind)).height*.8f)
                Write(TEXT("Jaws on top of a toy: lift and line up"),Amber,X+12,72,12);
            else Write(FString::Printf(TEXT("centre %d%%   angle %d%%   tool %d%%"),FMath::RoundToInt(Grip.centre*100),
                FMath::RoundToInt(Grip.alignment*100),FMath::RoundToInt(Grip.fit*100)),Dim,X+12,72,12);
        } else Write(TEXT("Move over a toy"),Dim,X+12,50,12.5f);
        Write(W.owned[int(Upgrade::VJaws)]?TEXT("T  Swap tool     B  Workbench"):TEXT("B  Workbench"),Dim,X+12,96,12);
        if (PC->ShopOpen) {
            Box(Panel,X,130,272,30+28*int(Upgrade::Count));
            Write(TEXT("WORKBENCH"),Amber,X+12,136,12.5f,true);
            for (int U=0;U<int(Upgrade::Count);++U)
                Write(W.owned[U]?FString::Printf(TEXT("%d  %s   owned"),U+1,UTF8_TO_TCHAR(W.data.upgrades[U].name.c_str())):
                    !upgradeAvailable(W,Upgrade(U))?FString::Printf(TEXT("%d  %s   from %s"),U+1,UTF8_TO_TCHAR(W.data.upgrades[U].name.c_str()),*Title(W.data.upgrades[U].fromDay)):
                    FString::Printf(TEXT("%d  %s   %d coins"),U+1,UTF8_TO_TCHAR(W.data.upgrades[U].name.c_str()),W.data.upgrades[U].cost),
                    W.owned[U]||(upgradeAvailable(W,Upgrade(U)) && W.coins>=W.data.upgrades[U].cost)?Ink:Dim,X+12,160+28*U,12);
        }
        // The teach pendant (night 3): the program, and its keys.
        if (pendantOwned(S)) {
            const Pendant& P=W.pendant;
            const bool Loops=pendantLoopsOwned(S);
            const float PY=PC->ShopOpen?140+28*int(Upgrade::Count)+10:130;
            const int N=int(P.points.size());
            Box(Panel,X,PY,272,Loops?106:84);
            Box(Amber,X,PY,272,3);
            Write(TEXT("TEACH PENDANT"),Amber,X+12,PY+10,12.5f,true);
            const FString Arm=W.armName.empty()?FString(TEXT("the arm")):FString(UTF8_TO_TCHAR(W.armName.c_str()));
            Write(Arm,Dim,X+260-Measure(Arm,12).X,PY+11,12);
            FString Line=P.playing?FString::Printf(TEXT("Playing   waypoint %d of %d"),P.next+1,N):
                N==0?FString(TEXT("No waypoints yet")):FString::Printf(TEXT("%d waypoint%s"),N,N==1?TEXT(""):TEXT("s"));
            if (P.playing && P.loops>1) Line+=FString::Printf(TEXT("   pass %d of %d"),P.loops-P.passesLeft+1,P.loops);
            else if (!P.playing && Loops) Line+=FString::Printf(TEXT("    x%d    %d%%"),P.loops,P.speedPercent);
            Write(Line,P.playing?Green:Ink,X+12,PY+34,12.5f);
            Write(P.playing?TEXT("Enter  Stop     (or take the stick)"):TEXT("P  Mark     Enter  Play     Bksp  Undo"),Dim,X+12,PY+58,12);
            if (Loops) Write(TEXT("[ ]  Loops          - =  Speed"),Dim,X+12,PY+80,12);
        }
    }
    // The program's waypoints on the bench: numbered, joined in order, green where the jaws are closed.
    if (Cycle.phase==DayPhase::Shift && !Walk && PC->CameraMode!=2 && pendantOwned(S) && !W.pendant.points.empty()) {
        const Pendant& P=W.pendant;
        FVector2D Previous(0,0);
        bool HasPrevious=false;
        for (int I=0;I<int(P.points.size());++I) {
            const FVector At=Project(CellPosition(P.points[I].at));
            if (At.Z<=0) { HasPrevious=false; continue; }
            const FVector2D Here(At.X,At.Y);
            if (HasPrevious) DrawLine(Previous.X,Previous.Y,Here.X,Here.Y,FLinearColor(.98f,.62f,.16f,.5f),1.5f*Ui);
            Previous=Here;
            HasPrevious=true;
        }
        // Waypoints in the same place (over the box: closed, then open) share one label, "1 2". A faint plumb line ties
        // each label to the bench under it, since a carry is taught well above the toys.
        TArray<bool> Shown;
        Shown.Init(false,int(P.points.size()));
        for (int I=0;I<int(P.points.size());++I) {
            if (Shown[I]) continue;
            const FVector At=Project(CellPosition(P.points[I].at));
            if (At.Z<=0) continue;
            const FVector Floor=Project(CellPosition(RoboCell::Vec3(P.points[I].at.x,0,P.points[I].at.z)));
            if (Floor.Z>0) DrawLine(At.X,At.Y,Floor.X,Floor.Y,FLinearColor(.98f,.62f,.16f,.25f),1.f*Ui);
            TArray<int> Group;
            for (int J=I;J<int(P.points.size());++J)
                if (!Shown[J] && (P.points[J].at-P.points[I].at).length()<.02f) { Group.Add(J); Shown[J]=true; }
            bool Next=false;
            float Width=0;
            for (int J:Group) { Next|=P.playing && J==P.next; Width+=Measure(FString::FromInt(J+1),11.5f,true).X+6; }
            Width-=6;
            const float H=Measure(TEXT("8"),11.5f,true).Y, SX=At.X/Ui, SY=At.Y/Ui;
            Box(Next?FLinearColor(.98f,.62f,.16f,.9f):FLinearColor(.016f,.031f,.036f,.75f),SX-Width*.5f-6,SY-H*.5f-3,Width+12,H+6);
            float LX=SX-Width*.5f;
            for (int J:Group) {
                const FString Number=FString::FromInt(J+1);
                const bool Target=P.playing && J==P.next;
                Write(Number,Target?FLinearColor(FColor(28,30,44)):P.points[J].closed?Green:Amber,LX,SY-H*.5f-1,11.5f,true);
                LX+=Measure(Number,11.5f,true).X+6;
            }
        }
    }
    // Message line (grip results, slip reasons, payouts).
    if (S.messageTime>0) {
        const FString Message=UTF8_TO_TCHAR(S.message.c_str());
        const FVector2D M=Measure(Message,14);
        Box(Panel,WX*.5f-M.X*.5f-14,HY-114,M.X+28,36);
        Write(Message,Ink,WX*.5f-M.X*.5f,HY-108,14);
    }
    for (TActorIterator<ARoboCellArm> It(GetWorld());It;++It)
        if (const int Ghost=It->ProgramGhostState()) {
            const FString Note=Ghost==1?TEXT("PROGRAM 001   playing"):TEXT("PROGRAM 001   INTERRUPTED");
            Write(Note,Amber,WX*.5f-Measure(Note,13.5f,true).X*.5f,26,13.5f,true);
        }
    if (PC->ToastTime>0 && !PC->Toast.IsEmpty()) {
        const FVector2D M=Measure(PC->Toast,12.5f);
        Box(Panel,WX*.5f-M.X*.5f-12,58,M.X+24,30);
        Write(PC->Toast,Amber,WX*.5f-M.X*.5f,63,12.5f);
    }
    // Walking: faint labels over the desk's stack light and the board, so you can find them from across the hall, only
    // while nothing stands between you and them (play-test 5: the label showed through walls).
    if (Walk && !Card && !PC->Reading()) {
        auto Marker=[&](const FVector& At,const TCHAR* Label) {
            const FVector Screen=Project(At);
            const FVector Keeper=PC->Keeper?PC->Keeper->GetActorLocation():At;
            if (Screen.Z<=0 || FVector::Dist(Keeper,At)>2400) return;
            const FVector Eye=PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraLocation():Keeper;
            FCollisionQueryParams Sight(TEXT("RoboCellMarker"),false,PC->Keeper);
            FHitResult Hit;
            if (GetWorld()->LineTraceSingleByChannel(Hit,Eye,At,ECC_Visibility,Sight) && Hit.Distance<FVector::Dist(Eye,At)-45) return;
            const FVector2D M=Measure(Label,11,true);
            const float SX=Screen.X/Ui, SY=Screen.Y/Ui;
            Box(FLinearColor(.016f,.031f,.036f,.6f),SX-M.X*.5f-8,SY-M.Y-6,M.X+16,M.Y+6);
            Write(Label,FLinearColor(.95f,.8f,.5f,.95f),SX-M.X*.5f,SY-M.Y-4,11,true);
        };
        Marker(FVector(-243,-182,82),TEXT("CONTROLS"));
        Marker(FVector(270,674,250),TEXT("BOARD"));
        Marker(FVector(1770,-330,70),TEXT("POST"));
    }
    // Morning: the night's title over the ritual (walking, only while the ritual plays). Evening at the desk: the
    // receipt and, some nights, a notebook page.
    const FLinearColor Paper(.96f,.94f,.88f,.97f);
    const float Age=PC->RitualAge();
    if (Cycle.phase==DayPhase::Morning && !Card && !PC->Reading() && (!Walk || (Age>=0 && Age<RitualGlideEnd+2.5f))) {
        const FString Name=Title(Cycle.day);
        const FVector2D M=Measure(Name,30,true);
        Write(Name,Ink,WX*.5f-M.X*.5f,HY*.72f,30,true);
    }
    if (PC->Naming) {
        // The badge, or the arm's name (docs/12 §21): type, Enter; Esc keeps the suggestion.
        const bool bArm=PC->Naming==2;
        const FString Suggested=Data?Data->SuggestedName(bArm).ToString():FString(bArm?TEXT("Moth"):TEXT("Keeper"));
        const float CW=520, CH=262, CX=WX*.5f-CW*.5f, CY=HY*.5f-CH*.5f-30;
        Box(Paper,CX,CY,CW,CH);
        Box(Amber,CX,CY,CW,4);
        Write(bArm?TEXT("THE ARM'S NAME"):TEXT("YOUR BADGE"),Print,CX+28,CY+22,19,true);
        Write(bArm?FString::Printf(TEXT("M. called the arm %s."),*Suggested):FString(TEXT("Meridian Works left a badge and a pen.")),
            Print,CX+28,CY+62,13.5f);
        Write(bArm?TEXT("What will you call it?"):TEXT("What name goes on it?"),Print,CX+28,CY+86,13.5f);
        Box(FLinearColor(1,1,1,.9f),CX+28,CY+118,CW-56,44);
        Box(FLinearColor(FColor(150,96,40)),CX+28,CY+160,CW-56,2);
        const bool Caret=FMath::Fmod(GetWorld()->GetRealTimeSeconds(),1.f)<.6f;
        if (PC->NameDraft.IsEmpty()) Write(Suggested+(Caret?TEXT("|"):TEXT("")),Faint,CX+40,CY+126,20);
        else Write(PC->NameDraft+(Caret?TEXT("|"):TEXT("")),Print,CX+40,CY+126,20,true);
        Write(TEXT("Letters, numbers, spaces, - ' .   Up to 16."),Faint,CX+28,CY+174,11.5f);
        Write(FString::Printf(TEXT("Enter  Done        Esc  Keep \"%s\""),*Suggested),Faint,CX+28,CY+CH-36,11.5f);
    } else if (Card) {
        const UStoryBeatAsset* Beat=Data?Data->Beat(PC->UnreadCards[0]):nullptr;
        TArray<FString> Body;
        (Beat?Beat->Body.ToString():FString(UTF8_TO_TCHAR(W.data.beats[PC->UnreadCards[0]].id.c_str()))).ParseIntoArray(Body,TEXT("\n"));
        const float CW=540, CH=126+26*Body.Num(), CX=WX*.5f-CW*.5f, CY=HY*.5f-CH*.5f-30;
        Box(Paper,CX,CY,CW,CH);
        Box(Amber,CX,CY,CW,4);
        if (Beat) Write(Beat->Title.ToString(),Print,CX+28,CY+22,19,true);
        for (int L=0;L<Body.Num();++L) Write(Body[L],Print,CX+28,CY+64+26*L,13.5f);
        if (Beat && !Beat->Signature.IsEmpty()) {
            const FString Sign=TEXT("- ")+Beat->Signature.ToString();
            Write(Sign,Print,CX+CW-28-Measure(Sign,13.5f).X,CY+CH-52,13.5f);
        }
        Write(TEXT("Space  Close"),Faint,CX+28,CY+CH-30,11.5f);
    } else if (PC->ReadingMail && !W.post.letters.empty()) {
        // The night's post (play-test 5, stage 3): an order from a shop, or a note from M. Reading it makes it a task.
        const int Page=FMath::Clamp(PC->MailPage,0,int(W.post.letters.size())-1);
        const RoboCell::Letter& L=W.post.letters[Page];
        FString From, Heading, Sign, Done;
        TArray<FString> Body;
        if (L.kind==RoboCell::LetterKind::Note) {
            const UStoryBeatAsset* Beat=Data?Data->Beat(L.ref):nullptr;
            From=TEXT("From M.");
            if (Beat) {
                Heading=Beat->Title.ToString();
                Beat->Body.ToString().ParseIntoArray(Body,TEXT("\n"));
                if (!Beat->Signature.IsEmpty()) Sign=TEXT("- ")+Beat->Signature.ToString();
            }
            Done=TEXT("Pinned on the board");
        } else if (L.ref>=0 && L.ref<int(W.tonight.size())) {
            const RoboCell::Order& O=W.tonight[L.ref];
            From=FString::Printf(TEXT("From %s"),*ShopOf(O.shop));
            Heading=FString::Printf(TEXT("ORDER  #%d"),O.number);
            Body.Add(TEXT("Please pack for us:"));
            for (int K=0;K<TOY_KINDS;++K)
                if (O.need[K]) Body.Add(FString::Printf(TEXT("      %d  x  %s"),O.need[K],UTF8_TO_TCHAR(W.data.catalog.toys[K].name.c_str())));
            Sign=W.keeperName.empty()?FString(TEXT("Thank you, night keeper")):
                FString::Printf(TEXT("Thank you, %s"),UTF8_TO_TCHAR(W.keeperName.c_str()));
            Done=FString::Printf(TEXT("On tonight's list: box %d of %d"),L.ref+1,int(W.tonight.size()));
        }
        const float CW=520, CH=168+26*Body.Num(), CX=WX*.5f-CW*.5f, CY=HY*.5f-CH*.5f-30;
        Box(FLinearColor(.97f,.96f,.92f,.98f),CX,CY,CW,CH);   // a letter
        Box(FLinearColor(FColor(150,96,40)),CX,CY,CW,4);
        Write(FString::Printf(TEXT("THE POST   %d of %d"),Page+1,int(W.post.letters.size())),Faint,CX+28,CY+16,11,true);
        Write(From,FLinearColor(FColor(112,92,76)),CX+CW-28-Measure(From,12).X,CY+16,12);
        Write(Heading,Print,CX+28,CY+42,18,true);
        for (int I=0;I<Body.Num();++I) Write(Body[I],Print,CX+28,CY+82+26*I,13.5f);
        if (!Sign.IsEmpty()) Write(Sign,Print,CX+CW-28-Measure(Sign,13.5f).X,CY+CH-60,13.5f);
        Write(Done,FLinearColor(FColor(40,120,60)),CX+28,CY+CH-30,11.5f,true);
    } else if (PC->ReadingBoard) {
        // M.'s notes from the board, readable (play-test 5: the pinned text was too small and soft to read).
        const TArray<int> Notes=PC->BoardNotes();
        const int Page=FMath::Clamp(PC->BoardPage,0,FMath::Max(0,Notes.Num()-1));
        const UStoryBeatAsset* Beat=Data && Notes.IsValidIndex(Page)?Data->Beat(Notes[Page]):nullptr;
        TArray<FString> Body;
        if (Beat) Beat->Body.ToString().ParseIntoArray(Body,TEXT("\n"));
        const float CW=520, CH=150+26*Body.Num(), CX=WX*.5f-CW*.5f, CY=HY*.5f-CH*.5f-30;
        Box(FLinearColor(.99f,.93f,.62f,.98f),CX,CY,CW,CH);   // a yellow note
        Write(FString::Printf(TEXT("ON THE BOARD   %d of %d"),Page+1,Notes.Num()),Faint,CX+28,CY+16,11,true);
        if (Beat) Write(Beat->Title.ToString(),Print,CX+28,CY+40,18,true);
        for (int L=0;L<Body.Num();++L) Write(Body[L],Print,CX+28,CY+80+26*L,13.5f);
        if (Beat && !Beat->Signature.IsEmpty()) {
            const FString Sign=TEXT("- ")+Beat->Signature.ToString();
            Write(Sign,Print,CX+CW-28-Measure(Sign,13.5f).X,CY+CH-52,13.5f);
        }
    } else if (Cycle.phase==DayPhase::Evening && !Walk) {
        const Receipt& R=Cycle.today;
        const UStoryBeatAsset* Page=Data && PC->LatestPageDay==Cycle.day?Data->Beat(PC->LatestPage):nullptr;
        TArray<FString> PageLines;
        if (Page) Page->Body.ToString().ParseIntoArray(PageLines,TEXT("\n"));
        const float RW=470, RH=236+(Page?52+22*PageLines.Num():0), RX=WX*.5f-RW*.5f, RY=FMath::Max(110.f,HY*.5f-RH*.5f-20);
        Box(Paper,RX,RY,RW,RH);
        Box(Amber,RX,RY,RW,4);
        Write(FString::Printf(TEXT("%s   RECEIPT"),*Title(Cycle.day).ToUpper()),Print,RX+24,RY+18,16,true);
        if (!W.keeperName.empty()) {
            const FString Who=W.armName.empty()?FString(UTF8_TO_TCHAR(W.keeperName.c_str())):
                FString::Printf(TEXT("%s and %s"),UTF8_TO_TCHAR(W.keeperName.c_str()),UTF8_TO_TCHAR(W.armName.c_str()));
            Write(Who,Faint,RX+RW-24-Measure(Who,12).X,RY+21,12);
        }
        auto Row=[&](float RowY,const TCHAR* Label,const FString& Value) {
            Write(Label,Print,RX+24,RowY,13);
            Write(Value,Print,RX+RW-24-Measure(Value,13).X,RowY,13);
        };
        Row(RY+60,TEXT("Boxes packed"),FString::FromInt(R.orders));
        Row(RY+84,TEXT("Stars"),FString::Printf(TEXT("%d of %d"),R.stars,3*R.orders));
        Row(RY+108,TEXT("Earned"),FString::Printf(TEXT("+%d"),R.earned));
        Row(RY+132,TEXT("Arm power"),FString::Printf(TEXT("-%d"),R.electricity));
        Box(FLinearColor(.5f,.5f,.52f),RX+24,RY+158,RW-48,1);
        Row(RY+166,TEXT("Tonight"),FString::Printf(TEXT("+%d"),R.net()));
        Row(RY+190,TEXT("Coins"),FString::FromInt(W.coins));
        if (Page) {
            Write(FString::Printf(TEXT("From the founder's notebook:  %s"),*Page->Title.ToString()),FLinearColor(FColor(150,96,40)),RX+24,RY+228,13,true);
            for (int L=0;L<PageLines.Num();++L) Write(PageLines[L],Print,RX+24,RY+254+22*L,12.5f);
        }
    }
    // What E would use, just above the help bar (above the message line while one shows).
    if (Walk && !Card && !PC->Reading() && PC->InReach!=ARoboCellPlayerController::EReach::None) {
        const FString Use=PC->InReach==ARoboCellPlayerController::EReach::Console?
            FString(Cycle.phase==DayPhase::Morning?TEXT("E   Use the controls  (start the shift)"):TEXT("E   Use the controls")):
            PC->InReach==ARoboCellPlayerController::EReach::Cot?
            (Cycle.phase==DayPhase::Evening?FString::Printf(TEXT("E   Sleep until %s"),*ARoboCellSky::ClockText(Clock.wake)):FString(TEXT("E   Rest  (after the shift)"))):
            PC->InReach==ARoboCellPlayerController::EReach::Post?
            (!W.post.arrived?FString::Printf(TEXT("E   The post  (the lorry comes at %s)"),*ARoboCellSky::ClockText(Clock.lorry)):
             W.post.unread()?FString::Printf(TEXT("E   Read the mail  (%d new)"),W.post.unread()):FString(TEXT("E   Read the mail"))):
            FString(TEXT("E   Read the board"));
        const FVector2D M=Measure(Use,14,true);
        const float UY=S.messageTime>0?HY-162:HY-116;
        Box(Panel,WX*.5f-M.X*.5f-16,UY,M.X+32,38);
        Box(Amber,WX*.5f-M.X*.5f-16,UY,4,38);
        Write(Use,Ink,WX*.5f-M.X*.5f,UY+8,14,true);
    }
    const float Bottom=HY-60;
    Box(Panel,20,Bottom,WX-40,42);
    const FString Away=PC->Keeper?TEXT("     Tab  Step away"):TEXT("");
    const FString Help=PC->Naming?FString(TEXT("Type a name     Backspace  Delete     Enter  Done     Esc  Keep the suggestion")):
        Card?FString(TEXT("Space  Close the card")):
        PC->ReadingBoard?FString(TEXT("A / D  Turn the notes     E  Done")):
        PC->ReadingMail?FString(TEXT("A / D  Turn the letters     E  Done")):
        Walk?FString(TEXT("WASD  Walk     Shift  Run     Space  Jump     Mouse  Look     Wheel  Camera     E  Use")):
        Cycle.phase==DayPhase::Morning?FString(TEXT("Space  Start the shift"))+Away:
        Cycle.phase==DayPhase::Evening?FString::Printf(TEXT("B  Workbench     Space  Sleep until %s (%s)"),*ARoboCellSky::ClockText(Clock.wake),*Title(Cycle.day+1))+Away:
        FString(TEXT("WASD  Move     Q / E  Lower / Raise     R / F  Turn jaws     Space  Grip / Release     Shift  Gentle     RMB  Orbit     MMB  Pan     Home  View"))+Away;
    Write(Help,Ink,34,Bottom+12,11.5f);
    // Bench compass (play-test 4): W, A, S and D written on the bench around the claw, where each key moves it.
    if (Cycle.phase==DayPhase::Shift && PC->CameraMode!=2 && !Walk) {
        const FVector Ground(CellPosition(S.pose.tip).X,CellPosition(S.pose.tip).Y,1);
        const TCHAR* Letters[]={TEXT("W"),TEXT("D"),TEXT("S"),TEXT("A")};
        for (int I=0;I<4;++I) {
            const FVector At=Project(Ground+FRotator(0,PC->ClawAxesYaw+90*I,0).Vector()*30);
            if (At.Z<=0) continue;
            const FVector2D M=Measure(Letters[I],13,true);
            Write(Letters[I],FLinearColor(.85f,.88f,.9f,.8f),At.X/Ui-M.X*.5f,At.Y/Ui-M.Y*.5f,13,true);
        }
    }
    // Sleeping: the screen goes dark, the night's title shows, and the keeper wakes by the cot.
    if (const float Dark=PC->SleepDark(); Dark>0) {
        Box(FLinearColor(0,0,0,Dark),0,0,WX,HY);
        if (Dark>.85f) {
            const FString Name=Title(Cycle.day);
            const FVector2D M=Measure(Name,30,true);
            Write(Name,FLinearColor(1,1,1,(Dark-.85f)/.15f),WX*.5f-M.X*.5f,HY*.5f-M.Y*.5f,30,true);
        }
    }
}
