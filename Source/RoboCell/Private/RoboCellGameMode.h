#pragma once
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "RoboCellGameMode.generated.h"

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
    int CameraMode=0;
private:
    void Press(FName Action);
    void UpdateView();
    void Capture();
    void CheckWorld();
    UPROPERTY() TObjectPtr<class ACameraActor> CellCamera;
    UPROPERTY() TObjectPtr<class UInputMappingContext> Context;
    FString Shot;
    FVector Focus{0,0,32};
    UPROPERTY(Config) float Yaw=-130;
    UPROPERTY(Config) float Pitch=28;
    UPROPERTY(Config) float Distance=820;
    UPROPERTY(Config) float TopWidthFactor=.8f;
    int Warmup=0;
    bool ShotRequested=false;
};
UCLASS()
class ARoboCellHUD : public AHUD {
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
