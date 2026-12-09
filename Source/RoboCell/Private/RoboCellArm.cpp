#include "RoboCellArm.h"
#include "RoboCellSimSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "MeshDescriptionBuilder.h"
#include "StaticMeshAttributes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Components/TextRenderComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/SpotLight.h"
#include "EngineUtils.h"
#include "RoboCellEnvironment.h"
#include "RoboCellSky.h"
#include "RoboCellDock.h"
#include "RoboCellLines.h"
#include "GameDataAssets.h"
#include "RoboCell/game/Contact.h"
#include "Components/WidgetComponent.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

namespace {
const FColor Graphite(44,56,62), Steel(102,122,128), Amber(246,149,36), Ivory(195,203,195);
const FColor Palette[]={FColor(231,72,61),FColor(48,181,111),FColor(66,134,237)};
const auto Cube=TEXT("Cube"),Cylinder=TEXT("Cylinder"),Sphere=TEXT("Sphere");
struct FGasket {
    TArray<FVector> Vertices,Normals;
    TArray<int32> Indices;
    void Face(FVector A,FVector B,FVector C,FVector Centre) {
        FVector N=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
        if (FVector::DotProduct(N,A-Centre)<0) { Swap(B,C); N=-N; }
        int Base=Vertices.Num();
        Vertices.Append({A,B,C});
        Normals.Append({N,N,N});
        Indices.Append({Base,Base+2,Base+1});
    }
    void Divide(FVector A,FVector B,FVector C,FVector D,int Depth) {
        if (!Depth) {
            FVector Centre=(A+B+C+D)*.25;
            Face(A,B,C,Centre); Face(A,C,D,Centre); Face(A,D,B,Centre); Face(B,D,C,Centre);
            return;
        }
        FVector AB=(A+B)*.5,AC=(A+C)*.5,AD=(A+D)*.5,BC=(B+C)*.5,BD=(B+D)*.5,CD=(C+D)*.5;
        Divide(A,AB,AC,AD,Depth-1); Divide(AB,B,BC,BD,Depth-1);
        Divide(AC,BC,C,CD,Depth-1); Divide(AD,BD,CD,D,Depth-1);
    }
};
const FGasket& Gasket(int Depth) {
    static TMap<int,FGasket> Cache;
    Depth=FMath::Clamp(Depth,0,4);
    if (auto* Found=Cache.Find(Depth)) return *Found;
    auto& Mesh=Cache.Add(Depth);
    float Edge=RoboCell::PART_SIZE/FMath::Sqrt(2.f/3),Radius=Edge/FMath::Sqrt(3.f);
    Mesh.Divide(CellPosition({Radius,0,0}),CellPosition({-Radius/2,0,Edge/2}),
        CellPosition({-Radius/2,0,-Edge/2}),CellPosition({0,RoboCell::PART_SIZE,0}),Depth);
    return Mesh;
}
void Beam(UStaticMeshComponent* C,FVector A,FVector B,double Width,double Height) {
    FVector D=B-A;
    C->SetWorldLocationAndRotation((A+B)*.5,D.Rotation());
    C->SetWorldScale3D(FVector(D.Size(),Width,Height)/100);
}
using FMeshes=TArray<TObjectPtr<UStaticMeshComponent>>;
// Pose the visual chain (3 links, 3 joints, palm, 2 fingers) from forward kinematics.
// Fingers sit 2.5 + Stroke * Grip cm either side of the jaw centre (Classic 6.5; claw mode uses ClawState's stroke).
void PoseChain(const RoboCell::ArmPose& P,float Grip,const FMeshes& Links,const FMeshes& Joints,UStaticMeshComponent* PalmBar,const FMeshes& Fingers,const FVector* SideOverride=nullptr,double Stroke=6.5) {
    const FVector Tip=CellPosition(P.tip);
    const FVector Axis=CellPosition(P.frame[4].column(0)).GetSafeNormal();
    const FVector Side=SideOverride?*SideOverride:CellPosition(P.frame[4].column(2)).GetSafeNormal();
    const FVector Palm=Tip-12.5*Axis;
    const FVector Points[]={CellPosition(P.shoulder),CellPosition(P.elbow),CellPosition(P.wrist),Palm};
    for(int I=0;I<3;++I) {
        Beam(Links[I],Points[I],Points[I+1],14-I*2,17-I*3);
        Joints[I]->SetWorldLocation(Points[I]);
    }
    const double Spread=2.5+Stroke*Grip, PalmHalf=FMath::Max(10.,Spread+1);
    Beam(PalmBar,Palm-Side*PalmHalf,Palm+Side*PalmHalf,4,5);
    for(int I=0;I<2;++I) {
        const FVector Offset=Side*((I?1:-1)*Spread);
        Beam(Fingers[I],Palm+Offset,Tip+Offset,2,4);
    }
}
}

