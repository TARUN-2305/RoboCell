#include "RoboCellDock.h"
#include "RoboCellArm.h"
#include "RoboCellEnvironment.h"
#include "RoboCellSimSubsystem.h"
#include "RoboCellSky.h"
#include "EngineUtils.h"
#include "Components/WidgetComponent.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

namespace {
// factory_layout.py: BELT_IN_Y, BELT_X (the dock end), BELT_SPACING, TERMINAL. The outfeed belt runs under the bench's
// box (Core boxPos), so its line is the box's.
constexpr float InY=-140, BeltEnd=1820, Spacing=55, HeadX=290;
constexpr float BeltSpeed=80;                  // cm/s
constexpr float BoxHalf=25;                    // Core boxHalf (.5) in cm
constexpr float SwapSlide=1.2f, SwapPush=.6f;  // seconds: along the infeed to the box's spot, then onto it
constexpr float LoadSeconds=1.2f;              // a box going from the belt's end into the lorry
const FVector ScreenAt(1748.4,-330,-3);        // in front of the terminal's display panel, facing west
const FColor Kraft(201,162,111), Card(196,150,98), Tape(226,218,196), Rubber(49,52,52), Seam(44,56,62);
const auto Cube=TEXT("Cube");
// The lorry's path (cm): the road along y=10, a forward turn north in the yard, then a reverse turn round to the dock.
const FVector2D RoadEnd(6900,10), TurnCentre(3700,610), BackCentre(2500,610), BackEnd(2500,10);
constexpr float Turn=600, Straight=6900-3700, Arc=Turn*UE_HALF_PI;
float Window(float M,float A,float B,float C,float D) {
    return M<A || M>D?0.f:M<B?FMath::SmoothStep(A,B,M):M<=C?1.f:1-FMath::SmoothStep(C,D,M);
}
}

const FVector2D ARoboCellDock::DockedCentre(2371,10);

ARoboCellDock::ARoboCellDock() {
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
    PrimaryActorTick.bCanEverTick=true;
}

// Minutes are clock minutes since the lorry reached the dock. It appears at the road's end 18 minutes before, drives in
// and turns north in the yard (12), stops (1), backs round to the door (5), waits, then pulls straight out (13). Through
// the gate it does about 18 km/h.
ARoboCellDock::FLorryPose ARoboCellDock::LorryPose(float M,float Wait) {
    FLorryPose P;
    auto Forward=[&](float S) {
        if (S<Straight) { P.Centre=FVector2D(RoadEnd.X-S,RoadEnd.Y); P.Yaw=180; return; }
        const float T=-UE_HALF_PI-(FMath::Min(S,Straight+Arc)-Straight)/Turn;
        P.Centre=TurnCentre+Turn*FVector2D(FMath::Cos(T),FMath::Sin(T));
        P.Yaw=FMath::RadiansToDegrees(FMath::Atan2(-FMath::Cos(T),FMath::Sin(T)));
    };
    auto Back=[&](float S) {   // the rear leads: the cab turns from north to east
        if (S<Arc) {
            const float F=-S/Turn;
            P.Centre=BackCentre+Turn*FVector2D(FMath::Cos(F),FMath::Sin(F));
            P.Yaw=FMath::RadiansToDegrees(FMath::Atan2(FMath::Cos(F),-FMath::Sin(F)));
            return;
        }
        P.Centre=FVector2D(FMath::Max(DockedCentre.X,BackEnd.X-(S-Arc)),BackEnd.Y);
        P.Yaw=0;
    };
    const float In=Straight+Arc, Backing=Arc+(BackEnd.X-DockedCentre.X), Out=RoadEnd.X-DockedCentre.X;
    P.bShown=M>=-18 && M<=Wait+13;
    if (!P.bShown) { P.Centre=RoadEnd; P.Yaw=180; }
    else if (M<-6) Forward(In*(1-FMath::Square(1-(M+18)/12)));   // arriving at road speed, slowing into the turn
    else if (M<-5) Forward(In);
    else if (M<0) Back(Backing*FMath::SmoothStep(0.f,1.f,(M+5)/5));
    else if (M<Wait) { P.Centre=DockedCentre; P.Yaw=0; }
    else { const float U=(M-Wait)/13; P.Centre=FVector2D(DockedCentre.X+Out*U*U,DockedCentre.Y); P.Yaw=0; }
    // The door opens as it starts to back in and shuts once it has gone; the gate opens for it each way.
    P.Door=Window(M,-7,-4,Wait+3,Wait+6);
    P.Gate=FMath::Max(Window(M,-17.5f,-14.5f,-11,-8),Window(M,Wait+3,Wait+6,Wait+9.5f,Wait+12.5f));
    return P;
}

