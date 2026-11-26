#include "RoboCellLines.h"
#include "RoboCellEnvironment.h"
#include "RoboCellSimSubsystem.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"

namespace {
// factory_layout.py: LINE_PITCH, LINE_TOP, ARM_REACH, ARM_TOP, LINES, STACKER_*, LINE_LAMPS.
constexpr float Pitch=70, Top=-45, Reach=85, BinReach=175, ArmTop=-55, Floor=-125;
constexpr float IndexTime=1.2f;                     // seconds the belt takes to index one pitch
// When the loader puts a toy down, paint lands, the end arm lifts a toy, the stacker lifts a carton.
constexpr float Placed=4.5f, Painted=3.5f, Taken=1.8f, Lifted=2.1f;
const TCHAR* Paints[]={TEXT("oxide"),TEXT("navy"),TEXT("hazard"),TEXT("lane")};
int ColourOf(int Made) { return ((Made*7)%4+4)%4; }
FVector StackSpot(const ARoboCellLines::FLineDef& L,int Cycle) {
    const int J=(Cycle%12+12)%12, Layer=J/4, Spot=J%4;
    return L.Pallet+FVector(Spot%2?21:-21,Spot/2?16:-16,L.ItemSize*(Layer+.5f));
}
}

ARoboCellLines::ARoboCellLines() {
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
    PrimaryActorTick.bCanEverTick=true;
}

TArray<ARoboCellLines::FLineDef> ARoboCellLines::Plan() {
    TArray<FLineDef> Out;
    struct FRow { const TCHAR* Name; float X0, Y; int Arms; EItem Item; TArray<FVector2D> Lamps; };
    const FRow Rows[]={
        {TEXT("East"),700,250,4,EItem::Block,{{900,140},{1350,250}}},
        {TEXT("West"),-1800,-60,3,EItem::Ball,{{-1800,-60},{-1350,-60}}}};
    for (const FRow& R:Rows) {
        FLineDef L;
        L.World=FName(*(TEXT("line_")+FString(R.Name).ToLower()));
        L.Motion=FName(*(TEXT("Line")+FString(R.Name)));
        L.First=FVector(R.X0,R.Y,Top);
        L.Item=R.Item;
        L.Slots=(R.Arms-1)*4+1;
        for (int I=0;I<R.Arms;++I) {
            FArmDef A;
            A.Slot=I*4;
            const float X=R.X0+A.Slot*Pitch;
            A.Base=FVector(X,R.Y+Reach,ArmTop);
            A.Role=I==0?ERole::Load:I==R.Arms-1?ERole::Unload:I==1?ERole::Paint:ERole::Trim;
            // In the bin's mouth (its top at the floor + 50), a little downstream so the arm always swings the same way.
            A.Bin=FVector(X+10,R.Y+BinReach,Floor+38);
            L.Arms.Add(A);
        }
        for (const FVector2D& P:R.Lamps) L.Lamps.Add(FVector(P,320));
        Out.Add(L);
    }
    // Line 3, the stacker: cartons come out of the south wall along +y to an end stop; a big arm stacks them on a pallet.
    FLineDef S;
    S.World=TEXT("line_south");
    S.Motion=TEXT("LineSouth");
    S.Along=FVector(0,1,0);
    S.Pitch=60; S.Period=8; S.ItemSize=24; S.Item=EItem::Carton;
    S.Slots=6;
    S.First=FVector(560,-1037-5*S.Pitch,Top);   // slot 5 against the end stop (the belt ends at y=-1021)
    FArmDef A;
    A.Base=FVector(700,-1060,-35);
    A.Rise=28; A.Upper=100; A.Fore=100; A.Tool=26;
    A.Role=ERole::Stack; A.Slot=5;
    S.Arms.Add(A);
    S.Pallet=FVector(700,-1210,Floor+16);
    S.Lamps={FVector(450,-1130,320),FVector(900,-1130,320)};
    Out.Add(S);
    return Out;
}

