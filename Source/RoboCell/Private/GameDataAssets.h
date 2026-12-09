#pragma once
#include "Engine/DataAsset.h"
#include "RoboCell/game/Workshop.h"
#include "GameDataAssets.generated.h"

// Order No. 1 data (docs/12; Gate 07: all data lives in DataAssets). Tools/create_game.py writes these from
// Tools/game_data.py under /Game/RoboCell/Data/Game. Never hand-edit them: change the script and re-run smoke.

UCLASS(BlueprintType)
class UToyDefinition : public UDataAsset {
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere) FName Id;
    UPROPERTY(EditAnywhere) FText DisplayName;
    UPROPERTY(EditAnywhere) float HalfWidth=.15f;        // world units (1 = 50 cm)
    UPROPERTY(EditAnywhere) float Height=.3f;
    UPROPERTY(EditAnywhere) float MassKg=.2f;
    UPROPERTY(EditAnywhere) float Softness=0;
    UPROPERTY(EditAnywhere) float CentreTolerance=.14f;
    UPROPERTY(EditAnywhere) float YawPeriod=90;
    UPROPERTY(EditAnywhere) float YawTolerance=50;
    UPROPERTY(EditAnywhere) int32 Coins=1;
    UPROPERTY(EditAnywhere) int32 FromDay=1;
    UPROPERTY(EditAnywhere) float HalfLength=.15f;      // across the grasp axis: the collision footprint
};

UCLASS(BlueprintType)
class UToolDefinition : public UDataAsset {
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere) FName Id;
    UPROPERTY(EditAnywhere) FText DisplayName;
    UPROPERTY(EditAnywhere) TMap<FName,float> Fit;      // toy id -> 0..1
    UPROPERTY(EditAnywhere) bool bTakesPads=true;
};

USTRUCT(BlueprintType)
struct FUpgradeRow {
    GENERATED_BODY()
    UPROPERTY(EditAnywhere) FName Id;
    UPROPERTY(EditAnywhere) FText DisplayName;
    UPROPERTY(EditAnywhere) int32 Cost=0;
    UPROPERTY(EditAnywhere) int32 FromDay=1;
};

UCLASS(BlueprintType)
class UEconomyAsset : public UDataAsset {
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere) float PadFitBonus=.1f;
    UPROPERTY(EditAnywhere) float SecureQuality=.7f;
    UPROPERTY(EditAnywhere) float WobblyQuality=.42f;
    UPROPERTY(EditAnywhere) float TransitBase=4;
    UPROPERTY(EditAnywhere) float TransitGain=26;
    UPROPERTY(EditAnywhere) float SoftnessTransitLoss=.4f;
    UPROPERTY(EditAnywhere) TArray<FUpgradeRow> Upgrades;   // in Upgrade order
    UPROPERTY(EditAnywhere) int32 MinItems=2;
    UPROPERTY(EditAnywhere) int32 MaxItems=4;
    UPROPERTY(EditAnywhere) int32 HopperToys=10;
    UPROPERTY(EditAnywhere) float ElectricityPerUnit=.02f;
    UPROPERTY(EditAnywhere) float ElectricityShare=.2f;
    UPROPERTY(EditAnywhere) TArray<FText> Shops;            // toy shops that send orders
    // The 24-hour clock (Core ClockPlan): real minutes per day, and hours of the day (0-24).
    UPROPERTY(EditAnywhere) float DayRealMinutes=20;
    UPROPERTY(EditAnywhere) float WakeHour=18.5f;
    UPROPERTY(EditAnywhere) float ShiftStartHour=20;
    UPROPERTY(EditAnywhere) float ShiftEndHour=4;
    UPROPERTY(EditAnywhere) float SunriseHour=6;
    UPROPERTY(EditAnywhere) float SunsetHour=18;
    // The lorry (Core ClockPlan::lorry, lorryWait): the hour it reaches the dock with the mail, and minutes it waits.
    UPROPERTY(EditAnywhere) float LorryHour=19;
    UPROPERTY(EditAnywhere) float LorryWaitMinutes=20;
};