void ARoboCellDock::Setup(ARoboCellFixture* OrderBox) {
    Box=OrderBox;
    // The belts' flush sections on the bench, from the box's spot to the bench's east edge (x=225).
    const FVector Spot=Box?Box->GetActorLocation():FVector(100,-80,0);
    Strips=GetWorld()->SpawnActor<ARoboCellFixture>();
    const float From=Spot.X-BoxHalf, To=225;
    for (const float Y:{float(Spot.Y),InY}) Strips->Shape(Cube,{(From+To)*.5,Y,.15},{To-From,52,.3},Rubber);
    Strips->Shape(Cube,{(From+To)*.5,(Spot.Y+InY)*.5,.2},{To-From,3,.4},Seam);
    BuildScreen();
}

ARoboCellFixture* ARoboCellDock::NewBox(bool bClosed,const FVector& At) {
    auto* Made=GetWorld()->SpawnActor<ARoboCellFixture>();
    Made->bNavInert=true;
    Made->SetActorLocation(At);
    if (bClosed) {
        // A full box, taped shut.
        Made->Shape(Cube,{0,0,10},{BoxHalf*2,BoxHalf*2,20},Kraft);
        Made->Shape(Cube,{0,0,20.15},{BoxHalf*2,7,.3},Tape);
    } else {
        // An empty, like the bench's box (ARoboCellArm::BuildWorkshop).
        Made->Shape(Cube,{0,0,1},{BoxHalf*2,BoxHalf*2,2},Card);
        for (int Side:{-1,1}) {
            Made->Shape(Cube,{Side*(BoxHalf-1),0,10},{2,BoxHalf*2,18},Kraft);
            Made->Shape(Cube,{0,Side*(BoxHalf-1),10},{BoxHalf*2-4,2,18},Kraft);
        }
    }
    for (UActorComponent* C:Made->GetComponents())
        if (auto* Mesh=Cast<UStaticMeshComponent>(C)) Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    return Made;
}

// From scratch (the first look, or after the workshop restarts): three empties waiting at the bench, and the dock's
// boxes queued at the belt's end.
void ARoboCellDock::Rebuild(const RoboCell::App& S) {
    for (const FCarton& C:Cartons) if (C.Actor) C.Actor->Destroy();
    for (const FEmpty& E:Empties) if (E.Actor) E.Actor->Destroy();
    if (Incoming) Incoming->Destroy();
    Cartons.Reset(); Empties.Reset(); Incoming=nullptr; SwapTime=-1;
    if (Box) Box->SetActorHiddenInGame(false);
    const float Y=Box?Box->GetActorLocation().Y:-80;
    for (int I=0;I<3;++I) Empties.Add({NewBox(false,FVector(HeadX+I*Spacing,InY,0)),HeadX+I*Spacing});
    for (int I=0;I<S.workshop.dockBoxes;++I) {
        const float X=BeltEnd-BoxHalf-5-I*Spacing;
        Cartons.Add({NewBox(true,FVector(X,Y,0)),X});
    }
    SeenOrders=S.workshop.ordersDone;
}

// An order is packed: the bench's box is taped up and rides off (UpdateBelts adds it), the first empty slides along the
// infeed and is pushed onto the spot, and the box folder makes a new empty.
void ARoboCellDock::StartSwap() {
    if (SwapTime>=0 && Incoming) { Incoming->Destroy(); Incoming=nullptr; }
    if (Box) Box->SetActorHiddenInGame(true);
    if (!Empties.IsEmpty()) { Incoming=Empties[0].Actor; Empties.RemoveAt(0); }
    else Incoming=NewBox(false,FVector(HeadX,InY,0));
    Empties.Add({NewBox(false,FVector(BeltEnd+BoxHalf,InY,0)),BeltEnd+BoxHalf});   // inside the folder; it slides out
    SwapTime=0;
}

