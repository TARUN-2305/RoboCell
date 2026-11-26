#include "RoboCellKeeper.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimInstance.h"
#include "Components/PointLightComponent.h"

ARoboCellKeeper::ARoboCellKeeper() {
    // The template character's proportions: a 42 cm radius, 1.92 m capsule around a 1.8 m mannequin.
    GetCapsuleComponent()->InitCapsuleSize(38.f,96.f);
    bUseControllerRotationPitch=bUseControllerRotationYaw=bUseControllerRotationRoll=false;
    auto* Move=GetCharacterMovement();
    Move->bOrientRotationToMovement=true;
    Move->RotationRate=FRotator(0,540,0);
    Move->JumpZVelocity=420;
    Move->AirControl=.3f;
    Move->MaxWalkSpeed=WalkSpeed;
    Move->MinAnalogWalkSpeed=20;
    Move->BrakingDecelerationWalking=1800;
    Move->MaxStepHeight=30;   // the 18 cm stairs and the door step
    Move->SetWalkableFloorAngle(46);
    Boom=CreateDefaultSubobject<USpringArmComponent>(TEXT("Boom"));
    Boom->SetupAttachment(GetRootComponent());
    Boom->TargetArmLength=BoomLength;
    Boom->SocketOffset=FVector(0,0,55);
    Boom->bUsePawnControlRotation=true;
    Boom->bDoCollisionTest=true;          // the camera slides in instead of looking through walls and racks
    Boom->ProbeSize=14;
    Boom->bEnableCameraLag=true;
    Boom->CameraLagSpeed=12;
    Eye=CreateDefaultSubobject<UCameraComponent>(TEXT("Eye"));
    Eye->SetupAttachment(Boom,USpringArmComponent::SocketName);
    Eye->bUsePawnControlRotation=false;
    Eye->SetFieldOfView(75);
    Lantern=CreateDefaultSubobject<UPointLightComponent>(TEXT("Lantern"));
    Lantern->SetupAttachment(GetRootComponent());
    Lantern->SetRelativeLocation(FVector(-45,30,150));   // above and behind the right shoulder: no glare on the body
    Lantern->SetIntensityUnits(ELightUnits::Candelas);
    Lantern->SetAttenuationRadius(750);
    Lantern->SetSourceRadius(6);
    Lantern->SetLightColor(FLinearColor(FColor(255,212,158)));
    Lantern->SetCastShadows(false);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-96),FRotator(0,-90,0));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    AutoPossessPlayer=EAutoReceiveInput::Disabled;
}

void ARoboCellKeeper::BeginPlay() {
    Super::BeginPlay();
    GetCharacterMovement()->MaxWalkSpeed=WalkSpeed;
    Boom->TargetArmLength=BoomLength;
    Lantern->SetIntensity(LanternCandelas);
    const bool Quinn=Body.Equals(TEXT("Quinn"),ESearchCase::IgnoreCase);
    const FString MeshPath=Quinn?TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"):
        TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple");
    USkeletalMesh* Model=LoadObject<USkeletalMesh>(nullptr,*MeshPath);
    UClass* Anim=LoadClass<UAnimInstance>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C"));
    bBody=Model && Anim;
    if (!bBody) {
        UE_LOG(LogTemp,Error,TEXT("Keeper body missing (run Tools/characters.ps1): mesh=%d anim=%d"),Model!=nullptr,Anim!=nullptr);
        return;
    }
    GetMesh()->SetSkeletalMesh(Model);
    GetMesh()->SetAnimInstanceClass(Anim);
    for (int Slot=0;Slot<GetMesh()->GetNumMaterials();++Slot)
        if (UMaterialInstanceDynamic* Paint=GetMesh()->CreateAndSetMaterialInstanceDynamic(Slot))
            Paint->SetVectorParameterValue(TEXT("Paint Tint"),FLinearColor(Overalls));
}

void ARoboCellKeeper::SetLantern(bool bOn) {
    Lantern->SetVisibility(bOn && LanternCandelas>0);
}

void ARoboCellKeeper::SetRunning(bool bRun) {
    GetCharacterMovement()->MaxWalkSpeed=bRun?RunSpeed:WalkSpeed;
}

void ARoboCellKeeper::StandAt(const FVector& At,float Yaw) {
    GetCharacterMovement()->StopMovementImmediately();
    SetActorLocationAndRotation(At+FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+1),FRotator(0,Yaw,0),
        false,nullptr,ETeleportType::TeleportPhysics);
}

FVector ARoboCellKeeper::Feet() const {
    return GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}
