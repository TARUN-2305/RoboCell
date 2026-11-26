#pragma once
#include "GameFramework/Character.h"
#include "RoboCellKeeper.generated.h"

// The night keeper you play (play-test 5: "I can't walk around freely"). A third-person character on the UE5 mannequin
// (Content/Characters/Mannequins, copied from the engine templates by Tools/characters.ps1) with its unarmed idle, walk,
// jog and jump animation blueprint. It walks the factory; at the controls desk it stands still while the player drives
// the claw. Presentation only: Core never sees where the keeper is, so replays and the pilot are unchanged.
UCLASS(Config=Game)
class ARoboCellKeeper : public ACharacter {
    GENERATED_BODY()
public:
    ARoboCellKeeper();
    virtual void BeginPlay() override;
    UPROPERTY() TObjectPtr<class USpringArmComponent> Boom;
    UPROPERTY() TObjectPtr<class UCameraComponent> Eye;
    UPROPERTY(Config) float WalkSpeed=240;
    UPROPERTY(Config) float RunSpeed=520;
    UPROPERTY(Config) float BoomLength=330;
    UPROPERTY(Config) FString Body=TEXT("Manny");   // Manny or Quinn
    // Work clothes: the mannequin's painted panels (its "Paint Tint" parameter), sRGB. A light khaki reads against the
    // dark hall at night; navy made the keeper a silhouette.
    UPROPERTY(Config) FColor Overalls=FColor(190,164,122);
    // A soft lantern over the keeper's shoulder for walking the dark hall and grounds; off at the controls desk.
    UPROPERTY() TObjectPtr<class UPointLightComponent> Lantern;
    UPROPERTY(Config) float LanternCandelas=3.f;
    void SetLantern(bool bOn);
    bool HasBody() const { return bBody; }
    void SetRunning(bool bRun);
    // Stands the keeper at a point on the floor (feet), facing a yaw, and stops it.
    void StandAt(const FVector& Feet,float Yaw);
    FVector Feet() const;
private:
    bool bBody=false;
};