ARoboCellFixture::ARoboCellFixture() {
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
}
UMaterialInstanceDynamic* ARoboCellFixture::Paint(FColor Color) {
    if (auto* Found=Materials.Find(Color)) return *Found;
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto* Mat=UMaterialInstanceDynamic::Create(Base,this);
    Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor(Color));
    Materials.Add(Color,Mat);
    return Mat;
}
UStaticMeshComponent* ARoboCellFixture::Shape(const TCHAR* Mesh,FVector Pos,FVector Size,FColor Color) {
    FString Path=FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Mesh,Mesh);
    auto* C=NewObject<UStaticMeshComponent>(this);
    AddInstanceComponent(C);
    C->SetupAttachment(GetRootComponent());
    C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
    C->SetMaterial(0,Paint(Color));
    C->SetRenderCustomDepth(true); C->SetCustomDepthStencilValue(0);
    C->SetRelativeLocation(Pos);
    C->SetRelativeScale3D(Size/100);
    C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    if (bNavInert) C->SetCanEverAffectNavigation(false);
    C->RegisterComponent();
    return C;
}
void ARoboCellBin::Build(int Index) {
    const auto& Bin=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().bins[Index];
    SetActorLocation(CellPosition(Bin.pos));
    BinIndex=Index;
    Interior=NewObject<UBoxComponent>(this);
    AddInstanceComponent(Interior);
    Interior->SetupAttachment(GetRootComponent());
    Interior->SetBoxExtent(FVector(20,20,11));
    Interior->SetRelativeLocation(FVector(0,0,11));
    Interior->SetCollisionProfileName(TEXT("Trigger"));
    Interior->RegisterComponent();
    const FColor Accent=Palette[Bin.colorIndex];
    Shape(Cube,{0,0,1},{42,42,2},Graphite)->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    for (int Side:{-1,1}) {
        Shape(Cube,{Side*20.,0,10},{2,42,20},Accent)->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Shape(Cube,{0,Side*20.,10},{38,2,20},Accent)->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Shape(Cube,{0,Side*21.,11},{15,1,5},Ivory);
    }
}
int ARoboCellBin::MatchingPartsInside() const {
    const auto& S=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State();
    TArray<AActor*> Overlaps;
    Interior->GetOverlappingActors(Overlaps,ARoboCellPart::StaticClass());
    int Count=0;
    for (auto* A:Overlaps) {
        int I=CastChecked<ARoboCellPart>(A)->Index;
        if (S.parts[I].colorIndex==S.bins[BinIndex].colorIndex) ++Count;
    }
    return Count;
}
void ARoboCellPart::Build(int PartIndex) {
    Index=PartIndex;
    auto& State=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State();
    if (State.parts[Index].kind>=0) { BuildToy(State.parts[Index]); return; }
    SetActorLocation(CellPosition(State.parts[Index].pos));
    auto* Centre=NewObject<USphereComponent>(this);
    AddInstanceComponent(Centre);
    Centre->SetupAttachment(GetRootComponent());
    Centre->SetSphereRadius(2);
    Centre->SetRelativeLocation(FVector(0,0,8));
    Centre->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Centre->SetCollisionObjectType(ECC_WorldDynamic);
    Centre->SetCollisionResponseToAllChannels(ECR_Ignore);
    Centre->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Overlap);
    Centre->RegisterComponent();
    const auto& Data=Gasket(State.set.sierpinskiDepth);
    auto* M=NewObject<UProceduralMeshComponent>(this);
    AddInstanceComponent(M);
    M->SetupAttachment(GetRootComponent());
    M->bUseComplexAsSimpleCollision=false;
    M->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    // Parts move and are registered before their mesh exists; they must never shape the navmesh.
    M->SetCanEverAffectNavigation(false);
    M->RegisterComponent();
    TArray<FVector> Hull;
    for (const auto& V:Gasket(0).Vertices) Hull.AddUnique(V);
    M->AddCollisionConvexMesh(Hull);
    M->CreateMeshSection_LinearColor(0,Data.Vertices,Data.Indices,Data.Normals,{},{},{},true);
    M->SetMaterial(0,Paint(Palette[State.parts[Index].colorIndex]));
    M->SetRenderCustomDepth(true);
    M->SetCustomDepthStencilValue(Index+1);
    Surface=M;
}
// Order No. 1 toys (docs/12 §9) from engine basic shapes. The grasp axis (jaw-closing direction) is local Y;
// every toy also differs by silhouette and a cream pattern, so colour is never the only cue.
void ARoboCellPart::BuildToy(const RoboCell::Part& P) {
    Kind=P.kind; Colour=P.colorIndex;
    bNavInert=true;
    const FColor Bright[]={FColor(231,72,61),FColor(48,181,111),FColor(66,134,237)};
    const FColor Brown[]={FColor(150,98,58),FColor(196,146,92),FColor(122,86,66)};
    const FColor Cream(240,232,210), Duck(250,206,48), Beak(240,120,40), Ink(30,30,34);
    const int C=FMath::Clamp(P.colorIndex,0,2);
    switch (RoboCell::ToyKind(P.kind)) {
    case RoboCell::ToyKind::Block:
        Shape(Cube,{0,0,7.5},{15,15,15},Bright[C]);
        Shape(Cube,{0,0,15.1},{9,9,.4},Cream);
        break;
    case RoboCell::ToyKind::Ball:
        Shape(Sphere,{0,0,8},{16,16,16},Bright[C]);
        Shape(Cylinder,{0,0,8},{16.4,16.4,3},Cream);
        break;
    case RoboCell::ToyKind::Duck:
        Shape(Sphere,{0,0,6},{20,12,11},Duck);
        Shape(Sphere,{6,0,13},{9,9,9},Duck);
        Shape(TEXT("Cone"),{11.5,0,12.5},{4,4,5},Beak)->SetRelativeRotation(FRotator(-90,0,0));
        for (int Side:{-1,1}) Shape(Sphere,{9,Side*3.,15},{1.6,1.6,1.6},Ink);
        break;
    default:
        Shape(Sphere,{0,0,7},{13,15,14},Brown[C]);
        Shape(Sphere,{0,0,17},{11,11,10},Brown[C]);
        for (int Side:{-1,1}) {
            Shape(Sphere,{0,Side*4.5,22},{4.5,4.5,4.5},Brown[C]);
            Shape(Sphere,{1,Side*7.5,9},{4,4,6},Brown[C]);
        }
        Shape(Sphere,{5,0,16},{4,5,3.5},Cream);
        break;
    }
    SetActorLocation(CellPosition(P.pos));
}
void ARoboCellPart::SetTwoSided(bool Enabled) {
    if (!Surface) return;
    const auto& Data=Gasket(GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().set.sierpinskiDepth);
    if (!Enabled) { Surface->ClearMeshSection(1); return; }
    auto Back=Data.Indices;
    auto Normals=Data.Normals;
    for (int I=0;I<Back.Num();I+=3) Swap(Back[I],Back[I+2]);
    for (auto& N:Normals) N=-N;
    Surface->CreateMeshSection_LinearColor(1,Data.Vertices,Back,Normals,{},{},{},false);
    Surface->SetMaterial(1,Surface->GetMaterial(0));
}
ARoboCellArm::ARoboCellArm() {
    PrimaryActorTick.bCanEverTick=true;
}
// People and vehicles are presentations of Core-simulated agents: they must not carve the navmesh
// (the operator would otherwise cut a hole where it stands and could never path or walk).
void ARoboCellArm::UnmarkNavigation(AActor* Figure) {
    TInlineComponentArray<UPrimitiveComponent*> Pieces;
    Figure->GetComponents(Pieces);
    for (UPrimitiveComponent* Piece:Pieces) Piece->SetCanEverAffectNavigation(false);
}
ARoboCellFixture* ARoboCellArm::SpawnWorker() {
    auto* Worker=GetWorld()->SpawnActor<ARoboCellFixture>();
    for (int Sign:{-1,1}) {
        Worker->Shape(Cube,{-4,Sign*8.,6},{24,12,12},Graphite);
        Worker->Shape(Cylinder,{0,Sign*8.,46},{12,12,73},Steel);
        Worker->Shape(Cylinder,{0,Sign*18.,99},{10,10,46},Steel);
    }
    Worker->Shape(Cube,{0,0,104},{23,31,56},Amber);
    Worker->Shape(Cube,{0,0,106},{24,32,5},Ivory);
    Worker->Shape(Sphere,{0,0,145},{25,25,30},FColor(184,136,105));
    Worker->Shape(Sphere,{0,0,156},{30,30,17},Amber);
    Worker->Shape(Cylinder,{0,0,153},{34,32,3},Amber);
    UnmarkNavigation(Worker);
    return Worker;
}
void ARoboCellArm::BeginPlay() {
    Super::BeginPlay();
    auto& S=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State();
    Alert=LoadObject<USoundBase>(nullptr,TEXT("/Engine/EngineSounds/1kSineTonePing.1kSineTonePing"));
    Operator=SpawnWorker();
    auto* Bench=GetWorld()->SpawnActor<ARoboCellFixture>();
    const float Half=CellPosition({RoboCell::TABLE_HALF,0,0}).Y;
    const float Floor=CellPosition({0,RoboCell::FLOOR_Y,0}).Z;
    auto* FloorMesh=Bench->Shape(Cube,{0,0,Floor-5},{5000,5000,10},FColor(76,93,99));
    if (GetWorld()->GetMapName().Contains(TEXT("L_Factory_Persistent"))) FloorMesh->SetVisibility(false);
    FloorMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    FloorMesh->SetRenderCustomDepth(true); FloorMesh->SetCustomDepthStencilValue(201);
    // Order No. 1 works on a dark walnut bench (play-test 2: the light top glared white under the lamp).
    auto* Table=Bench->Shape(Cube,{0,0,-5},{Half*2,Half*2,10},S.workshop.enabled?FColor(84,62,46):FColor(139,157,159));
    Table->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Table->SetRenderCustomDepth(true); Table->SetCustomDepthStencilValue(200);
    for (int X:{-1,1}) for (int Y:{-1,1})
        Bench->Shape(Cube,{X*(Half-12),Y*(Half-12),Floor*.5},{14,14,-Floor},Graphite);
    for (int Sign:{-1,1}) {
        Bench->Shape(Cube,{Sign*(Half-4),0,.2},{3,Half*2-8,.4},Amber);
        Bench->Shape(Cube,{0,Sign*(Half-4),.2},{Half*2-8,3,.4},Amber);
        Bench->Shape(Cube,{Sign*(Half-8),0,-14},{8,Half*2-16,18},Graphite);
        Bench->Shape(Cube,{0,Sign*(Half-8),-14},{Half*2-16,8,18},Graphite);
    }
    for (auto& O:S.obstacles) {
        auto Size=CellPosition(O.h).GetAbs()*2;
        Bench->Shape(Cube,CellPosition(O.c),Size,Steel);
        Bench->Shape(Cube,CellPosition(O.c)+FVector(0,0,Size.Z*.38),FVector(Size.X+1,Size.Y+1,3),Amber);
    }
    Shape(Cylinder,{0,0,4},{53,53,8},Graphite);
    Shape(Cylinder,{0,0,17},{39,39,21},Amber);
    Shape(Cylinder,{0,0,27},{34,34,5},Graphite);
    for (int I=0;I<3;++I) {
        Links.Add(Shape(Cube,{},{1,1,1},Amber));
        Joints.Add(Shape(Sphere,{},{20.-I*3,20.-I*3,20.-I*3},Graphite));
    }
    PalmBar=Shape(Cube,{},{1,1,1},Steel);
    for (int I=0;I<2;++I) Fingers.Add(Shape(Cube,{},{1,1,1},Steel));
    BuildGhost();
    for(int I=0;I<int(S.bins.size());++I) GetWorld()->SpawnActor<ARoboCellBin>()->Build(I);
    for(int I=0;I<int(S.parts.size());++I) {
        auto* P=GetWorld()->SpawnActor<ARoboCellPart>(); P->Build(I); Parts.Add(P);
    }
    if (S.workshop.enabled) BuildWorkshop(S);
    Refresh();
}
void ARoboCellArm::Tick(float Dt) {
    Super::Tick(Dt);
    // Review shots pin the ghost at a moment (-GhostAt=seconds); otherwise it runs on real time.
    float Pinned=-1;
    if (GhostArmed && FParse::Value(FCommandLine::Get(),TEXT("GhostAt="),Pinned)) GhostClock=Pinned;
    else if (GhostArmed) GhostClock+=Dt;
    Refresh();
}
void ARoboCellArm::RefreshGuards(const RoboCell::App& S) {
    const auto& G=S.guards;
    const bool Visible=G.twoTier || G.interlocks || G.logging || G.bypass || G.emergency!=RoboCell::StopStage::Ready;
    if (!Visible && !GuardStation) return;
    if (!GuardStation) {
        GuardStation=GetWorld()->SpawnActor<ARoboCellFixture>();
        const FVector Panel=CellPosition({5.5f,RoboCell::FLOOR_Y,2});
        GuardStation->Shape(Cube,Panel+FVector(0,0,59),{18,68,118},Steel);
        auto Button=[&](FName Action,float Y,FColor Color) {
            auto* Control=GuardStation->Shape(Sphere,Panel+FVector(-11,Y,103),{14,14,14},Color);
            Control->ComponentTags.Add(Action);
        };
        Button(TEXT("Emergency"),-19,FColor::Red);
        Button(TEXT("Acknowledge"),0,FColor::Blue);
        Button(TEXT("Resume"),19,FColor::Green);
        for (int I=0;I<4;++I)
            StackLamps.Add(GuardStation->Shape(Cylinder,Panel+FVector(0,21,127+I*9),{13,13,8},Graphite));
        const FVector Door=CellPosition({-4.8f,RoboCell::FLOOR_Y,-1.5f});
        for (int Sign:{-1,1})
            GuardStation->Shape(Cube,Door+FVector(Sign*36.,0,67),{6,8,134},Amber);
        GatePanel=GuardStation->Shape(Cube,Door+FVector(0,0,68),{65,4,82},Steel);
        GatePanel->ComponentTags.Add(TEXT("Door"));
    }
    GuardStation->SetActorHiddenInGame(!Visible);
    GuardStation->SetActorEnableCollision(Visible);
    if (!Visible) return;
    const FColor Colors[]={FColor::Green,FColor::Yellow,FColor::Red,FColor::Blue};
    for (int I=0;I<StackLamps.Num();++I)
        StackLamps[I]->SetMaterial(0,Paint(I==int(G.light)?Colors[I]:Graphite));
    GatePanel->SetRelativeRotation(FRotator(0,G.doorOpen?85:0,0));
    if (G.interlocks) {
        const auto& Box=S.curtainVolume;
        for (int I=0;I<6;++I) {
            auto Center=Box.c;
            Center.y+=Box.h.y*(I/2.5f-1);
            const auto Half=RoboCell::Vec3(0,0,Box.h.z);
            DrawDebugLine(GetWorld(),CellPosition(Center-Half),CellPosition(Center+Half),
                G.curtainBroken?FColor::Red:FColor::Cyan,false,-1,0,1);
        }
    }
    if (G.twoTier)
        DrawDebugCircle(GetWorld(),FVector(0,0,1),CellPosition({S.safetyRadius+G.outerMargin,0,0}).Size(),
            80,FColor::Yellow,false,-1,0,2,FVector::ForwardVector,FVector::RightVector,false);
}
void ARoboCellArm::Refresh() {
    const auto& S=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State();
    RefreshGuards(S);
    while (Workers.Num()<S.traffic.workers) Workers.Add(SpawnWorker());
    while (Workers.Num()>S.traffic.workers) Workers.Pop()->Destroy();
    for (int I=0;I<Workers.Num();++I) Workers[I]->SetActorLocation(CellPosition(S.traffic.positions[I]));
    if (S.traffic.workers>0 && !Forklift) {
        Forklift=GetWorld()->SpawnActor<ARoboCellFixture>();
        Forklift->Shape(Cube,{0,0,40},{105,65,42},Amber);
        Forklift->Shape(Cube,{-25,0,67},{28,38,22},Graphite);
        for (int Sign:{-1,1}) {
            Forklift->Shape(Cube,{46,Sign*21.,64},{8,7,110},Graphite);
            Forklift->Shape(Cube,{79,Sign*21.,15},{66,8,5},Steel);
            for (int End:{-1,1}) {
                auto* Wheel=Forklift->Shape(Cylinder,{End*34.,Sign*31.,16},{32,32,11},Graphite);
                Wheel->SetRelativeRotation(FRotator(0,0,90));
            }
        }
        UnmarkNavigation(Forklift);
    }
    if (Forklift) {
        Forklift->SetActorHiddenInGame(S.traffic.workers==0);
        Forklift->SetActorEnableCollision(S.traffic.workers>0);
        Forklift->SetActorLocationAndRotation(CellPosition(S.traffic.forklift),CellPosition(S.traffic.forkliftDirection).Rotation());
    }
    Operator->SetActorLocation(CellPosition(S.op.pos));
    Operator->SetActorHiddenInGame(S.claw.enabled);   // Order No. 1: the keeper works alone
    Operator->SetActorEnableCollision(!S.claw.enabled);   // and the hidden Lab operator must not block the walking keeper
    if (S.beepSerial!=LastBeep) {
        LastBeep=S.beepSerial;
        if (Alert) UGameplayStatics::PlaySound2D(this,Alert,.35f);
    }
    if (S.set.safetyEnabled && !S.claw.enabled) {
        const bool Flash=(int(GetWorld()->GetTimeSeconds()*4)%2)==0;
        const auto Color=S.zoneBreached?(Flash?FColor::Red:FColor(130,25,16)):FColor(225,180,52);
        const double Radius=CellPosition({S.safetyRadius,0,0}).Size();
        for (double Z:{1.0,80.0}) {
            DrawDebugCircle(GetWorld(),FVector(0,0,Z),Radius,64,Color,false,-1,0,S.zoneBreached?3:1,
                FVector::ForwardVector,FVector::RightVector,false);
        }
    }
    const auto& P=S.pose;
    if (S.set.axes) {
        for (const auto& Frame:P.frame) {
            const FVector Origin=CellPosition(Frame.translation());
            const FColor Colors[]={FColor::Red,FColor::Green,FColor::Blue};
            for (int I=0;I<3;++I)
                DrawDebugLine(GetWorld(),Origin,Origin+CellPosition(Frame.column(I))*.5,Colors[I],false,-1,1,1);
        }
    }
    if (S.set.bounds) {
        for (const auto& Box:S.obstacles)
            DrawDebugBox(GetWorld(),CellPosition(Box.c),CellPosition(Box.h).GetAbs(),FColor::Yellow,false,-1,1,1);
        const auto Box=S.op.box();
        DrawDebugBox(GetWorld(),CellPosition(Box.c),CellPosition(Box.h).GetAbs(),FColor::Cyan,false,-1,1,1);
    }
    FVector Tip=CellPosition(P.tip);
    if (S.physicalDrops && S.arm.heldPart<0) {
        const float Height=CellPosition({0,S.graspHeight,0}).Z;
        const float NearRadius=CellPosition({0,S.graspRadius,0}).Z;
        const float FarRadius=NearRadius+Height*FMath::Tan(FMath::DegreesToRadians(S.graspHalfAngle));
        bool Ready=false;
        for (const auto& Part:S.parts)
            if (Part.state==RoboCell::PART_TABLE && RoboCell::graspAligned(S,Part)) Ready=true;
        const FColor Color=Ready?FColor::Green:FColor::Cyan;
        const FVector Far=Tip+FVector::DownVector*Height;
        for (int I=0;I<16;++I) {
            const float Angle=I*UE_TWO_PI/16;
            const float Next=(I+1)*UE_TWO_PI/16;
            const FVector D(FMath::Cos(Angle),FMath::Sin(Angle),0);
            const FVector N(FMath::Cos(Next),FMath::Sin(Next),0);
            DrawDebugLine(GetWorld(),Far+D*FarRadius,Far+N*FarRadius,Color);
            DrawDebugLine(GetWorld(),Tip+D*NearRadius,Tip+N*NearRadius,Color);
            if (I%4==0) DrawDebugLine(GetWorld(),Tip+D*NearRadius,Far+D*FarRadius,Color);
        }
    }
    const FVector JawSide=CellPosition(RoboCell::yawAxis(RoboCell::jawYaw(S))).GetSafeNormal();
    PoseChain(P,S.arm.theta[RoboCell::J_GRIPPER],Links,Joints,PalmBar,Fingers,S.claw.enabled?&JawSide:nullptr,
        S.claw.enabled?CellPosition({S.claw.fingerStroke,0,0}).Size():6.5);
    for(int I=0;I<3;++I) Links[I]->SetMaterial(0,Paint(S.arm.linkHit[I]?FColor::Red:(I==2?Steel:Amber)));
    for(int I=0;I<2;++I) Fingers[I]->SetMaterial(0,Paint(S.arm.linkHit[2]?FColor::Red:Graphite));
    RefreshGhost(S);
    if (S.feed.enabled && !Belt) {
        Belt=GetWorld()->SpawnActor<ARoboCellFixture>();
        const float Middle=(S.feed.entryX+S.feed.pickupX)*.5f;
        const float Length=CellPosition({S.feed.entryX-S.feed.pickupX+.5f,0,0}).Y;
        const FVector Center=CellPosition({Middle,0,0});
        Belt->Shape(Cube,Center+FVector(0,0,-3),{42,Length,6},Graphite);
        for (int Edge:{-1,1}) Belt->Shape(Cube,Center+FVector(Edge*22.,0,1),{3,Length,4},Amber);
        for (int I=0;I<=12;++I) Belt->Shape(Cube,Center+FVector(0,(I/12.-.5)*Length,.3),{40,1,1},Steel);
    }
    if (Belt) { Belt->SetActorHiddenInGame(!S.feed.enabled); Belt->SetActorEnableCollision(S.feed.enabled); }
    if (S.workshop.enabled) RefreshWorkshop(S);
    for(int I=0;I<Parts.Num() && I<int(S.parts.size());++I) {
        if (S.parts[I].kind!=Parts[I]->Kind || (S.parts[I].kind>=0 && S.parts[I].colorIndex!=Parts[I]->Colour)) {
            // A packed toy went back to the hopper as a different toy: rebuild its actor.
            Parts[I]->Destroy();
            Parts[I]=GetWorld()->SpawnActor<ARoboCellPart>();
            Parts[I]->Build(I);
        }
        const bool Visible=S.parts[I].state!=RoboCell::PART_QUEUED;
        Parts[I]->SetActorHiddenInGame(!Visible);
        Parts[I]->SetActorEnableCollision(Visible);
        Parts[I]->SyncPhysical(S, GetWorld()->GetDeltaSeconds());
    }
}

