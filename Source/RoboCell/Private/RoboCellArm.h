#pragma once
#include "GameFramework/Actor.h"
#include "RoboCell/Simulation.h"
#include "RoboCellArm.generated.h"

// Morning ritual clock (docs/12 §13.3): seconds into the morning (Core), or -RitualAt=<s> in review shots; -1 outside
// the morning. The lamp clicks on, the camera holds on the board, glides to the cell, then Program 001 plays.
float RitualClock(const RoboCell::App& State);
constexpr float RitualBoardHold=2.f, RitualGlideEnd=4.5f;

UCLASS()
class ARoboCellFixture : public AActor {
    GENERATED_BODY()
public:
    ARoboCellFixture();
    UStaticMeshComponent* Shape(const TCHAR* Mesh,FVector Pos,FVector Size,FColor Color);
    UMaterialInstanceDynamic* Paint(FColor Color);
    bool bNavInert=false;   // moving props (toys) opt out of navigation before registering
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
    int Kind=-1, Colour=-1;   // Order No. 1 toy built for this slot (-1: Sierpinski part)
    void Build(int PartIndex);
    void BuildToy(const RoboCell::Part& Part);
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
    // Program 001 ghost (docs/12 §13.2): 0 idle, 1 playing, 2 frozen mid-reach.
    int ProgramGhostState() const;
    int ProgramGhostPeak=0;
    bool HasOrderBox() const { return OrderBox!=nullptr; }
    bool HasLetter() const { return Letter!=nullptr; }
    int NoteCount() const { return Notes.Num(); }
    bool LampLit() const;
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
    // Order No. 1 grab prototype presentation.
    void BuildWorkshop(const RoboCell::App& State);
    void RefreshWorkshop(const RoboCell::App& State);
    UPROPERTY() TObjectPtr<ARoboCellFixture> OrderBox;
    UPROPERTY() TObjectPtr<ARoboCellFixture> Letter;
    void RefreshDay(const RoboCell::App& State);
    UPROPERTY() TArray<TObjectPtr<ARoboCellFixture>> Notes;
    UPROPERTY() TObjectPtr<class ASpotLight> WorkLamp;
    UPROPERTY() TObjectPtr<class ASpotLight> BoardLamp;   // clip light over the order board (factory only)
    unsigned NoteSerial=~0u;
    float GhostClock=-1;
    bool GhostArmed=false;   // re-armed every morning
    int GhostDay=0;
    float GhostStart[RoboCell::J_COUNT]{};
    FRotator DeskStick=FRotator::ZeroRotator;   // the controls desk's joystick, eased toward the claw stick
    // The controls desk's screen (factory only): the night, the order and what the claw is doing, in world space.
    UPROPERTY() TObjectPtr<class UWidgetComponent> DeskScreen;
    TArray<TSharedPtr<class STextBlock>> ScreenLines;
    void BuildDeskScreen();
    void RefreshDeskScreen(const RoboCell::App& State);
};
