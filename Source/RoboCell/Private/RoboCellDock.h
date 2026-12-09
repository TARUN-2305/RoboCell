#pragma once
#include "GameFramework/Actor.h"
#include "RoboCell/Simulation.h"
#include "RoboCellDock.generated.h"

class ARoboCellFixture;

// The packing line and the lorry (play-test 5, stage 3; docs/12 §23). Presentation only: it reads Core (the clock,
// packed orders, the boxes at the dock, the post) and poses the lorry, the gate and the dock door from the clock,
// moves boxes along the belts between the bench and the dock, and fills the post terminal's screen.
UCLASS()
class ARoboCellDock : public AActor {
    GENERATED_BODY()
public:
    ARoboCellDock();
    // OrderBox: the open box on the bench (ARoboCellArm); it hides while a full box leaves and an empty one comes in.
    void Setup(ARoboCellFixture* OrderBox);
    virtual void Tick(float Dt) override;
    int CartonCount() const { return Cartons.Num(); }
    int EmptyCount() const { return Empties.Num(); }
    bool LorryShown() const { return Lorry.bShown; }

    // Where the lorry is at a clock time, as minutes since it reached the dock (ClockPlan::lorry): it comes down the road
    // through the east gate, swings north in the yard, backs round to the dock door, waits, and pulls out east. Door and
    // Gate say how open the dock door and the gate are (0 shut, 1 open).
    struct FLorryPose { FVector2D Centre=FVector2D::ZeroVector; float Yaw=0; bool bShown=false; float Door=0, Gate=0; };
    static FLorryPose LorryPose(float Minutes,float WaitMinutes);
    static const FVector2D DockedCentre;   // factory_layout.py TRUCK_DOCK

private:
    struct FCarton { ARoboCellFixture* Actor=nullptr; float X=0; float Leave=-1; };   // Leave: seconds into loading
    struct FEmpty { ARoboCellFixture* Actor=nullptr; float X=0; };
    ARoboCellFixture* NewBox(bool bClosed,const FVector& At);
    void Rebuild(const RoboCell::App& State);
    void StartSwap();
    void UpdateBelts(const RoboCell::App& State,float Dt,float LorryMinutes);
    void BuildScreen();
    void RefreshScreen(const RoboCell::App& State);
    UPROPERTY() TObjectPtr<ARoboCellFixture> Box;        // the bench's open box
    UPROPERTY() TObjectPtr<ARoboCellFixture> Strips;     // the belts' flush sections on the bench
    UPROPERTY() TObjectPtr<class UWidgetComponent> Screen;
    TArray<TSharedPtr<class STextBlock>> ScreenLines;
    TArray<FCarton> Cartons;   // full boxes on the outfeed belt, the one nearest the dock first
    TArray<FEmpty> Empties;    // empties on the infeed belt, the one nearest the bench first
    ARoboCellFixture* Incoming=nullptr;   // the empty being pushed onto the bench
    float SwapTime=-1;
    int SeenOrders=-1, SeenDay=-1, SeenResumes=-1;
    FLorryPose Lorry;
};