// The claw's feel and the teach pendant (Core ClawPlan, PendantPlan; Gate 07), and the names offered to the keeper.
UCLASS(BlueprintType)
class UClawAsset : public UDataAsset {
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere) float Speed=2.6f;            // units/s (1 = 50 cm)
    UPROPERTY(EditAnywhere) float GentleSpeed=1.1f;      // with Shift
    UPROPERTY(EditAnywhere) float Accel=14;              // units/s^2
    UPROPERTY(EditAnywhere) float GentleAccel=4.5f;
    UPROPERTY(EditAnywhere) float RollSpeed=90;          // deg/s
    UPROPERTY(EditAnywhere) float MinReach=.9f;
    UPROPERTY(EditAnywhere) float MaxReach=3.55f;
    UPROPERTY(EditAnywhere) float MinHeight=.12f;
    UPROPERTY(EditAnywhere) float MaxHeight=2.2f;
    UPROPERTY(EditAnywhere) float CarryHeight=1.0f;
    UPROPERTY(EditAnywhere) float CaptureRadius=.3f;
    UPROPERTY(EditAnywhere) int32 PendantFromDay=3;
    UPROPERTY(EditAnywhere) int32 PendantLoopsFromDay=4;
    UPROPERTY(EditAnywhere) int32 PendantMaxPoints=12;
    UPROPERTY(EditAnywhere) float PendantSettleSeconds=.4f;
    UPROPERTY(EditAnywhere) FText SuggestedKeeperName;   // offered on the badge card (night 1)
    UPROPERTY(EditAnywhere) FText SuggestedArmName;      // offered when the pendant comes (night 3)
};

UCLASS(BlueprintType)
class UDayDefinition : public UDataAsset {
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere) int32 Day=1;
    UPROPERTY(EditAnywhere) int32 Act=1;
    UPROPERTY(EditAnywhere) int32 Orders=5;
    UPROPERTY(EditAnywhere) float RitualSeconds=9;
    UPROPERTY(EditAnywhere) FText Title;                    // "Night 1"
};

UENUM(BlueprintType)
enum class EBeatWhen : uint8 { DayStart, FirstCoin, OrderPacked, DayEnd };
UENUM(BlueprintType)
enum class EBeatKind : uint8 { Card, Note, Page };

UCLASS(BlueprintType)
class UStoryBeatAsset : public UDataAsset {
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere) FName Id;
    UPROPERTY(EditAnywhere) int32 Day=0;                    // 0: the first day its condition holds
    UPROPERTY(EditAnywhere) EBeatWhen When=EBeatWhen::DayStart;
    UPROPERTY(EditAnywhere) int32 Count=0;                  // OrderPacked: orders packed that day
    UPROPERTY(EditAnywhere) EBeatKind Kind=EBeatKind::Note;
    UPROPERTY(EditAnywhere) FName World;                    // world change once fired ("dock")
    UPROPERTY(EditAnywhere) FText Title;
    UPROPERTY(EditAnywhere) FText Body;                     // lines separated by newlines
    UPROPERTY(EditAnywhere) FText Signature;
};

// The index the game loads: every Order No. 1 table in one place.
UCLASS(BlueprintType)
class UOrderNo1Data : public UDataAsset {
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere) TArray<TObjectPtr<UToyDefinition>> Toys;     // in ToyKind order
    UPROPERTY(EditAnywhere) TArray<TObjectPtr<UToolDefinition>> Tools;   // in ToolKind order
    UPROPERTY(EditAnywhere) TObjectPtr<UEconomyAsset> Economy;
    UPROPERTY(EditAnywhere) TObjectPtr<UClawAsset> Claw;
    UPROPERTY(EditAnywhere) TArray<TObjectPtr<UDayDefinition>> Days;
    UPROPERTY(EditAnywhere) TArray<TObjectPtr<UStoryBeatAsset>> Beats;   // in story order (Core beat indices)
    UPROPERTY(EditAnywhere) FString SourceHash;                          // SHA-256 of Tools/game_data.py
    static const TCHAR* const Path;

    // Fills the Core tables. False, with the reason, if anything is missing, misordered or out of range.
    bool Build(RoboCell::GameData& Out,FString& Error) const;
    // Presentation text (falls back to the Core English names when a row is missing).
    FText DayTitle(int Day) const;
    FText ShopName(int Shop) const;
    FText SuggestedName(bool bArm) const;
    const UStoryBeatAsset* Beat(int Index) const { return Beats.IsValidIndex(Index)?Beats[Index].Get():nullptr; }
};
