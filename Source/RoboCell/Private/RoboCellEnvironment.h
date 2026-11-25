#pragma once

#include "Engine/DataAsset.h"
#include "GameFramework/Actor.h"
#include "RoboCellEnvironment.generated.h"

USTRUCT(BlueprintType)
struct FFactoryBatch {
    GENERATED_BODY()
    UPROPERTY(EditAnywhere) FName PropId;
    UPROPERTY(EditAnywhere) FName Motion;
    UPROPERTY(EditAnywhere) TObjectPtr<UStaticMesh> Mesh;
    UPROPERTY(EditAnywhere) TObjectPtr<UMaterialInterface> Material;
    UPROPERTY(EditAnywhere) TArray<FTransform> Instances;
};

USTRUCT(BlueprintType)
struct FFactorySign {
    GENERATED_BODY()
    UPROPERTY(EditAnywhere) FString Caption;
    UPROPERTY(EditAnywhere) FTransform Pose;
    UPROPERTY(EditAnywhere) float LetterHeight=24;
};

USTRUCT(BlueprintType)
struct FFactoryMotion {
    GENERATED_BODY()
    UPROPERTY(EditAnywhere) FVector Pivot=FVector::ZeroVector;
    UPROPERTY(EditAnywhere) FVector Travel=FVector::ZeroVector;
    UPROPERTY(EditAnywhere) float Frequency=0;
    UPROPERTY(EditAnywhere) float YawRate=0;
};

USTRUCT(BlueprintType)
struct FFactoryView {
    GENERATED_BODY()
    UPROPERTY(EditAnywhere) FVector Eye=FVector::ZeroVector;
    UPROPERTY(EditAnywhere) FVector Target=FVector::ZeroVector;
};

UCLASS(BlueprintType)
class UPropSwapTable : public UDataAsset {
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere) TMap<FName,TObjectPtr<UStaticMesh>> Meshes;
    // Prop ids whose kit batch is dropped (e.g. tape strips when a carton model already has tape).
    UPROPERTY(EditAnywhere) TSet<FName> Hidden;
    UStaticMesh* Resolve(const FFactoryBatch& Batch) const;
    // Maps a replacement mesh's bounds onto the kit shape's bounds (identity for the kit mesh itself).
    static FTransform Fit(const UStaticMesh* Kit,const UStaticMesh* Replacement);
};

UCLASS(BlueprintType)
class UEnvironmentThemeAsset : public UDataAsset {
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere) FLinearColor SunColor=FLinearColor::White;
    UPROPERTY(EditAnywhere) float SunIntensity=3.5f;
    UPROPERTY(EditAnywhere) float SunPitch=-46;
    UPROPERTY(EditAnywhere) float FogDensity=.008f;
    UPROPERTY(EditAnywhere) FLinearColor FogColor=FLinearColor(.48f,.61f,.7f);
    UPROPERTY(EditAnywhere) bool Rain=false;
    // Unshadowed fill (the second directional light) and multiplier for the SL_Lighting practicals.
    UPROPERTY(EditAnywhere) float FillIntensity=1.4f;
    UPROPERTY(EditAnywhere) FLinearColor FillColor=FLinearColor(.76f,.86f,1);
    UPROPERTY(EditAnywhere) float PracticalScale=1;
};

UCLASS(BlueprintType)
class UEnvironmentLayoutAsset : public UDataAsset {
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere) TMap<FName,TObjectPtr<UEnvironmentThemeAsset>> Themes;
    UPROPERTY(EditAnywhere) TMap<FName,FFactoryMotion> Motions;
    UPROPERTY(EditAnywhere) TArray<FFactoryBatch> Batches;
    UPROPERTY(EditAnywhere) TArray<FFactorySign> Signs;
    UPROPERTY(EditAnywhere) TMap<FName,FFactoryView> Cameras;
    UPROPERTY(EditAnywhere) TArray<FBox> Obstacles;
    UPROPERTY(EditAnywhere) TObjectPtr<UPropSwapTable> Swaps;
};

UCLASS()
class ARoboCellEnvironment : public AActor {
    GENERATED_BODY()
public:
    ARoboCellEnvironment();
    void BeginPlay() override;
    void Tick(float DeltaTime) override;
    UPROPERTY(EditAnywhere) TObjectPtr<UEnvironmentLayoutAsset> Layout;
    UPROPERTY(Transient) TMap<FName,TObjectPtr<USceneComponent>> Movers;
    int32 InstanceCount=0;
    // Order No. 1 world changes (docs/12 §14): pin a mover at Pivot + Travel * Phase and show or hide it,
    // instead of its ambient motion.
    void HoldMotion(FName Motion,float Phase,bool bVisible);
private:
    TMap<FName,TPair<float,bool>> Holds;
    float Seconds=0;
};
