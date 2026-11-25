#pragma once
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Camera/CameraActor.h"
#include "RoboCell/raster/MiniMap.h"
#include "RoboCell/game/Pilot.h"
#include "RoboCellGameMode.generated.h"

UCLASS()
class ARoboCellCamera : public ACameraActor {
    GENERATED_BODY()
public:
    float NearCm=5.f;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
};

UCLASS()
class ARoboCellGameMode : public AGameModeBase {
    GENERATED_BODY()
public:
    ARoboCellGameMode();
    virtual void StartPlay() override;
};
UCLASS(Config=Game)
class ARoboCellPlayerController : public APlayerController {
    GENERATED_BODY()
public:
    ARoboCellPlayerController();
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float Dt) override;
    bool Lighting=true, LabVisible=false, TwoSided=false, Stress=false, Stereo=false;
    int SelectedFault=1;
    int RenderMode=0, StressMode=0;
    UPROPERTY() TArray<TObjectPtr<class USceneCaptureComponent2D>> Eyes;
    void UpdateStereo();
    int CameraMode=0;
    // Lab console command: RoboCellRename <name> renames the current teach program.
    UFUNCTION(Exec) void RoboCellRename(const FString& Name);
    // Order No. 1 claw mode (docs/12 §8).
    bool ShopOpen=false;
    // Story beats as the presentation sees them: cards still to read, the latest notebook page, a short toast.
    TArray<int> UnreadCards;
    int LatestPage=-1, LatestPageDay=0;
    FString Toast;
    float ToastTime=0;
private:
    void ProcessStory();
    bool RitualView(FVector& Eye,FRotator& Rotation) const;
    int SeenBeats=0;
    void UpdateClaw();
    bool ClawPress(FName Action);
    bool StepWorkshopCheck();
    void QueuePilot(const RoboCell::PilotCommand& Cmd);
    int LastClawBits=-1;
    FVector LastClawStick=FVector(1e9);
    RoboCell::Pilot CheckPilot;
    bool WorkshopChecked=false;
    int WorkshopDoneFrame=-1;
    void Press(FName Action);
    bool LabShortcut(FName Action,bool Shift,bool Ctrl);
    void ToggleReplayRecording();
    void ToggleReplayPlayback();
    bool CheckTeachProgram();
    bool CheckTelemetry();
    bool CheckReplay();
    // Factory (Phase 6): headless environment check and on-GPU frame timing.
    bool CheckFactory();
    void UpdatePerf(float Dt);
    bool FactoryChecked=false;
    TArray<float> PerfFrameMs, PerfGameMs, PerfRenderMs, PerfGpuMs;
    bool UpdateSpeedSlider();
    void UpdateContactFeedback(float Dt);
    UPROPERTY(Config) float ContactThresholdN=1.f;
    UPROPERTY(Config) float ContactPulseSeconds=.15f;
    UPROPERTY(Config) float ContactNudgeCm=1.5f;
    UPROPERTY() TObjectPtr<class UNiagaraSystem> ContactBurst;
    bool FeedbackEnabled=false, WasInContact=false;
    float PulseRemaining=0;
    int ContactPulses=0;
    void UpdateView();
    void Capture();
    void CheckWorld();
    UPROPERTY() TObjectPtr<ARoboCellCamera> CellCamera;
    UPROPERTY() TObjectPtr<class UInputMappingContext> Context;
    FString Shot;
    FVector Focus{0,0,32};
    UPROPERTY(Config) float Yaw=-130;
    UPROPERTY(Config) float Pitch=28;
    UPROPERTY(Config) float Distance=820;
    UPROPERTY(Config) float TopWidthFactor=.8f;
    bool Walking=false;
    float WalkYaw=35, WalkPitch=0;
    UPROPERTY(Config) float WalkSpeed=175;
    float FactoryTopHeight=900;
    int Warmup=0;
    bool ShotRequested=false;
};
UCLASS()
class ARoboCellHUD : public AHUD {
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    void DrawLab(const RoboCell::App& State);
    void DrawWorkshop(const RoboCell::App& State,class ARoboCellPlayerController* PC);
    UPROPERTY() TObjectPtr<UTexture2D> MapTexture;
    RoboCell::Canvas MapPixels;
    RoboCell::ClipStats MapCounts;
    uint32 MapHash=0;
    float NextMapTime=0;
};
