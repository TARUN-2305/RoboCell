#include "RoboCellArm.h"
#include "RoboCellSimSubsystem.h"
#include "ProceduralMeshComponent.h"

void ARoboCellPart::SyncPhysical(const RoboCell::App& state, float dt) {
    const auto& part=state.parts[Index];
    if (Kind>=0) { SetActorLocation(CellPosition(part.pos)); return; }   // toys: Core-driven, yaw set by the arm
    auto* sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    if (state.physicalDrops && part.state==RoboCell::PART_FALLING) {
        if (!Falling) {
            Surface->SetWorldLocation(CellPosition(part.pos));
            Surface->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Surface->SetMassOverrideInKg(NAME_None,part.massKg);
            Surface->SetUseCCD(true);
            Surface->SetSimulatePhysics(true);
            Falling=Surface->IsSimulatingPhysics();
            StillTime=0;
        }
        const auto pos=CorePosition(Surface->GetComponentLocation());
        if (Surface->GetPhysicsLinearVelocity().SizeSquared()<4 &&
            Surface->GetPhysicsAngularVelocityInDegrees().SizeSquared()<9) StillTime+=dt;
        else StillTime=0;
        sim->ObserveDrop(Index,pos,Falling && StillTime>=.15f);
        return;
    }
    if (Falling) {
        const FRotator orientation=Surface->GetComponentRotation();
        Surface->SetSimulatePhysics(false);
        Surface->AttachToComponent(GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);
        Surface->SetRelativeLocation(FVector::ZeroVector);
        Surface->SetWorldRotation(orientation);
        Falling=false;
    }
    const auto collision=state.physicalDrops && part.state==RoboCell::PART_BIN ?
        ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::QueryOnly;
    if (Surface->GetCollisionEnabled()!=collision) Surface->SetCollisionEnabled(collision);
    SetActorLocation(CellPosition(part.pos));
    if (state.physicalDrops && part.state==RoboCell::PART_HELD && state.fsm.bin>=0) {
        const auto target=CellPosition(state.bins[state.fsm.bin].pos-part.pos);
        const auto yaw=FRotator(0,target.Rotation().Yaw,0);
        Surface->SetWorldRotation(FMath::RInterpConstantTo(Surface->GetComponentRotation(),yaw,dt,120));
    } else if (part.state!=RoboCell::PART_BIN) Surface->SetRelativeRotation(FRotator::ZeroRotator);
}
