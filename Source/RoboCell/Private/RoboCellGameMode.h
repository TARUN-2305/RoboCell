#pragma once
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Camera/CameraActor.h"
#include "Fonts/SlateFontInfo.h"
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
private:
    void ResumeOrderNo1(class URoboCellSimSubsystem& Sim);
};
UCLASS(Config=Game)
class ARoboCellPlayerController : public APlayerController {
    GENERATED_BODY()
public:
    ARoboCellPlayerController();
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float Dt) override;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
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
    // Order No. 1: WASD and the left stick move the claw along the bench's own axes, whatever the camera does
    // (play-test 4). W points this way (UE yaw, degrees): away from you in the home view; D toward the hopper.
    float ClawAxesYaw=0;
    int LatestPage=-1, LatestPageDay=0;
    FString Toast;
    float ToastTime=0;
    // Play-test 5: you walk the factory as the keeper; the claw answers only while you stand at the controls desk.
    UPROPERTY() TObjectPtr<class ARoboCellKeeper> Keeper;
    bool AtConsole=false;
    bool Strolling() const { return Keeper && !AtConsole; }
    enum class EReach : uint8 { None, Console, Board, Cot, Post };
    EReach InReach=EReach::None;   // what E would use right now
    bool ReadingBoard=false;       // M.'s notes, read on a card instead of squinting at the board
    int BoardPage=0;
    bool ReadingMail=false;        // the night's post at the terminal by the dock (play-test 5, stage 3)
    int MailPage=0;
    // Naming (docs/12 §21): 1 the badge (night 1, after the listing), 2 the arm (night 3, with the pendant). While a
    // naming card is up the keyboard types into it.
    int Naming=0;
    FString NameDraft;
    bool Reading() const { return ReadingBoard || ReadingMail || Naming!=0; }
    void ShowLetter(int Page);     // turn to a letter; an unread one is read (a task, or a note on the board)
    TArray<int> BoardNotes() const;   // fired note beats, oldest first
    float RitualAge() const;          // seconds since today's ritual started (-1 when none)
    // Sleeping (play-test 5, stage 2): E at the cot after the shift fades out, sleeps to the next wake, fades in.
    float SleepTime=-1;               // seconds into the fade, -1 when awake
    float SleepDark() const;          // 0..1, how dark the screen is
    static constexpr float SleepOut=1.2f, SleepIn=1.6f;
private:
    void SpawnKeeper();
    void TrySleep();
    void UpdateSleep(float Dt);
    bool Slept=false;
    void UseConsole(bool bEnter);
    void UpdateKeeper(float Dt);
    bool KeeperPress(FName Action);
    bool PlaceKeeperForShot(const TCHAR* Cmd);
    UPROPERTY() TObjectPtr<AActor> WalkSolids;
    int KeeperSolids=0;
    bool StepKeeperCheck(float Dt);
    bool KeeperChecked=false, KeeperReach=false, KeeperDeskView=false, KeeperCot=false, KeeperPost=false;
    int KeeperLeg=0;
    float KeeperLegTime=-1;
    TArray<FVector> KeeperEnds;
    FRotator Look=FRotator(-14,45,0);
    // Mouse look while walking: degrees per unit of the engine's mouse axis (about 0.07 per pixel of travel).
    UPROPERTY(Config) float LookDegreesPerUnit=3.f;
    UPROPERTY(Config) float StickLookDegrees=140.f;   // per second at full right-stick deflection
    UPROPERTY(Config) float ConsoleReachCm=150.f;
    UPROPERTY(Config) float BoardReachCm=230.f;
    UPROPERTY(Config) float CotReachCm=170.f;
    UPROPERTY(Config) float PostReachCm=130.f;
    void ProcessStory();
    void UpdateNaming();
    void NameKey(const FKey& Key);
    void ConfirmName(bool bKeepSuggestion);
    bool bNamesAsked=true;   // false in a real game: scripted runs (checks, shots, the pilot) never ask
    void PendantPress(RoboCell::PendantOp Op,int Value=0);
    bool RitualView(FVector& Eye,FRotator& Rotation) const;
    int SeenBeats=0, SeenResumes=0;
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
    // Mouse drags in screen pixels (play-test 4: the raw mouse delta made the orbit far too slow).
    UPROPERTY(Config) float OrbitDegreesPerPixel=.35f;
    UPROPERTY(Config) float PanPerPixel=.0012f;   // times the camera distance
    FVector2D LastMouse=FVector2D::ZeroVector;
    bool HadMouse=false;
    void ResetGameView();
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
    // Crisp text (play-test 5: "letters are heavy blurry"). The old HUD scaled the engine's small bitmap font up to
    // 2.2x; this rasterises Roboto at the pixel size it is drawn. Positions and sizes are in 720p units times Ui.
    float Ui=1;
    UPROPERTY() TObjectPtr<class UFont> Roboto;
    FSlateFontInfo FontAt(float Size,bool bBold) const;
    void Write(const FString& Text,const FLinearColor& Color,float X,float Y,float Size=12,bool bBold=false);
    FVector2D Measure(const FString& Text,float Size=12,bool bBold=false) const;
    void Box(const FLinearColor& Color,float X,float Y,float W,float H) { DrawRect(Color,X*Ui,Y*Ui,W*Ui,H*Ui); }
    float Wide() const;   // canvas width in 720p units
    float Tall() const;
    UPROPERTY() TObjectPtr<UTexture2D> MapTexture;
    RoboCell::Canvas MapPixels;
    RoboCell::ClipStats MapCounts;
    uint32 MapHash=0;
    float NextMapTime=0;
};
