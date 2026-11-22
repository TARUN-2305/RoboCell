#pragma once
#include "GameFramework/Actor.h"
#include "RoboCell/Simulation.h"
#include "RoboCellArm.generated.h"

UCLASS()
class ARoboCellFixture : public AActor {
    GENERATED_BODY()
public:
    ARoboCellFixture();
    UStaticMeshComponent* Shape(const TCHAR* Mesh,FVector Pos,FVector Size,FColor Color);
    UMaterialInstanceDynamic* Paint(FColor Color);
private:
    UPROPERTY() TMap<FColor,TObjectPtr<UMaterialInstanceDynamic>> Materials;
};
UCLASS()
class ARoboCellBin : public ARoboCellFixture {
    GENERATED_BODY()
public:
    void Build(int Index);
    int MatchingPartsInside() const;
private:
    int BinIndex=0;
    UPROPERTY() TObjectPtr<class UBoxComponent> Interior;
};
UCLASS()
class ARoboCellPart : public ARoboCellFixture {
    GENERATED_BODY()
public:
    int Index=0;
    void Build(int PartIndex);
};
UCLASS()
class ARoboCellArm : public ARoboCellFixture {
    GENERATED_BODY()
public:
    ARoboCellArm();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    void Refresh();
private:
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Links;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Joints;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Fingers;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PalmBar;
    UPROPERTY() TArray<TObjectPtr<ARoboCellPart>> Parts;
};
