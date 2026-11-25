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
    void SyncPhysical(const RoboCell::App& State,float Dt);
    void SetTwoSided(bool Enabled);
private:
    bool Falling=false;
    float StillTime=0;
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
    void HideLocalOperator(bool Hidden) { if (Operator) Operator->SetActorHiddenInGame(Hidden); }
    void SetStress(bool Enabled,int Mode);
    bool GhostVisible() const;
private:
    UPROPERTY() TArray<TObjectPtr<AActor>> StressActors;
    UPROPERTY() TObjectPtr<UStaticMesh> StressMesh;
public:
private:
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Links;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Joints;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Fingers;
    ARoboCellFixture* SpawnWorker();
    static void UnmarkNavigation(AActor* Figure);
    UPROPERTY() TArray<TObjectPtr<ARoboCellFixture>> Workers;
    UPROPERTY() TObjectPtr<ARoboCellFixture> Forklift;
    UPROPERTY() TObjectPtr<ARoboCellFixture> Belt;
    void RefreshGuards(const RoboCell::App& State);
    UPROPERTY() TObjectPtr<ARoboCellFixture> GuardStation;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> GatePanel;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> StackLamps;
    UPROPERTY() TObjectPtr<ARoboCellFixture> Operator;
    UPROPERTY() TObjectPtr<class USoundBase> Alert;
    unsigned LastBeep=0;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PalmBar;
    // Teach 2.0 ghost preview: translucent copy of the arm posed at the selected waypoint.
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> GhostLinks;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> GhostJoints;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> GhostFingers;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> GhostPalm;
    void BuildGhost();
    void RefreshGhost(const RoboCell::App& State);
    UPROPERTY() TArray<TObjectPtr<ARoboCellPart>> Parts;
};
