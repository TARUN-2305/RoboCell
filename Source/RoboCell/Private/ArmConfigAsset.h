#pragma once
#include "Engine/DataAsset.h"
#include "RoboCell/arm/Arm.h"
#include "ArmConfigAsset.generated.h"

UCLASS(BlueprintType)
class UArmConfigAsset : public UDataAsset {
    GENERATED_BODY()
public:
    UArmConfigAsset();
    UPROPERTY(EditAnywhere, Category="Joint travel") TArray<float> Minimum;
    UPROPERTY(EditAnywhere, Category="Joint travel") TArray<float> Maximum;
    UPROPERTY(EditAnywhere, Category="Motion", meta=(ClampMin="0.01")) float VelocityLimit=180;
    UPROPERTY(EditAnywhere, Category="Motion", meta=(ClampMin="0.01")) float AccelerationLimit=900;
    UPROPERTY(EditAnywhere, Category="Motion", meta=(ClampMin="0",ClampMax="90")) float WarningDegrees=5;
    bool Apply(RoboCell::ArmState& Arm) const;
};
