#include "RoboCellGameMode.h"
#include "RoboCellArm.h"
#include "RoboCellSimSubsystem.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/LightComponent.h"
#include "Engine/DirectionalLight.h"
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

ARoboCellGameMode::ARoboCellGameMode() {
    PlayerControllerClass=ARoboCellPlayerController::StaticClass();
    HUDClass=ARoboCellHUD::StaticClass();
    DefaultPawnClass=nullptr;
}
void ARoboCellGameMode::StartPlay() {
    for (int I=0;I<2;++I) {
        auto* L=GetWorld()->SpawnActor<ADirectionalLight>();
        L->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        L->SetActorRotation(I?FRotator(-24,155,0):FRotator(-55,-35,0));
        L->GetLightComponent()->SetIntensity(I?1.4f:4.2f);
        L->GetLightComponent()->SetLightColor(I?FLinearColor(.76f,.86f,1):FLinearColor(1,.94f,.85f));
        L->GetLightComponent()->SetCastShadows(!I);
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
    Map(TEXT("Mode"),EKeys::M); Map(TEXT("Auto"),EKeys::SpaceBar);
    Map(TEXT("Grip"),EKeys::G); Map(TEXT("Elbow"),EKeys::E);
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
    CellCamera=GetWorld()->SpawnActor<ACameraActor>();
    SetViewTarget(CellCamera);
    SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    const TCHAR* Cmd=FCommandLine::Get();
    FParse::Value(Cmd,TEXT("RoboCellShot="),Shot);
    FString Mark;
    FParse::Value(Cmd,TEXT("Cam="),Mark);
    if (Mark==TEXT("Cell_Top")) CameraMode=1;
    if (Mark==TEXT("Gripper_Cam")) CameraMode=2;
    if (!Shot.IsEmpty()) {
        auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
        Sim->FrozenForCapture=true;
        if (FParse::Param(Cmd,TEXT("Auto"))) Sim->Queue({ECellAction::Auto});
        float Seconds=0;
        FParse::Value(Cmd,TEXT("Sim="),Seconds);
        Sim->Advance(FMath::RoundToInt(FMath::Clamp(Seconds,0.f,240.f)*60));
    }
    UpdateView();
}
void ARoboCellPlayerController::Press(FName K) {
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    auto& S=Sim->State();
    if (K=="Camera") CameraMode=(CameraMode+1)%3;
    else if (K=="ZoomIn" || K=="ZoomOut") Distance=FMath::Clamp(Distance*(K=="ZoomIn"?.9f:1.1f),200.f,1500.f);
    else if (K=="Mode") Sim->Queue({ECellAction::Mode});
    else if (K=="Auto") Sim->Queue({ECellAction::Auto});
    else if (K=="Grip") Sim->Queue({ECellAction::Grip});
    else if (K=="Elbow") Sim->Queue({ECellAction::Elbow});
    else if (K=="Reset") Sim->Queue({ECellAction::Reset});
    else if (K=="More" || K=="Less") Sim->Queue({ECellAction::Step,K=="More"?1:-1});
    else if (K=="Next" || K=="Previous") Sim->Queue({ECellAction::Select,S.arm.selectedJoint+(K=="Next"?1:-1)});
    else if (K=="Pick" && S.arm.mode==RoboCell::MODE_IK) {
        FHitResult Hit;
        if (GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility),true,Hit)) {
            auto P=CorePosition(Hit.ImpactPoint);
            if (auto* Part=Cast<ARoboCellPart>(Hit.GetActor())) {
                P=partGraspPoint(S.parts[Part->Index]); P.y+=.02f;
            } else P.y+=.3f;
            Sim->Queue({ECellAction::Target,0,P});
        }
    } else if (K.ToString().StartsWith(TEXT("J"))) Sim->Queue({ECellAction::Select,FCString::Atoi(*K.ToString().Mid(1))-1});
}
void ARoboCellPlayerController::UpdateView() {
    if (!CellCamera) return;
    auto* C=CellCamera->GetCameraComponent();
    C->SetConstraintAspectRatio(false);
    C->SetProjectionMode(CameraMode==1 ? ECameraProjectionMode::Orthographic : ECameraProjectionMode::Perspective);
    C->SetFieldOfView(CameraMode==2?85:58);
    FVector Eye;
    FRotator Rotation;
    if (CameraMode==2) {
        auto& F=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().pose.frame[4];
        auto Axis=F.column(0),Up=F.column(1);
        Eye=CellPosition(F.translation()-Axis*.55f+Up*.38f);
        Rotation=FRotationMatrix::MakeFromXZ(CellPosition(F.translation()+Axis*1.2f)-Eye,CellPosition(Up)).Rotator();
    } else if (CameraMode==1) {
        C->SetOrthoWidth(Distance*TopWidthFactor);
        Eye=Focus+FVector(0,0,900); Rotation=FRotator(-90,0,0);
    } else {
        Eye=Focus+FRotator(Pitch,Yaw,0).Vector()*Distance;
        Rotation=(Focus-Eye).Rotation();
    }
    CellCamera->SetActorLocationAndRotation(Eye,Rotation);
}
void ARoboCellPlayerController::PlayerTick(float Dt) {
    Super::PlayerTick(Dt);
    if (!CellCamera) return;
    if (IsInputKeyDown(EKeys::RightMouseButton)) {
        float X,Y; GetInputMouseDelta(X,Y);
        if (CameraMode==0) { Yaw+=X*.4f; Pitch=FMath::Clamp(Pitch-Y*.3f,4.f,87.f); }
        else if (CameraMode==1) Focus+=FVector(Y,-X,0)*Distance*.001;
    }
    UpdateView();
    ++Warmup;
    if (Warmup==2 && FParse::Param(FCommandLine::Get(),TEXT("RoboCellWorldCheck"))) CheckWorld();
    if (!Shot.IsEmpty() && !ShotRequested && Warmup>=90) Capture();
}
void ARoboCellPlayerController::Capture() {
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) return;
#endif
    FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("docs/reviews/GATE-03"));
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
    FPlatformMisc::RequestExitWithStatus(false,Success?0:1);
}
void ARoboCellHUD::DrawHUD() {
    Super::DrawHUD();
    if (!Canvas) return;
    auto* PC=Cast<ARoboCellPlayerController>(PlayerOwner);
    if (!PC) return;
    auto& S=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State();
    const TCHAR* Modes[]={TEXT("Manual"),TEXT("IK"),TEXT("Auto")};
    const TCHAR* Cameras[]={TEXT("Orbit"),TEXT("Top"),TEXT("Gripper")};
    auto Ink=FLinearColor::White;
    DrawRect(FLinearColor(.016f,.031f,.036f,.9f),20,18,318,80);
    DrawRect(FLinearColor(.98f,.46f,.07f),20,18,4,80);
    DrawText(TEXT("ROBOCELL   /   OPERATOR ACADEMY"),Ink,36,27,nullptr,1.1f);
    DrawText(FString::Printf(TEXT("%s    /    %s    /    %s"),Modes[S.arm.mode],Cameras[PC->CameraMode],UTF8_TO_TCHAR(RoboCell::fsmStateName(S.fsm.state))),Ink,36,57);
    float Y=Canvas->ClipY-60;
    DrawRect(FLinearColor(.016f,.031f,.036f,.88f),20,Y,Canvas->ClipX-40,42);
    DrawText(TEXT("M  Mode     Space  Auto     C  Camera     RMB  Orbit     1-5  Joint     Arrows  Move     G  Gripper     E  Elbow"),Ink,34,Y+12);
    FString Status=S.messageTime>0?FString(UTF8_TO_TCHAR(S.message.c_str())):
        FString::Printf(TEXT("%s   %.2f"),UTF8_TO_TCHAR(RoboCell::JOINT_NAMES[S.arm.selectedJoint]),S.arm.theta[S.arm.selectedJoint]);
    DrawText(Status,Ink,34,Y-28);
}
