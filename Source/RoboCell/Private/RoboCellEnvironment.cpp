#include "RoboCellEnvironment.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/BoxComponent.h"

UStaticMesh* UPropSwapTable::Resolve(const FFactoryBatch& Batch) const {
    const auto* Replacement=Meshes.Find(Batch.PropId);
    return Replacement && *Replacement ? Replacement->Get() : Batch.Mesh.Get();
}

FTransform UPropSwapTable::Fit(const UStaticMesh* Kit,const UStaticMesh* Replacement) {
    if (!Kit || !Replacement || Kit==Replacement) return FTransform::Identity;
    const FBox Target=Kit->GetBoundingBox(), Source=Replacement->GetBoundingBox();
    const FVector Size=Source.GetSize();
    // A flat replacement (zero thickness on an axis) keeps unit scale on that axis.
    const FVector Scale(Size.X>UE_KINDA_SMALL_NUMBER ? Target.GetSize().X/Size.X : 1,
                        Size.Y>UE_KINDA_SMALL_NUMBER ? Target.GetSize().Y/Size.Y : 1,
                        Size.Z>UE_KINDA_SMALL_NUMBER ? Target.GetSize().Z/Size.Z : 1);
    return FTransform(FQuat::Identity,Target.GetCenter()-Source.GetCenter()*Scale,Scale);
}

ARoboCellEnvironment::ARoboCellEnvironment() {
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("FactoryOrigin")));
    PrimaryActorTick.bCanEverTick=true;
}

void ARoboCellEnvironment::BeginPlay() {
    Super::BeginPlay();
    if (!Layout) { UE_LOG(LogTemp,Error,TEXT("Factory actor needs a layout asset")); return; }
    FString ThemeName=TEXT("Day");
    FParse::Value(FCommandLine::Get(),TEXT("Theme="),ThemeName);
    const auto* Theme=Layout->Themes.Find(FName(*ThemeName));
    for (const auto& Batch:Layout->Batches) {
        if (Batch.Motion=="Rain" && (!Theme || !*Theme || !(*Theme)->Rain)) continue;
        if (Layout->Swaps && Layout->Swaps->Hidden.Contains(Batch.PropId)) continue;
        auto* Mesh=Layout->Swaps ? Layout->Swaps->Resolve(Batch) : Batch.Mesh.Get();
        if (!Mesh || !Batch.Material || Batch.Instances.IsEmpty()) {
            UE_LOG(LogTemp,Error,TEXT("Invalid factory batch %s"),*Batch.PropId.ToString());
            continue;
        }
        USceneComponent* Parent=GetRootComponent();
        if (!Batch.Motion.IsNone()) {
            Parent=MoverFor(Batch.Motion);
            if (Batch.Motion.ToString().EndsWith(TEXT("Lit")) && !Holds.Contains(Batch.Motion)) Holds.Add(Batch.Motion,FHold{0,false});
        }
        auto* Group=NewObject<UInstancedStaticMeshComponent>(this);
        AddInstanceComponent(Group);
        Group->SetupAttachment(Parent);
        Group->SetStaticMesh(Mesh);
        // A Tier B replacement keeps its own materials and is fitted into the kit shape's box.
        const bool Swapped=Mesh!=Batch.Mesh.Get();
        if (!Swapped) Group->SetMaterial(0,Batch.Material);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->RegisterComponent();
        TArray<FTransform> Instances=Batch.Instances;
        if (Swapped) {
            const FTransform Local=UPropSwapTable::Fit(Batch.Mesh,Mesh);
            for (FTransform& Pose:Instances) Pose=Local*Pose;
        }
        Group->AddInstances(Instances,false,false,false);
        InstanceCount+=Batch.Instances.Num();
    }
    for (const auto& Hold:Holds)   // the lamps start dark, with every batch under them
        if (const auto* Mover=Movers.Find(Hold.Key)) (*Mover)->SetVisibility(Hold.Value.bVisible,true);
    Tags.AddUnique(TEXT("RoboCell.Obstacle"));
    for (const auto& Box:Layout->Obstacles) {
        auto* Shape=NewObject<UBoxComponent>(this);
        AddInstanceComponent(Shape);
        Shape->SetupAttachment(GetRootComponent());
        Shape->SetBoxExtent(Box.GetExtent());
        Shape->SetRelativeLocation(Box.GetCenter());
        Shape->SetCollisionProfileName(TEXT("BlockAll"));
        Shape->RegisterComponent();
    }
    for (const auto& Sign:Layout->Signs) {
        auto* Label=NewObject<UTextRenderComponent>(this);
        AddInstanceComponent(Label);
        Label->SetupAttachment(GetRootComponent());
        Label->SetRelativeTransform(Sign.Pose);
        Label->SetHorizontalAlignment(EHTA_Center);
        Label->SetText(FText::FromString(Sign.Caption));
        Label->SetWorldSize(Sign.LetterHeight);
        Label->SetTextRenderColor(FColor(245,241,221));
        Label->RegisterComponent();
    }
    UE_LOG(LogTemp,Display,TEXT("ROBOCELL_FACTORY instances=%d batches=%d signs=%d obstacles=%d cameras=%d"),
        InstanceCount,Layout->Batches.Num(),Layout->Signs.Num(),Layout->Obstacles.Num(),Layout->Cameras.Num());
}