FVector ARoboCellLines::TipAt(const FLineDef& L,const FArmDef& A,float T,int Cycle,bool& bHold,float& Work) {
    struct FKey { float T; FVector P; };
    TArray<FKey> K;
    const float H=L.ItemSize;
    const FVector At=L.Slot(A.Slot), Home=At+FVector(0,0,H+35), Grip=At+FVector(0,0,H*.5f);
    const FVector BinUp=A.Bin+FVector(0,0,45);
    bHold=false; Work=0;
    switch (A.Role) {
    case ERole::Load:     // to the bin while the belt indexes, a raw toy up, back, down onto the empty slot
        K={{0,Home},{1.2f,BinUp},{1.9f,A.Bin},{2.6f,BinUp},{3.8f,Home},{Placed,Grip},{5.2f,Home},{6,Home}};
        bHold=T>=1.9f && T<Placed;
        break;
    case ERole::Paint: case ERole::Trim: {   // down over the toy, work it round, back up
        const FVector Spray=At+FVector(0,0,H+10);
        K={{0,Home},{1.4f,Home},{2.1f,Spray},{4.1f,Spray},{4.8f,Home},{6,Home}};
        if (T>=2.1f && T<4.1f) Work=(T-2.1f)/2;
        break;
    }
    case ERole::Unload:   // lift the finished toy as the belt stops, swing it to the tote, come back for the next
        K={{0,Home},{1.2f,Home},{Taken,Grip},{2.4f,Home},{3.6f,BinUp},{4.1f,A.Bin},{4.6f,BinUp},{6,Home}};
        bHold=T>=Taken && T<4.1f;
        break;
    case ERole::Stack: {  // lift the carton off the end stop, over the stack, down onto its spot
        const FVector Q=StackSpot(L,Cycle);
        const FVector Over(Q.X,Q.Y,FMath::Max(Q.Z+60,L.Pallet.Z+3*H+40));
        K={{0,Home},{1.4f,Home},{Lifted,Grip},{2.8f,Home},{4.6f,Over},{5.3f,Q},{6,Over},{8,Home}};
        bHold=T>=Lifted && T<5.3f;
        break;
    }
    }
    // Between keys the tip moves round the arm's axis (yaw, reach, height), so a swing is an arc, not a chord.
    auto Cyl=[&](const FVector& P) { const FVector D=P-A.Base; return FVector(FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)),FVector2D(D).Size(),P.Z); };
    int I=0;
    while (I+2<K.Num() && T>=K[I+1].T) ++I;
    const float S=FMath::SmoothStep(0.f,1.f,FMath::Clamp((T-K[I].T)/(K[I+1].T-K[I].T),0.f,1.f));
    const FVector C0=Cyl(K[I].P), C1=Cyl(K[I+1].P);
    const float Yaw=FMath::DegreesToRadians(C0.X+FMath::FindDeltaAngleDegrees(C0.X,C1.X)*S), R=FMath::Lerp(C0.Y,C1.Y,S);
    FVector Tip=A.Base+FVector(FMath::Cos(Yaw)*R,FMath::Sin(Yaw)*R,0);
    Tip.Z=FMath::Lerp(C0.Z,C1.Z,S);
    if (Work>0) {   // small circles over the toy
        const float Turn=Work*UE_TWO_PI*3;
        Tip+=FVector(FMath::Cos(Turn),FMath::Sin(Turn),0)*4*FMath::Sin(Work*UE_PI);
    }
    return Tip;
}

FVector ARoboCellLines::RestTip(const FLineDef& L,const FArmDef& A) {
    const FVector2D D=FVector2D(L.Slot(A.Slot)-A.Base).GetSafeNormal();
    return A.Base+FVector(D.X*38,D.Y*38,A.Rise*.6f);
}