void ARoboCellArm::BuildGhost() {
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/RoboCell/Materials/M_Ghost.M_Ghost"));
    if (!Base) { UE_LOG(LogTemp,Warning,TEXT("M_Ghost missing: run Tools/smoke.ps1 to generate it. Ghost preview disabled.")); return; }
    auto* Glass=UMaterialInstanceDynamic::Create(Base,this);
    Glass->SetVectorParameterValue(TEXT("Color"),FLinearColor(.2f,.85f,1.f));
    Glass->SetScalarParameterValue(TEXT("Opacity"),.35f);
    auto Make=[&](const TCHAR* Mesh,FVector Size) {
        auto* C=Shape(Mesh,{},Size,Steel);
        C->SetMaterial(0,Glass);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(false);
        C->SetRenderCustomDepth(false);
        C->SetVisibility(false);
        return C;
    };
    for (int I=0;I<3;++I) {
        GhostLinks.Add(Make(Cube,{1,1,1}));
        GhostJoints.Add(Make(Sphere,{20.-I*3,20.-I*3,20.-I*3}));
    }
    GhostPalm=Make(Cube,{1,1,1});
    for (int I=0;I<2;++I) GhostFingers.Add(Make(Cube,{1,1,1}));
}
void ARoboCellArm::RefreshGhost(const RoboCell::App& S) {
    if (!GhostPalm) return;
    const float* Pose=S.puzzle.level?S.puzzle.draft:S.teach.preview?S.teach.selectedPose():nullptr;
    // Program 001 (docs/12 §13.2): the founder's last recorded motion plays as a ghost when the arm wakes.
    // It reaches into empty air, closes softly, starts to turn toward the bench and freezes mid-move.
    float Program[RoboCell::J_COUNT];
    const int Stage=ProgramGhostState();
    if (!Pose && Stage) {
        struct FKey { float Time; float Theta[RoboCell::J_COUNT]; };
        static const FKey Keys[]={{2.0f,{70,30,-62,-58,1}},{3.2f,{70,30,-62,-58,.35f}},{5.4f,{125,42,-78,-52,.35f}}};
        const float T=FMath::Min(GhostClock,4.6f);   // frozen at about 60% of the turn
        const float* From=GhostStart;
        float Start=0;
        for (const auto& Key:Keys) {
            if (T<=Key.Time) {
                const float A=FMath::SmoothStep(0.f,1.f,(T-Start)/(Key.Time-Start));
                for (int J=0;J<RoboCell::J_COUNT;++J) Program[J]=FMath::Lerp(From[J],Key.Theta[J],A);
                break;
            }
            From=Key.Theta; Start=Key.Time;
        }
        // The frozen ghost flickers in its last second, then fades out.
        if (Stage==1 || GhostClock<6.5f || FMath::Frac(GhostClock*4)<.75f) Pose=Program;
    }
    const bool Show=Pose!=nullptr;
    for (UStaticMeshComponent* C:GhostLinks) C->SetVisibility(Show);
    for (UStaticMeshComponent* C:GhostJoints) C->SetVisibility(Show);
    for (UStaticMeshComponent* C:GhostFingers) C->SetVisibility(Show);
    GhostPalm->SetVisibility(Show);
    if (Show) PoseChain(RoboCell::computeFK(S.arm,Pose),Pose[RoboCell::J_GRIPPER],GhostLinks,GhostJoints,GhostPalm,GhostFingers);
}
int ARoboCellArm::ProgramGhostState() const {
    if (!GhostArmed || GhostClock<0 || GhostClock>7.5f) return 0;
    return GhostClock<4.6f?1:2;
}
void ARoboCellArm::BuildWorkshop(const RoboCell::App& S) {
    const auto& W=S.workshop;
    const FColor Kraft(201,162,111), Card(196,150,98), Rail(52,62,66);
    OrderBox=GetWorld()->SpawnActor<ARoboCellFixture>();
    OrderBox->SetActorLocation(CellPosition(W.boxPos));
    const double Half=CellPosition({W.boxHalf,0,0}).Size();
    OrderBox->Shape(Cube,{0,0,1},{Half*2,Half*2,2},Card);
    for (int Side:{-1,1}) {
        OrderBox->Shape(Cube,{Side*(Half-1),0,10},{2,Half*2,18},Kraft);
        OrderBox->Shape(Cube,{0,Side*(Half-1),10},{Half*2-4,2,18},Kraft);
    }
    // Hopper tray rim around the toy area.
    const FVector A=CellPosition(W.hopperMin), B=CellPosition(W.hopperMax);
    const FVector Lo(FMath::Min(A.X,B.X),FMath::Min(A.Y,B.Y),0), Hi(FMath::Max(A.X,B.X),FMath::Max(A.Y,B.Y),0);
    const FVector Mid=(Lo+Hi)*.5, Size=Hi-Lo+FVector(40,40,0);
    const FVector Origin=OrderBox->GetActorLocation();
    for (int Side:{-1,1}) {
        OrderBox->Shape(Cube,FVector(Mid.X+Side*Size.X*.5,Mid.Y,1.5)-Origin,{2,Size.Y,3},Rail);
        OrderBox->Shape(Cube,FVector(Mid.X,Mid.Y+Side*Size.Y*.5,1.5)-Origin,{Size.X,2,3},Rail);
    }
    // Order No. 1: a child's letter pinned on the order board beside Cell A (factory only).
    if (GetWorld()->GetMapName().Contains(TEXT("L_Factory_Persistent"))) {
        BuildDeskScreen();
        // The packing line, the lorry and the post terminal (play-test 5, stage 3).
        GetWorld()->SpawnActor<ARoboCellDock>()->Setup(OrderBox);
        // The hall's arm lines (play-test 5, stage 4).
        GetWorld()->SpawnActor<ARoboCellLines>();
        Letter=GetWorld()->SpawnActor<ARoboCellFixture>();
        Letter->SetActorLocation(FVector(420,673,182));
        Letter->Shape(Cube,{0,0,0},{34,.6,44},FColor(244,238,222));
        Letter->Shape(Sphere,{0,-.8,20},{2.2,2.2,2.2},FColor(200,40,40));
        // One text line per component: a child's hand-printed lines, then a water-smudged signature.
        auto Line=[&](const TCHAR* Words,double Z,float Size) {
            auto* Text=NewObject<UTextRenderComponent>(Letter);
            Letter->AddInstanceComponent(Text);
            Text->SetupAttachment(Letter->GetRootComponent());
            Text->SetRelativeLocationAndRotation(FVector(0,-.7,Z),FRotator(0,-90,0));
            Text->SetHorizontalAlignment(EHTA_Center);
            Text->SetVerticalAlignment(EVRTA_TextCenter);
            Text->SetWorldSize(Size);
            Text->SetTextRenderColor(FLinearColor(FColor(38,48,112)).ToFColor(false));   // the text material reads it as linear
            Text->SetText(FText::FromString(Words));
            Text->RegisterComponent();
        };
        Line(TEXT("ORDER No. 1"),14,3.0f);
        const TCHAR* Body[]={TEXT("Dear Meridian,"),TEXT("please make me a bear"),TEXT("with one blue ear"),
            TEXT("like my old one."),TEXT("I'll come back for it.")};
        for (int I=0;I<5;++I) Line(Body[I],7-I*3.6,2.1f);
        Line(TEXT("-"),-14,2.1f);
        Letter->Shape(Cube,{-6,-.45,-14},{12,.2,3.2},FColor(168,178,204));   // the smudged name
    }
    // The work lamp over Cell A (docs/12 §13.3: "the lamp clicks on"), 4.3 m above the bench. Play-test 2: at 650 cd
    // the bench was ten times brighter than in daylight and the colours burnt out; ~75 cd gives the day theme's 4 lux.
    float LampCandelas=75;
    FParse::Value(FCommandLine::Get(),TEXT("LampCd="),LampCandelas);
    // ASpotLight's root already points down and SpawnActor composes the spawn rotation with it (a -90 pitch here aimed
    // the lamp at the roof); and a light must be Movable before it can be turned at runtime. So: spawn unrotated, make
    // it Movable, then aim it.
    auto SpawnLamp=[this](const FVector& From,const FVector& At) {
        auto* Light=GetWorld()->SpawnActor<ASpotLight>(From,FRotator::ZeroRotator);
        if (Light && Light->GetLightComponent()) {
            Light->GetLightComponent()->SetMobility(EComponentMobility::Movable);
            Light->SetActorRotation((At-From).Rotation());
        }
        return Light;
    };
    WorkLamp=SpawnLamp(FVector(0,0,430),FVector(0,0,0));
    if (auto* Lamp=WorkLamp?Cast<USpotLightComponent>(WorkLamp->GetLightComponent()):nullptr) {
        Lamp->SetIntensityUnits(ELightUnits::Candelas);
        Lamp->SetIntensity(LampCandelas);
        Lamp->SetLightColor(FLinearColor(1,.8f,.56f));
        Lamp->SetInnerConeAngle(20);
        Lamp->SetOuterConeAngle(34);
        Lamp->SetAttenuationRadius(1500);
    }
    // A clip light over the order board, on the same switch: the letter and M.'s notes are where the story lives, and
    // with the hall dark they need their own light (play-test 2).
    if (GetWorld()->GetMapName().Contains(TEXT("L_Factory_Persistent"))) {
        BoardLamp=SpawnLamp(FVector(300,470,195),FVector(300,674,185));
        if (auto* Lamp=BoardLamp?Cast<USpotLightComponent>(BoardLamp->GetLightComponent()):nullptr) {
            Lamp->SetIntensityUnits(ELightUnits::Candelas);
            Lamp->SetIntensity(LampCandelas*.25f);
            Lamp->SetLightColor(FLinearColor(1,.84f,.64f));
            Lamp->SetInnerConeAngle(34);
            Lamp->SetOuterConeAngle(50);
            Lamp->SetAttenuationRadius(600);
        }
    }
}
float RitualClock(const RoboCell::App& S) {
    if (!S.workshop.enabled || S.workshop.cycle.phase!=RoboCell::DayPhase::Morning) return -1;
    if (S.workshop.resumedNight==S.workshop.cycle.day) return 1000;   // a loaded save: the ritual has been seen
    float Pinned=-1;
    return FParse::Value(FCommandLine::Get(),TEXT("RitualAt="),Pinned)?Pinned:S.workshop.cycle.phaseTime;
}
bool ARoboCellArm::LampLit() const {
    return WorkLamp && WorkLamp->GetLightComponent() && WorkLamp->GetLightComponent()->IsVisible();
}
void ARoboCellArm::RefreshDay(const RoboCell::App& S) {
    using namespace RoboCell;
    const auto& W=S.workshop;
    const float Ritual=RitualClock(S);
    // Each morning re-arms Program 001; it plays once the camera has reached the cell.
    if (W.cycle.phase==DayPhase::Morning && GhostDay!=W.cycle.day) {
        GhostDay=W.cycle.day;
        GhostArmed=true;
        for (int J=0;J<J_COUNT;++J) GhostStart[J]=S.arm.theta[J];
    }
    float Pinned;
    if (Ritual>=0 && !FParse::Value(FCommandLine::Get(),TEXT("GhostAt="),Pinned)) GhostClock=Ritual-RitualGlideEnd;
    // The lamp switch sticks (M.'s first note): nothing on the first click, a flicker, then light.
    if (WorkLamp && WorkLamp->GetLightComponent()) {
        const bool On=Ritual<0 || Ritual>=.95f || (Ritual>=.45f && Ritual<.6f);
        if (WorkLamp->GetLightComponent()->IsVisible()!=On) WorkLamp->GetLightComponent()->SetVisibility(On);
        if (BoardLamp && BoardLamp->GetLightComponent()->IsVisible()!=On) BoardLamp->GetLightComponent()->SetVisibility(On);
    }
    // M.'s notes go up on the board beside Order No. 1, in the order they arrived.
    if (Letter && NoteSerial!=W.story.serial) {
        NoteSerial=W.story.serial;
        for (ARoboCellFixture* Old:Notes) if (Old) Old->Destroy();
        Notes.Reset();
        const auto* Data=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->GameData();
        for (const int Index:W.story.fired) {
            if (W.data.beats[Index].kind!=BeatKind::Note) continue;
            const int Slot=Notes.Num();
            auto* Note=GetWorld()->SpawnActor<ARoboCellFixture>();
            Note->SetActorLocation(FVector(374-Slot*44,671.6,166-(Slot%2)*2));
            Note->Shape(Cube,{0,0,0},{39,.4,32},FColor(246,240,214));
            Note->Shape(Sphere,{0,-.5,14},{1.8,1.8,1.8},FColor(60,90,170));
            const UStoryBeatAsset* Row=Data?Data->Beat(Index):nullptr;
            TArray<FString> Lines;
            (Row?Row->Body.ToString():FString(UTF8_TO_TCHAR(W.data.beats[Index].id.c_str()))).ParseIntoArray(Lines,TEXT("\n"));
            if (Row && !Row->Signature.IsEmpty()) Lines.Add(TEXT("- ")+Row->Signature.ToString());
            for (int L=0;L<Lines.Num();++L) {
                auto* Text=NewObject<UTextRenderComponent>(Note);
                Note->AddInstanceComponent(Text);
                Text->SetupAttachment(Note->GetRootComponent());
                Text->SetRelativeLocationAndRotation(FVector(0,-.5,8.5-L*3.9),FRotator(0,-90,0));
                Text->SetHorizontalAlignment(EHTA_Center);
                Text->SetVerticalAlignment(EVRTA_TextCenter);
                Text->SetWorldSize(2.25f);
                Text->SetTextRenderColor(FLinearColor(FColor(40,40,46)).ToFColor(false));   // linear: ink, not grey
                Text->SetText(FText::FromString(Lines[L]));
                Text->RegisterComponent();
            }
            Notes.Add(Note);
        }
    }
    // The lorry, the dock door and the gate follow the clock (ARoboCellDock, play-test 5 stage 3).
    for (TActorIterator<ARoboCellEnvironment> It(GetWorld());It;++It) {
        // Zone F (docs/12 §14): the crane stays parked against the north wall until it wakes on day 6. Sweeping over
        // the cell it blocked the overhead view (play-test 5).
        It->HoldMotion(TEXT("Crane"),2.4f,true);
    }
    // The controls desk (play-test 5) answers the claw: the joystick leans the way the claw moves (Core x/z are UE
    // y/-x) and twists with the jaws, the grip button lights while a toy is held, and the stack light is green
    // through the shift and amber in the morning and evening.
    constexpr float Lean=18, Twist=14;
    const FRotator Stick(S.claw.input.z*Lean,S.claw.rollInput*Twist,S.claw.input.x*Lean);
    DeskStick=FMath::RInterpTo(DeskStick,S.claw.enabled?Stick:FRotator::ZeroRotator,GetWorld()->GetDeltaSeconds(),14.f);
    const bool Shift=S.claw.enabled && W.cycle.phase==DayPhase::Shift;
    // The hall clock's hands (play-test 5, stage 2): pitch turns them clockwise as seen from the hall.
    const float Shown=ARoboCellSky::ShownHour(W);
    const FRotator HourHand(FMath::Fmod(Shown,12.f)*30.f,0,0), MinuteHand(FMath::Frac(Shown)*360.f,0,0);
    for (TActorIterator<ARoboCellEnvironment> It(GetWorld());It;++It) {
        It->HoldMotion(TEXT("ClockHour"),0,true,HourHand);
        It->HoldMotion(TEXT("ClockMinute"),0,true,MinuteHand);
        It->HoldMotion(TEXT("DeskStick"),0,true,DeskStick);
        It->HoldMotion(TEXT("DeskGripLit"),0,S.claw.enabled && S.arm.heldPart>=0);
        It->HoldMotion(TEXT("DeskGreenLit"),0,Shift);
        It->HoldMotion(TEXT("DeskAmberLit"),0,S.claw.enabled && !Shift);
    }
}
// The controls desk's screen (play-test 5): a Slate panel drawn in world space over the desk's display
// (factory_layout.py controls_desk: 80 x 34 cm, leaning back 12 degrees), so the desk shows what you are doing there.
void ARoboCellArm::BuildDeskScreen() {
    DeskScreen=NewObject<UWidgetComponent>(this);
    AddInstanceComponent(DeskScreen);
    DeskScreen->SetupAttachment(GetRootComponent());
    DeskScreen->SetWidgetSpace(EWidgetSpace::World);
    DeskScreen->SetDrawSize(FVector2D(640,272));
    DeskScreen->SetBlendMode(EWidgetBlendMode::Opaque);
    DeskScreen->SetTwoSided(true);
    DeskScreen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    DeskScreen->SetCastShadow(false);
    DeskScreen->SetCanEverAffectNavigation(false);
    DeskScreen->RegisterComponent();
    DeskScreen->SetWorldLocationAndRotation(FVector(-285,-193.4,9.8),FRotator(12,-90,0));
    DeskScreen->SetWorldScale3D(FVector(80./640));
    const TSharedRef<SVerticalBox> Column=SNew(SVerticalBox);
    auto Line=[&](int Size,const ANSICHAR* Weight,const FLinearColor& Color,float Gap) {
        TSharedPtr<STextBlock> Text;
        Column->AddSlot().AutoHeight().Padding(0,Gap,0,0)
            [SAssignNew(Text,STextBlock).Font(FCoreStyle::GetDefaultFontStyle(Weight,Size)).ColorAndOpacity(Color)];
        ScreenLines.Add(Text);
    };
    // Soft colours: the screen is unlit and must not glare in the dark hall.
    Line(20,"Bold",FLinearColor(.16f,.42f,.42f),0);    // night and phase
    Line(40,"Bold",FLinearColor(.72f,.76f,.72f),4);    // order number
    Line(21,"Regular",FLinearColor(.5f,.44f,.32f),0);  // shop and box count
    Line(24,"Regular",FLinearColor(.62f,.66f,.62f),12);   // what the order still needs
    Line(23,"Bold",FLinearColor(.5f,.5f,.5f),10);      // the claw's state (coloured per state)
    DeskScreen->SetSlateWidget(SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.006f,.014f,.016f)).Padding(FMargin(30,22))[Column]);
}
void ARoboCellArm::RefreshDeskScreen(const RoboCell::App& S) {
    using namespace RoboCell;
    if (!DeskScreen || ScreenLines.Num()<5) return;
    const auto& W=S.workshop;
    const auto* Data=GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->GameData();
    const DayPhase Phase=W.cycle.phase;
    const float Shown=ARoboCellSky::ShownHour(W);
    FString Needs;
    for (int K=0;K<TOY_KINDS;++K)
        if (W.order.need[K]) Needs+=FString::Printf(TEXT("%s%s  %d / %d"),Needs.IsEmpty()?TEXT(""):TEXT("      "),
            UTF8_TO_TCHAR(W.data.catalog.toys[K].name.c_str()),W.order.have[K],W.order.need[K]);
    const RoboCell::ClockPlan& K=W.data.clock;
    FString Status=TEXT("READY   move over a toy");
    FLinearColor Tone(.42f,.48f,.46f);
    if (Phase==DayPhase::Morning) {
        // Play-test 5, stage 3: the orders come with the lorry and are read at the post by the dock.
        Status=!W.post.arrived?FString::Printf(TEXT("LORRY AT %s   it brings the orders"),*ARoboCellSky::ClockText(K.lorry)):
            W.post.unread()?FString(TEXT("MAIL AT THE POST   by the dock")):
            FString::Printf(TEXT("SHIFT AT %s   Space starts it now"),*ARoboCellSky::ClockText(K.shiftStart));
        Tone=FLinearColor(.62f,.42f,.14f);
    }
    else if (Phase==DayPhase::Evening) { Status=TEXT("OFF DUTY   the cot is by the west wall"); Tone=FLinearColor(.62f,.42f,.14f); }
    else if (S.arm.heldPart>=0) {
        const Part& Held=S.parts[S.arm.heldPart];
        const bool Over=overOrderBox(S,Held.pos);
        Status=Over?FString(TEXT("OVER THE BOX   Space drops it")):
            FString::Printf(TEXT("HOLDING  %s"),UTF8_TO_TCHAR(W.data.catalog.toy(ToyKind(Held.kind)).name.c_str()));
        Tone=Over?FLinearColor(.22f,.6f,.3f):FLinearColor(.62f,.42f,.14f);
    }
    FString Text[]={
        FString::Printf(TEXT("NIGHT %d   /   %s   /   %s"),W.cycle.day,
            Phase==DayPhase::Morning?TEXT("BEFORE THE SHIFT"):Phase==DayPhase::Shift?TEXT("SHIFT"):TEXT("OFF DUTY"),*ARoboCellSky::ClockText(Shown)),
        FString::Printf(TEXT("ORDER  #%d"),W.order.number),
        FString::Printf(TEXT("%s      box %d of %d"),Data?*Data->ShopName(W.order.shop).ToString():TEXT(""),
            FMath::Min(W.cycle.ordersToday+1,dayPlan(W).orders),dayPlan(W).orders),
        Needs, Status};
    if (Phase==DayPhase::Morning && W.post.unread()) {   // the orders are still in the post
        Text[1]=TEXT("TONIGHT'S POST");
        Text[2]=FString::Printf(TEXT("%d boxes to pack"),dayPlan(W).orders);
        Text[3]=FString();
    }
    for (int L=0;L<5;++L)
        if (!ScreenLines[L]->GetText().ToString().Equals(Text[L])) ScreenLines[L]->SetText(FText::FromString(Text[L]));
    ScreenLines[4]->SetColorAndOpacity(Tone);
}
void ARoboCellArm::RefreshWorkshop(const RoboCell::App& S) {
    RefreshDay(S);
    RefreshDeskScreen(S);
    ProgramGhostPeak=FMath::Max(ProgramGhostPeak,ProgramGhostState());
    for (int I=0;I<Parts.Num() && I<int(S.parts.size());++I)
        if (S.parts[I].kind>=0) Parts[I]->SetActorRotation(FRotator(0,90-S.parts[I].yaw,0));
    if (S.arm.heldPart>=0) {
        // Drop guide (play-test 4): a plumb line from the held toy to where it would land, its outline there, and the
        // box rim lit, green when the drop lands in the box, amber when it would land outside.
        if (S.workshop.cycle.phase!=RoboCell::DayPhase::Shift) return;
        const auto& Held=S.parts[S.arm.heldPart];
        const bool Over=RoboCell::overOrderBox(S,Held.pos);
        const FColor Guide=Over?FColor(70,220,110):FColor(250,180,40);
        const RoboCell::Vec3 Land=RoboCell::landingSpot(S);
        const RoboCell::Solid F=RoboCell::toySolidAt(S,Held.kind,Land,Held.yaw);
        const FVector Base=CellPosition(Land)+FVector(0,0,.6);
        DrawDebugLine(GetWorld(),CellPosition(Held.pos),Base,Guide,false,-1,0,.6f);
        if (F.disc) DrawDebugCircle(GetWorld(),Base,CellPosition({F.hu,0,0}).Size(),32,Guide,false,-1,0,1.2f,FVector::ForwardVector,FVector::RightVector,false);
        else {
            const RoboCell::Vec3 U(F.ux,0,F.uz), V(F.uz,0,-F.ux);
            FVector Corner[4];
            for (int I=0;I<4;++I)
                Corner[I]=CellPosition(Land+U*((I==0||I==3)?F.hu:-F.hu)+V*(I<2?F.hv:-F.hv))+FVector(0,0,.6);
            for (int I=0;I<4;++I) DrawDebugLine(GetWorld(),Corner[I],Corner[(I+1)%4],Guide,false,-1,0,1.2f);
        }
        if (Over) {
            const auto& W=S.workshop;
            const double Half=CellPosition({W.boxHalf,0,0}).Size(), Top=CellPosition({0,W.boxHeight,0}).Z+.5;
            const FVector C=CellPosition(W.boxPos);
            const FVector Rim[4]={C+FVector(-Half,-Half,Top),C+FVector(Half,-Half,Top),C+FVector(Half,Half,Top),C+FVector(-Half,Half,Top)};
            for (int I=0;I<4;++I) DrawDebugLine(GetWorld(),Rim[I],Rim[(I+1)%4],Guide,false,-1,0,1.5f);
        }
        return;
    }
    // Grip ring: the grip the player would get right now (green secure, amber wobbly, red slips).
    int Toy;
    const auto Grip=RoboCell::previewGrip(S,Toy);
    const FVector Tip=CellPosition(S.pose.tip);
    FVector Centre(Tip.X,Tip.Y,1);
    double Radius=10;
    FColor Color(150,160,165);
    if (Toy>=0) {
        const auto& Spec=S.workshop.data.catalog.toy(RoboCell::ToyKind(S.parts[Toy].kind));
        Centre=CellPosition(S.parts[Toy].pos)+FVector(0,0,1);
        Radius=CellPosition({Spec.halfWidth,0,0}).Size()+5;
        Color=Grip.outcome==RoboCell::GripOutcome::Secure?FColor(70,220,110):Grip.outcome==RoboCell::GripOutcome::Wobbly?FColor(250,180,40):FColor(235,70,55);
    }
    DrawDebugCircle(GetWorld(),Centre,Radius,32,Color,false,-1,0,1.5f,FVector::ForwardVector,FVector::RightVector,false);
    DrawDebugLine(GetWorld(),Tip,FVector(Tip.X,Tip.Y,Centre.Z),Color,false,-1,0,.5f);
}
bool ARoboCellArm::GhostVisible() const {
    return GhostPalm && GhostPalm->IsVisible();
}
void ARoboCellArm::SetStress(bool Enabled,int Mode) {
    for (AActor* A : StressActors) A->Destroy();
    StressActors.Reset();
    if (!Enabled) return;
    const auto& Data=Gasket(GetWorld()->GetSubsystem<URoboCellSimSubsystem>()->State().set.sierpinskiDepth);
    if (!StressMesh) {
        FMeshDescription Description;
        FStaticMeshAttributes(Description).Register();
        FMeshDescriptionBuilder Builder;
        Builder.SetMeshDescription(&Description);
        Builder.SetNumUVLayers(1);
        const auto Group=Builder.AppendPolygonGroup(TEXT("Gasket"));
        TArray<FVertexInstanceID> Corners;
        for (int I=0;I<Data.Vertices.Num();++I) {
            auto Corner=Builder.AppendInstance(Builder.AppendVertex(Data.Vertices[I]));
            Builder.SetInstanceNormal(Corner,Data.Normals[I]);
            Builder.SetInstanceUV(Corner,FVector2D::ZeroVector);
            Corners.Add(Corner);
        }
        for(int I=0;I<Data.Indices.Num();I+=3)
            Builder.AppendTriangle(Corners[Data.Indices[I]],Corners[Data.Indices[I+1]],Corners[Data.Indices[I+2]],Group);
        StressMesh=NewObject<UStaticMesh>(this);
        StressMesh->GetStaticMaterials().Add(FStaticMaterial(Paint(Amber),TEXT("Gasket")));
        UStaticMesh::FBuildMeshDescriptionsParams Params;
        Params.bFastBuild=true; Params.bMarkPackageDirty=false; Params.bCommitMeshDescription=false;
        StressMesh->BuildFromMeshDescriptions({&Description},Params);
    }
    auto* Batch=GetWorld()->SpawnActor<ARoboCellFixture>();
    StressActors.Add(Batch);
    UInstancedStaticMeshComponent* Instances=nullptr;
    if (Mode==1) {
        Instances=NewObject<UInstancedStaticMeshComponent>(Batch);
        Batch->AddInstanceComponent(Instances);
        Instances->SetupAttachment(Batch->GetRootComponent());
        Instances->SetStaticMesh(StressMesh);
        Instances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Instances->RegisterComponent();
    }
    TArray<FVector> Vertices,Normals;
    TArray<int32> Indices;
    for(int X=-7;X<=7;++X) for(int Z=-7;Z<=7;++Z) {
        FVector Position=CellPosition({X*1.4f,RoboCell::FLOOR_Y+.01f,Z*1.4f});
        if (Mode==0) {
            auto* A=GetWorld()->SpawnActor<ARoboCellFixture>();
            StressActors.Add(A);
            auto* Mesh=NewObject<UStaticMeshComponent>(A);
            A->AddInstanceComponent(Mesh);
            Mesh->SetupAttachment(A->GetRootComponent());
            Mesh->SetStaticMesh(StressMesh);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetRelativeLocation(Position);
            Mesh->RegisterComponent();
        } else if (Instances) Instances->AddInstance(FTransform(Position));
        else {
            int Base=Vertices.Num();
            for(auto V:Data.Vertices) Vertices.Add(V+Position);
            Normals.Append(Data.Normals);
            for(int I:Data.Indices) Indices.Add(Base+I);
        }
    }
    if (Mode==2) {
        auto* Mesh=NewObject<UProceduralMeshComponent>(Batch);
        Batch->AddInstanceComponent(Mesh);
        Mesh->SetupAttachment(Batch->GetRootComponent());
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->RegisterComponent();
        Mesh->CreateMeshSection_LinearColor(0,Vertices,Indices,Normals,{},{},{},false);
        Mesh->SetMaterial(0,Paint(Amber));
    }
}