void ARoboCellEnvironment::Tick(float Dt) {
    Super::Tick(Dt);
    Seconds+=Dt;
    for (const auto& Entry:Movers) {
        const auto* Motion=Layout->Motions.Find(Entry.Key);
        if (!Motion) continue;
        if (const FHold* Hold=Holds.Find(Entry.Key)) {
            Entry.Value->SetRelativeLocationAndRotation(Motion->Pivot+Motion->Travel*Hold->Phase+Hold->Offset,Hold->Turn);
            if (Entry.Value->IsVisible()!=Hold->bVisible) Entry.Value->SetVisibility(Hold->bVisible,true);
            continue;
        }
        FVector Position=Motion->Pivot+Motion->Travel*FMath::Sin(Seconds*Motion->Frequency);
        float Yaw=Seconds*Motion->YawRate;
        if (Entry.Key.ToString().StartsWith(TEXT("Arm"))) Yaw=27*FMath::Sin(Seconds*Motion->Frequency);
        if (Entry.Key=="Rain") Position.Z-=FMath::Fmod(Seconds*550.f,120.f);
        Entry.Value->SetRelativeLocationAndRotation(Position,FRotator(0,Yaw,0));
    }
}

int ARoboCellEnvironment::AddWalkSolids(AActor* Into) {
    if (!Layout || !Into) return 0;
    constexpr double Floor=-125, Reach=Floor+240;   // a 1.9 m keeper's head, plus a jump
    int Added=0;
    for (const auto& Batch:Layout->Batches) {
        // The dock door's panels, the lorry and the gate are solid and move with their movers (play-test 5, stage 3).
        const bool Door=Batch.Motion==TEXT("DockDoor") || Batch.Motion==TEXT("DockDoorLow") || Batch.Motion==TEXT("Truck") ||
            Batch.Motion==TEXT("Gate");
        if ((!Batch.Motion.IsNone() && !Door) || !Batch.Mesh || Batch.Instances.IsEmpty()) continue;
        if (Layout->Swaps && Layout->Swaps->Hidden.Contains(Batch.PropId)) continue;
        if (Batch.PropId.ToString().StartsWith(TEXT("out_"))) continue;   // the countryside is beyond the fence
        TArray<FTransform> Solid;
        for (const FTransform& Pose:Batch.Instances) {
            const FBox Box=Batch.Mesh->GetBoundingBox().TransformBy(Pose);
            // Floor paint and tape are walked over; anything above head height is never touched.
            if (Box.GetSize().Z<2.5 || (Box.Min.Z+GetActorLocation().Z>Reach && !Door)) continue;
            Solid.Add(Pose);
        }
        if (Solid.IsEmpty()) continue;
        auto* Group=NewObject<UInstancedStaticMeshComponent>(Into);
        Into->AddInstanceComponent(Group);
        // A component cannot be set up under another actor's component before it registers (it stays where it is, at
        // the origin: harmless for props authored in world space, wrong for the lorry, whose parts are local to its
        // centre). Register it on the solids actor first, then attach it to the mover it rides on.
        // The keeper can spawn before this environment's BeginPlay, so a mover is made here if it is not there yet.
        USceneComponent* Parent=Door?MoverFor(Batch.Motion):GetRootComponent();
        if (!Into->GetRootComponent()) {
            auto* Root=NewObject<USceneComponent>(Into);
            Into->SetRootComponent(Root);
            Root->RegisterComponent();
        }
        Group->SetupAttachment(Into->GetRootComponent());
        Group->SetStaticMesh(Batch.Mesh);
        Group->SetCanEverAffectNavigation(false);
        Group->SetCollisionProfileName(TEXT("BlockAll"));
        Group->SetHiddenInGame(true);
        Group->SetCastShadow(false);
        Group->RegisterComponent();
        Group->AddInstances(Solid,false,false,false);
        Group->AttachToComponent(Parent,FAttachmentTransformRules::KeepRelativeTransform);
        Added+=Solid.Num();
    }
    return Added;
}

USceneComponent* ARoboCellEnvironment::MoverFor(FName Motion) {
    auto& Mover=Movers.FindOrAdd(Motion);
    if (!Mover) {
        Mover=NewObject<USceneComponent>(this);
        AddInstanceComponent(Mover);
        Mover->SetupAttachment(GetRootComponent());
        Mover->RegisterComponent();
        // Placed where it rests until Tick takes over.
        if (const auto* Rest=Layout?Layout->Motions.Find(Motion):nullptr) Mover->SetRelativeLocation(Rest->Pivot);
    }
    return Mover;
}

void ARoboCellEnvironment::HoldMotion(FName Motion,float Phase,bool bVisible,const FRotator& Turn,const FVector& Offset) {
    if (Movers.Contains(Motion)) Holds.Add(Motion,FHold{Phase,bVisible,Turn,Offset});
}