void ARoboCellDock::UpdateBelts(const RoboCell::App& S,float Dt,float M) {
    const auto& W=S.workshop;
    if (SeenOrders<0 || W.ordersDone<SeenOrders || W.resumes!=SeenResumes) { SeenResumes=W.resumes; Rebuild(S); }
    const FVector Spot=Box?Box->GetActorLocation():FVector(100,-80,0);
    for (;SeenOrders<W.ordersDone;++SeenOrders) {
        Cartons.Add({NewBox(true,Spot),float(Spot.X)});
        StartSwap();
    }
    // The lorry takes the boxes while it waits at the dock, one every 1.5 clock minutes from a minute after it stops.
    const float Wait=W.data.clock.lorryWait;
    const bool Docked=Lorry.bShown && M>=0 && M<Wait;
    int Target=W.dockBoxes;
    if (Docked && M>=1) Target=FMath::Max(0,Target-(FMath::FloorToInt((M-1)/1.5f)+1));
    int Staying=0;
    for (const FCarton& C:Cartons) Staying+=C.Leave<0;
    for (FCarton& C:Cartons) if (Staying>Target && C.Leave<0) { C.Leave=0; --Staying; }   // the one nearest the dock first
    while (Staying<Target) {   // boxes Core has at the dock that this belt has not shown (a pinned shot, a jump in time)
        const float X=BeltEnd-BoxHalf-5-Staying*Spacing;
        Cartons.Add({NewBox(true,FVector(X,Spot.Y,0)),X});
        ++Staying;
    }
    int Slot=0;
    for (int I=0;I<Cartons.Num();) {
        FCarton& C=Cartons[I];
        if (C.Leave>=0) {
            C.Leave+=Dt;
            const float A=C.Leave/LoadSeconds;
            if (A>=1 || !Docked) { C.Actor->Destroy(); Cartons.RemoveAt(I); continue; }
            // Off the belt's end, through the open door and down into the lorry's body.
            C.Actor->SetActorLocation(FVector(FMath::Lerp(C.X,2070.f,A),FMath::Lerp(float(Spot.Y),float(DockedCentre.Y),A),-45*A*A));
            ++I;
            continue;
        }
        C.X=FMath::Min(BeltEnd-BoxHalf-5-Slot*Spacing,C.X+BeltSpeed*Dt);
        C.Actor->SetActorLocation(FVector(C.X,Spot.Y,0));
        ++Slot; ++I;
    }
    for (int I=0;I<Empties.Num();++I) {
        FEmpty& E=Empties[I];
        E.X=FMath::Max(HeadX+I*Spacing,E.X-BeltSpeed*Dt);
        E.Actor->SetActorLocation(FVector(E.X,InY,0));
    }
    if (SwapTime>=0) {
        SwapTime+=Dt;
        if (Incoming) {
            const FVector From=Incoming->GetActorLocation();
            const FVector At=SwapTime<SwapSlide?
                FVector(FMath::Lerp(HeadX,float(Spot.X),FMath::SmoothStep(0.f,1.f,SwapTime/SwapSlide)),InY,0):
                FVector(Spot.X,FMath::Lerp(InY,float(Spot.Y),FMath::SmoothStep(0.f,1.f,(SwapTime-SwapSlide)/SwapPush)),0);
            if (!From.Equals(At)) Incoming->SetActorLocation(At);
        }
        if (SwapTime>=SwapSlide+SwapPush) {
            if (Incoming) Incoming->Destroy();
            Incoming=nullptr;
            SwapTime=-1;
            if (Box) Box->SetActorHiddenInGame(false);
        }
    }
}

