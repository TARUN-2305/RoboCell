#pragma once
#include "GameFramework/Actor.h"
#include "RoboCell/Simulation.h"
#include "RoboCellLines.generated.h"

// The hall's arm lines (play-test 5, stage 4; docs/12 §14, §23). Presentation only: Core says which lines are awake
// (a fired story beat's world change, storyWorld "line_east", "line_west", "line_south") and whether the shift runs.
// A sleeping line is dark, its arms folded. Awake, its lamps light; through the shift its belt indexes one pitch a cycle
// while its arms load raw toys from a bin, paint them, trim them and unload them into a tote. The stacker (line 3) takes
// cartons from a belt out of the south wall and stacks them on a pallet. Off shift a line finishes its cycle and rests.
// The static parts (belts, plinths, bins, lamps, stack lights) are in Tools/factory_layout.py; this builds the arms and
// the toys and moves them. -LinesRun wakes and runs every line for review shots.
UCLASS()
class ARoboCellLines : public AActor {
    GENERATED_BODY()
public:
    ARoboCellLines();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;

    enum class ERole : uint8 { Load, Paint, Trim, Unload, Stack };
    enum class EItem : uint8 { Block, Ball, Carton };
    struct FArmDef {
        FVector Base=FVector::ZeroVector;   // the pedestal's top centre
        float Rise=24, Upper=62, Fore=62, Tool=22;   // shoulder above the pedestal, link lengths, wrist to tool tip
        ERole Role=ERole::Load;
        int Slot=0;                          // the belt slot it works at
        FVector Bin=FVector::ZeroVector;     // where it picks or drops in its bin (load, unload)
    };
    struct FLineDef {
        FName World, Motion;                 // Core's world change; the layout's Line<Name>{Lit,GoLit,IdleLit} motions
        FVector First=FVector::ZeroVector;   // slot 0 on the belt's surface
        FVector Along=FVector(1,0,0);        // the way the belt carries the toys
        float Pitch=70, Period=6, ItemSize=20;
        int Slots=0;                         // slots 0..Slots-1
        EItem Item=EItem::Block;
        TArray<FArmDef> Arms;
        TArray<FVector> Lamps;
        FVector Pallet=FVector::ZeroVector;  // the stacker's pallet top centre
        FVector Slot(float K) const { return First+Along*Pitch*K; }
    };
    // The three lines as built (factory_layout.py LINES, STACKER_*, LINE_LAMPS).
    static TArray<FLineDef> Plan();
    // Where an arm's tool tip is at Seconds into a cycle (Cycle counts them, for the stacker's pallet). Hold: a toy is in
    // its jaws; Work: 0..1 while it paints or trims.
    static FVector TipAt(const FLineDef& Line,const FArmDef& Arm,float Seconds,int Cycle,bool& bHold,float& Work);
    static FVector RestTip(const FLineDef& Line,const FArmDef& Arm);   // folded, while the line sleeps
    // Two-link inverse kinematics, elbow up: false when the tip is out of reach.
    struct FArmPose { FVector Shoulder, Elbow, Wrist, Tip; float Yaw=0; };
    static bool SolveArm(const FArmDef& Arm,const FVector& Tip,FArmPose& Out);

    int AwakeCount() const;
    int RunningCount() const;
    int ArmCount() const;
    int LitLamps() const;
    int PeakRunning=0;   // the most lines seen running at once

private:
    struct FArmParts {
        TArray<TObjectPtr<UStaticMeshComponent>> Mesh;   // turret, shoulder, upper, elbow, fore, wrist, head, two jaws or a nozzle and its glow
        TObjectPtr<UStaticMeshComponent> Held;
        float Yaw=0;
    };
    struct FLine {
        FLineDef Def;
        TArray<FArmParts> Arms;
        TArray<TObjectPtr<UStaticMeshComponent>> Items, Tops, Stack;   // on the belt; their trim tiles; on the pallet
        TArray<TObjectPtr<class UPointLightComponent>> Lights;
        int Cycle=0;           // cycles the line has run
        float Seconds=0;       // into the current one
        float Wake=-1;         // 0..1 unfolding after it wakes; -1 before the first look
        float LitFor=0;        // seconds since its lamps came on
        bool bAwake=false, bRunning=false;
    };
    TArray<FLine> Lines;
    bool bForceRun=false;
    UStaticMeshComponent* NewMesh(const TCHAR* Shape,const TCHAR* Material);
    UMaterialInterface* Kit(const TCHAR* Name);
    UPROPERTY() TMap<FName,TObjectPtr<UMaterialInterface>> Materials;
    void Build(FLine& Line);
    void PoseArm(FLine& Line,int Index,const FVector& Tip,bool bHold,float Work,const UMaterialInterface* HeldLook);
    void DrawItems(FLine& Line,float Seconds,int Cycle);
};