bool ARoboCellLines::SolveArm(const FArmDef& A,const FVector& Tip,FArmPose& O) {
    O.Tip=Tip;
    O.Shoulder=A.Base+FVector(0,0,A.Rise);
    O.Wrist=Tip+FVector(0,0,A.Tool);
    const FVector D=O.Wrist-O.Shoulder;
    const FVector2D Flat(D.X,D.Y);
    const float Dh=Flat.Size(), Full=D.Size(), Span=A.Upper+A.Fore;
    O.Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
    const FVector Dir=Dh>.01f?FVector(Flat/Dh,0):FVector(1,0,0);
    const float Dist=FMath::Clamp(Full,1.f,Span-.01f);
    const float Elev=FMath::Atan2(D.Z,Dh)+
        FMath::Acos(FMath::Clamp((A.Upper*A.Upper+Dist*Dist-A.Fore*A.Fore)/(2*A.Upper*Dist),-1.f,1.f));
    O.Elbow=O.Shoulder+Dir*A.Upper*FMath::Cos(Elev)+FVector(0,0,A.Upper*FMath::Sin(Elev));
    if (Full>Span) O.Wrist=O.Elbow+(O.Wrist-O.Elbow).GetSafeNormal()*A.Fore;
    return Full<=Span;
}

UMaterialInterface* ARoboCellLines::Kit(const TCHAR* Name) {
    const FName Key(Name);
    if (auto* Found=Materials.Find(Key)) return *Found;
    const FString Path=FString::Printf(TEXT("/Game/RoboCell/Environment/Materials/MI_%s.MI_%s"),Name,Name);
    UMaterialInterface* M=LoadObject<UMaterialInterface>(nullptr,*Path);
    if (!M) UE_LOG(LogTemp,Error,TEXT("RoboCellLines: no kit material %s"),*Path);
    Materials.Add(Key,M);
    return M;
}

UStaticMeshComponent* ARoboCellLines::NewMesh(const TCHAR* Shape,const TCHAR* Material) {
    auto* C=NewObject<UStaticMeshComponent>(this);
    AddInstanceComponent(C);
    C->SetupAttachment(GetRootComponent());
    C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Shape,Shape)));
    C->SetMaterial(0,Kit(Material));
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetCanEverAffectNavigation(false);
    C->SetMobility(EComponentMobility::Movable);
    C->RegisterComponent();
    return C;
}

void ARoboCellLines::BeginPlay() {
    Super::BeginPlay();
    bForceRun=FParse::Param(FCommandLine::Get(),TEXT("LinesRun"));
    for (const FLineDef& Def:Plan()) {
        FLine& L=Lines.AddDefaulted_GetRef();
        L.Def=Def;
        Build(L);
    }
}

