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
    // instead of its ambient motion, turned by Turn about its pivot (the controls desk's joystick). Movers named
    // *Lit (the desk's lamps) stay hidden until held visible.
    void HoldMotion(FName Motion,float Phase,bool bVisible,const FRotator& Turn=FRotator::ZeroRotator,const FVector& Offset=FVector::ZeroVector);
    // Play-test 5: solid props for the walking keeper. Adds hidden, collision-only instanced copies of this layout's
    // static props a person can reach (and the dock door, which rolls up with its mover) to `Into`, an actor without
    // the RoboCell.Obstacle tag, so the arm's collision registry and the navmesh never see them. Returns instances added.
    int AddWalkSolids(AActor* Into);
private:
    USceneComponent* MoverFor(FName Motion);   // the mover for a motion, made on first use
    struct FHold { float Phase=0; bool bVisible=true; FRotator Turn=FRotator::ZeroRotator; FVector Offset=FVector::ZeroVector; };
    TMap<FName,FHold> Holds;
    float Seconds=0;
};