void ARoboCellDock::Tick(float Dt) {
    Super::Tick(Dt);
    const auto& S=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State();
    const auto& W=S.workshop;
    if (!W.enabled) return;
    const RoboCell::ClockPlan& K=W.data.clock;
    float M=(ARoboCellSky::ShownHour(W)-K.lorry)*60;
    M-=1440*FMath::RoundToFloat(M/1440);   // -720..720: before or after tonight's visit
    Lorry=LorryPose(M,K.lorryWait);
    const FVector Offset(Lorry.Centre-DockedCentre,0);
    for (TActorIterator<ARoboCellEnvironment> It(GetWorld());It;++It) {
        It->HoldMotion(TEXT("Truck"),0,Lorry.bShown,FRotator(0,Lorry.Yaw,0),Offset);
        It->HoldMotion(TEXT("DockDoor"),Lorry.Door,true);
        It->HoldMotion(TEXT("DockDoorLow"),Lorry.Door,true);
        It->HoldMotion(TEXT("Gate"),Lorry.Gate,true);
    }
    UpdateBelts(S,Dt,M);
    RefreshScreen(S);
}

// The post terminal's screen (factory_layout.py TERMINAL): a Slate panel in world space, like the controls desk's.
void ARoboCellDock::BuildScreen() {
    Screen=NewObject<UWidgetComponent>(this);
    AddInstanceComponent(Screen);
    Screen->SetupAttachment(GetRootComponent());
    Screen->SetWidgetSpace(EWidgetSpace::World);
    Screen->SetDrawSize(FVector2D(520,300));
    Screen->SetBlendMode(EWidgetBlendMode::Opaque);
    Screen->SetTwoSided(true);
    Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Screen->SetCastShadow(false);
    Screen->SetCanEverAffectNavigation(false);
    Screen->RegisterComponent();
    Screen->SetWorldLocationAndRotation(ScreenAt,FRotator(0,180,0));
    Screen->SetWorldScale3D(FVector(52./520));
    const TSharedRef<SVerticalBox> Column=SNew(SVerticalBox);
    auto Line=[&](int Size,const ANSICHAR* Weight,const FLinearColor& Color,float Gap) {
        TSharedPtr<STextBlock> Text;
        Column->AddSlot().AutoHeight().Padding(0,Gap,0,0)
            [SAssignNew(Text,STextBlock).Font(FCoreStyle::GetDefaultFontStyle(Weight,Size)).ColorAndOpacity(Color)];
        ScreenLines.Add(Text);
    };
    // Soft colours, as on the desk: the screen is unlit and must not glare in the dark.
    Line(18,"Bold",FLinearColor(.16f,.42f,.42f),0);
    Line(36,"Bold",FLinearColor(.72f,.76f,.72f),14);
    Line(21,"Regular",FLinearColor(.62f,.66f,.62f),10);
    Line(19,"Regular",FLinearColor(.5f,.44f,.32f),8);
    Screen->SetSlateWidget(SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.006f,.014f,.016f)).Padding(FMargin(28,22))[Column]);
}

void ARoboCellDock::RefreshScreen(const RoboCell::App& S) {
    using namespace RoboCell;
    if (!Screen || ScreenLines.Num()<4) return;
    const auto& W=S.workshop;
    const Post& P=W.post;
    const int Unread=P.unread();
    int Notes=0;
    for (const Letter& L:P.letters) Notes+=L.kind==LetterKind::Note;
    FString Text[4]={TEXT("MERIDIAN WORKS   /   POST")};
    if (!P.arrived) {
        Text[1]=TEXT("NO POST YET");
        Text[2]=FString::Printf(TEXT("The lorry comes at %s"),*ARoboCellSky::ClockText(W.data.clock.lorry));
    } else if (Unread) {
        Text[1]=FString::Printf(TEXT("%d NEW LETTER%s"),Unread,Unread==1?TEXT(""):TEXT("S"));
        Text[2]=TEXT("E   Read the mail");
        Text[3]=FString::Printf(TEXT("%d from the shops, %d from M."),int(P.letters.size())-Notes,Notes);
    } else {
        Text[1]=TEXT("ALL READ");
        Text[2]=FString::Printf(TEXT("Tonight   %d boxes"),int(W.tonight.size()));
    }
    if (Text[3].IsEmpty() && W.dockBoxes)
        Text[3]=FString::Printf(TEXT("%d box%s at the dock for the lorry"),W.dockBoxes,W.dockBoxes==1?TEXT(""):TEXT("es"));
    for (int L=0;L<4;++L)
        if (!ScreenLines[L]->GetText().ToString().Equals(Text[L])) ScreenLines[L]->SetText(FText::FromString(Text[L]));
}
