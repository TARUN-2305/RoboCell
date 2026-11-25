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
            auto& Mover=Movers.FindOrAdd(Batch.Motion);
            if (!Mover) {
                Mover=NewObject<USceneComponent>(this);
                AddInstanceComponent(Mover);
                Mover->SetupAttachment(Parent);
                Mover->RegisterComponent();
            }
            Parent=Mover;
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
        if (const auto* Hold=Holds.Find(Entry.Key)) {
            Entry.Value->SetRelativeLocationAndRotation(Motion->Pivot+Motion->Travel*Hold->Key,FRotator::ZeroRotator);
            if (Entry.Value->IsVisible()!=Hold->Value) Entry.Value->SetVisibility(Hold->Value,true);
            continue;
        }
        FVector Position=Motion->Pivot+Motion->Travel*FMath::Sin(Seconds*Motion->Frequency);
        float Yaw=Seconds*Motion->YawRate;
        if (Entry.Key.ToString().StartsWith(TEXT("Arm"))) Yaw=27*FMath::Sin(Seconds*Motion->Frequency);
        if (Entry.Key=="Rain") Position.Z-=FMath::Fmod(Seconds*550.f,120.f);
        Entry.Value->SetRelativeLocationAndRotation(Position,FRotator(0,Yaw,0));
    }
}

void ARoboCellEnvironment::HoldMotion(FName Motion,float Phase,bool bVisible) {
    if (Movers.Contains(Motion)) Holds.Add(Motion,TPair<float,bool>(Phase,bVisible));
}
