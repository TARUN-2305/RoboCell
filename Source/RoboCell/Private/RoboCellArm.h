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
    void SetTwoSided(bool Enabled);
private:
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Surface;
};
UCLASS()
class ARoboCellArm : public ARoboCellFixture {
    GENERATED_BODY()
public:
    ARoboCellArm();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    void Refresh();
    void SetStress(bool Enabled,int Mode);
private:
    UPROPERTY() TArray<TObjectPtr<AActor>> StressActors;
    UPROPERTY() TObjectPtr<UStaticMesh> StressMesh;
public:
private:
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Links;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Joints;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Fingers;
    ARoboCellFixture* SpawnWorker();
    UPROPERTY() TArray<TObjectPtr<ARoboCellFixture>> Workers;
    UPROPERTY() TObjectPtr<ARoboCellFixture> Forklift;
    void RefreshGuards(const RoboCell::App& State);
    UPROPERTY() TObjectPtr<ARoboCellFixture> GuardStation;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> GatePanel;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> StackLamps;
    UPROPERTY() TObjectPtr<ARoboCellFixture> Operator;
    UPROPERTY() TObjectPtr<class USoundBase> Alert;
    unsigned LastBeep=0;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PalmBar;
    UPROPERTY() TArray<TObjectPtr<ARoboCellPart>> Parts;
};