void ARoboCellLines::Build(FLine& L) {
    const TCHAR* Body=L.Def.Item==EItem::Ball?TEXT("Sphere"):TEXT("Cube");
    for (const FArmDef& A:L.Def.Arms) {
        FArmParts& P=L.Arms.AddDefaulted_GetRef();
        const bool Jaws=A.Role==ERole::Load || A.Role==ERole::Unload || A.Role==ERole::Stack;
        // Turret, shoulder, upper arm, elbow, forearm, wrist, the tool's head.
        struct FPart { const TCHAR* Shape; const TCHAR* Mat; };
        static const FPart Parts[]={{TEXT("Cylinder"),TEXT("amber")},{TEXT("Sphere"),TEXT("graphite")},{TEXT("Cube"),TEXT("amber")},
            {TEXT("Sphere"),TEXT("graphite")},{TEXT("Cube"),TEXT("amber")},{TEXT("Sphere"),TEXT("graphite")},{TEXT("Cube"),TEXT("steel")}};
        for (const FPart& Part:Parts) P.Mesh.Add(NewMesh(Part.Shape,Part.Mat));
        if (Jaws) for (int J=0;J<2;++J) P.Mesh.Add(NewMesh(TEXT("Cube"),TEXT("graphite")));
        else {
            P.Mesh.Add(NewMesh(TEXT("Cylinder"),TEXT("graphite")));
            P.Mesh.Add(NewMesh(TEXT("Sphere"),A.Role==ERole::Paint?TEXT("caution"):TEXT("lamp")));
        }
        if (Jaws) {
            P.Held=NewMesh(Body,TEXT("wood"));
            P.Held->SetVisibility(false);
        }
    }
    const int Pool=L.Def.Slots+1;
    for (int I=0;I<Pool;++I) {
        L.Items.Add(NewMesh(Body,TEXT("wood")));
        if (L.Def.Item==EItem::Block) L.Tops.Add(NewMesh(TEXT("Cube"),TEXT("ivory")));
    }
    if (L.Def.Item==EItem::Carton) for (int I=0;I<12;++I) L.Stack.Add(NewMesh(TEXT("Cube"),TEXT("carton")));
    for (UStaticMeshComponent* M:L.Items) M->SetVisibility(false);
    for (UStaticMeshComponent* M:L.Tops) M->SetVisibility(false);
    for (UStaticMeshComponent* M:L.Stack) M->SetVisibility(false);
    for (const FVector& At:L.Def.Lamps) {
        auto* Light=NewObject<UPointLightComponent>(this);
        AddInstanceComponent(Light);
        Light->SetupAttachment(GetRootComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensityUnits(ELightUnits::Candelas);
        Light->SetIntensity(16);
        Light->SetAttenuationRadius(750);
        Light->SetLightColor(FLinearColor(FColor(255,214,160)));
        Light->SetCastShadows(false);
        Light->RegisterComponent();
        Light->SetWorldLocation(At);
        Light->SetVisibility(false);
        L.Lights.Add(Light);
    }
}

void ARoboCellLines::PoseArm(FLine& L,int Index,const FVector& Tip,bool bHold,float Work,const UMaterialInterface* HeldLook) {
    const FArmDef& A=L.Def.Arms[Index];
    FArmParts& P=L.Arms[Index];
    FArmPose O;
    SolveArm(A,Tip,O);
    if (FVector2D(O.Wrist-O.Shoulder).Size()>.5f) P.Yaw=O.Yaw;
    const float K=A.Upper/62;   // the stacker is built bigger
    const FRotator Turn(0,P.Yaw,0);
    auto Place=[](UStaticMeshComponent* C,const FVector& At,const FRotator& R,const FVector& Size) {
        C->SetWorldLocationAndRotation(At,R);
        C->SetWorldScale3D(Size/100);
    };
    auto Link=[&](UStaticMeshComponent* C,const FVector& From,const FVector& To,float W) {
        const FVector D=To-From;
        Place(C,(From+To)*.5f,D.Rotation(),FVector(D.Size(),W,W));
    };
    Place(P.Mesh[0],A.Base+FVector(0,0,8*K),Turn,FVector(34,34,16)*K);   // the turret
    Place(P.Mesh[1],O.Shoulder,Turn,FVector(26*K));
    Link(P.Mesh[2],O.Shoulder,O.Elbow,16*K);
    Place(P.Mesh[3],O.Elbow,Turn,FVector(22*K));
    Link(P.Mesh[4],O.Elbow,O.Wrist,13*K);
    Place(P.Mesh[5],O.Wrist,Turn,FVector(16*K));
    Place(P.Mesh[6],O.Wrist-FVector(0,0,6*K),Turn,FVector(12,18,10)*K);   // the tool's head under the wrist
    const FVector Side=Turn.RotateVector(FVector(0,1,0));
    if (P.Held) {
        // Two jaws hang from the head to the tip; they close on a toy.
        const float Width=L.Def.Item==EItem::Carton?40:L.Def.ItemSize;
        const float Open=(bHold?Width+1.5f:Width+12)*.5f;
        const FVector Jaw=(O.Wrist+O.Tip)*.5f-FVector(0,0,2*K);
        for (int J=0;J<2;++J) Place(P.Mesh[7+J],Jaw+Side*(J?Open:-Open),Turn,FVector(3*K,3*K,FVector::Dist(O.Wrist,O.Tip)-6*K));
        P.Held->SetVisibility(bHold);
        if (bHold) {
            P.Held->SetWorldLocationAndRotation(O.Tip,FRotator::ZeroRotator);
            P.Held->SetWorldScale3D((L.Def.Item==EItem::Carton?FVector(40,30,24):FVector(L.Def.ItemSize))/100);
            if (P.Held->GetMaterial(0)!=HeldLook) P.Held->SetMaterial(0,const_cast<UMaterialInterface*>(HeldLook));
        }
    } else {
        // A nozzle with a tip that glows while it works.
        Place(P.Mesh[7],(O.Wrist+O.Tip)*.5f,Turn,FVector(6,6,FVector::Dist(O.Wrist,O.Tip)-4));
        Place(P.Mesh[8],O.Tip,Turn,FVector(5));
        P.Mesh[8]->SetVisibility(Work>0);
    }
}

void ARoboCellLines::DrawItems(FLine& L,float T,int C) {
    const FLineDef& D=L.Def;
    const bool Moving=T<IndexTime;
    const float U=Moving?FMath::SmoothStep(0.f,1.f,T/IndexTime):0;
    int Used=0, Tops=0;
    auto Show=[&](const FVector& At,UMaterialInterface* Look,bool bTop) {
        if (!L.Items.IsValidIndex(Used)) return;
        UStaticMeshComponent* M=L.Items[Used++];
        const FVector Size=D.Item==EItem::Carton?FVector(40,30,24):FVector(D.ItemSize);
        M->SetWorldLocationAndRotation(At+FVector(0,0,Size.Z*.5f),FRotator::ZeroRotator);
        M->SetWorldScale3D(Size/100);
        if (M->GetMaterial(0)!=Look) M->SetMaterial(0,Look);
        M->SetVisibility(true);
        if (bTop && L.Tops.IsValidIndex(Tops)) {
            UStaticMeshComponent* Tile=L.Tops[Tops++];
            Tile->SetWorldLocationAndRotation(At+FVector(0,0,Size.Z+.6f),FRotator::ZeroRotator);
            Tile->SetWorldScale3D(FVector(.14f,.14f,.012f));
            Tile->SetVisibility(true);
        }
    };
    if (D.Item==EItem::Carton) {
        const int Last=D.Slots-1;
        for (int K=0;K<=Last;++K) {
            if (!Moving && K==Last && T>=Lifted) continue;   // in the stacker's jaws
            if (Moving && K==0 && U<=0) continue;           // still behind the strip curtain
            Show(D.Slot(Moving?K-1+U:K),Kit((C-K)%2?TEXT("kraft"):TEXT("carton")),false);
        }
        const int Done=(C%12+12)%12+(T>=5.3f?1:0);
        for (int J=0;J<L.Stack.Num();++J) {
            L.Stack[J]->SetVisibility(J<Done);
            if (J>=Done) continue;
            const int Cycle=C-(C%12+12)%12+J;   // the cycle that put it there; it came off the belt's last slot
            L.Stack[J]->SetWorldLocationAndRotation(StackSpot(D,Cycle),FRotator::ZeroRotator);
            L.Stack[J]->SetWorldScale3D(FVector(40,30,24)/100);
            UMaterialInterface* Look=Kit((Cycle-Last)%2?TEXT("kraft"):TEXT("carton"));
            if (L.Stack[J]->GetMaterial(0)!=Look) L.Stack[J]->SetMaterial(0,Look);
        }
    } else {
        int PaintAt=-1, TrimAt=-1;
        for (const FArmDef& A:D.Arms) {
            if (A.Role==ERole::Paint) PaintAt=A.Slot;
            if (A.Role==ERole::Trim) TrimAt=A.Slot;
        }
        // A toy made in cycle M is put down at slot 0 that cycle and moves a slot each cycle after.
        auto Done=[&](int Slot,int At,bool bAfter) { return At>=0 && (Slot>At || (Slot==At && bAfter)); };
        const int Last=D.Slots-1;
        for (int K=0;K<=Last;++K) {
            int Slot=K;
            float Where=K;
            bool After=T>=Painted;
            if (Moving) {
                if (K==0) continue;
                Slot=K-1; Where=K-1+U; After=true;
            } else if ((K==0 && T<Placed) || (K==Last && T>=Taken)) continue;
            const int Made=C-K;
            Show(D.Slot(Where),Done(Slot,PaintAt,After)?Kit(Paints[ColourOf(Made)]):Kit(TEXT("wood")),Done(Slot,TrimAt,After));
        }
    }
    for (int I=Used;I<L.Items.Num();++I) L.Items[I]->SetVisibility(false);
    for (int I=Tops;I<L.Tops.Num();++I) L.Tops[I]->SetVisibility(false);
}

void ARoboCellLines::Tick(float Dt) {
    Super::Tick(Dt);
    auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    if (!Sim) return;
    const auto& W=Sim->State().workshop;
    if (!W.enabled) return;
    const bool Shift=W.cycle.phase==RoboCell::DayPhase::Shift;
    for (FLine& L:Lines) {
        const bool Awake=bForceRun || RoboCell::storyWorld(W,TCHAR_TO_UTF8(*L.Def.World.ToString()));
        if (L.Wake<0) { L.Wake=Awake?1:0; L.LitFor=Awake?10:0; }   // the first look: as Core has it
        if (Awake) { L.Wake=FMath::Min(1.f,L.Wake+Dt/2); L.LitFor+=Dt; }
        else { L.Wake=0; L.LitFor=0; }
        const bool Run=Awake && (Shift || bForceRun) && L.Wake>=1;
        // Running, the cycle repeats; stopped, it finishes the cycle it is in, so the arms rest at home.
        if (Run || L.Seconds>0) {
            L.Seconds+=Dt;
            if (L.Seconds>=L.Def.Period) {
                L.Seconds=Run?FMath::Fmod(L.Seconds,L.Def.Period):0;
                ++L.Cycle;
            }
        }
        L.bAwake=Awake; L.bRunning=Run;
        // The lamps catch with a stutter, like old tubes.
        const float F=L.LitFor;
        const bool Lit=Awake && !(F<.08f || (F>.16f && F<.3f) || (F>.36f && F<.5f));
        for (UPointLightComponent* Light:L.Lights) Light->SetVisibility(Lit);
        for (TActorIterator<ARoboCellEnvironment> It(GetWorld());It;++It) {
            It->HoldMotion(FName(*(L.Def.Motion.ToString()+TEXT("Lit"))),0,Lit);
            It->HoldMotion(FName(*(L.Def.Motion.ToString()+TEXT("GoLit"))),0,Run);
            It->HoldMotion(FName(*(L.Def.Motion.ToString()+TEXT("IdleLit"))),0,Awake && !Run);
        }
        const int Last=L.Def.Slots-1;
        for (int I=0;I<L.Def.Arms.Num();++I) {
            const FArmDef& A=L.Def.Arms[I];
            bool Hold=false;
            float Work=0;
            FVector Tip=TipAt(L.Def,A,L.Seconds,L.Cycle,Hold,Work);
            if (L.Wake<1) {   // folded while it sleeps; it unfolds to its home pose as it wakes
                Tip=FMath::Lerp(RestTip(L.Def,A),Tip,FMath::SmoothStep(0.f,1.f,L.Wake));
                Hold=false; Work=0;
            }
            UMaterialInterface* Look=Kit(TEXT("wood"));
            if (A.Role==ERole::Unload) Look=Kit(Paints[ColourOf(L.Cycle-Last)]);
            if (A.Role==ERole::Stack) Look=Kit((L.Cycle-Last)%2?TEXT("kraft"):TEXT("carton"));
            PoseArm(L,I,Tip,Hold,Work,Look);
        }
        DrawItems(L,L.Seconds,L.Cycle);
    }
    PeakRunning=FMath::Max(PeakRunning,RunningCount());
}

int ARoboCellLines::AwakeCount() const { int N=0; for (const FLine& L:Lines) N+=L.bAwake; return N; }
int ARoboCellLines::RunningCount() const { int N=0; for (const FLine& L:Lines) N+=L.bRunning; return N; }
int ARoboCellLines::ArmCount() const { int N=0; for (const FLine& L:Lines) N+=L.Arms.Num(); return N; }
int ARoboCellLines::LitLamps() const {
    int N=0;
    for (const FLine& L:Lines) for (const UPointLightComponent* Light:L.Lights) N+=Light->IsVisible();
    return N;
}
