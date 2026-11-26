#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCellLines.h"

// Play-test 5, stage 4: the hall's arm lines (ARoboCellLines). Every arm reaches every point of its cycle, moves
// smoothly and returns to where it started, never pushes its jaws into the belt, keeps clear of its neighbours, puts
// toys down and picks them up where the belt has them, and the stacker's twelve cartons sit on its pallet.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoboCellArmLines,"RoboCell.Sim.ArmLines",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRoboCellArmLines::RunTest(const FString&) {
    using L=ARoboCellLines;
    const TArray<L::FLineDef> Plan=L::Plan();
    int Arms=0;
    for (const L::FLineDef& D:Plan) Arms+=D.Arms.Num();
    TestEqual(TEXT("Three lines: the east and west lines and the stacker"),Plan.Num(),3);
    TestEqual(TEXT("Eight arms"),Arms,8);
    for (const L::FLineDef& D:Plan) {
        const FString Name=D.World.ToString();
        float Unreached=0, Jump=0, Wrap=0, Dip=1e9, Apart=1e9;
        for (int Cycle=0;Cycle<(D.Item==L::EItem::Carton?13:2);++Cycle) {
            TArray<FVector> Last;
            for (float T=0;T<=D.Period;T+=1/120.f) {
                TArray<L::FArmPose> Poses;
                for (int I=0;I<D.Arms.Num();++I) {
                    const L::FArmDef& A=D.Arms[I];
                    bool Hold; float Work;
                    const FVector Tip=L::TipAt(D,A,T,Cycle,Hold,Work);
                    L::FArmPose P;
                    if (!L::SolveArm(A,Tip,P)) Unreached=FMath::Max(Unreached,float(FVector::Dist(P.Wrist-FVector(0,0,A.Tool),Tip)));
                    Poses.Add(P);
                    if (Last.IsValidIndex(I)) Jump=FMath::Max(Jump,float(FVector::Dist(Last[I],Tip)));
                    if (Last.Num()<=I) Last.Add(Tip); else Last[I]=Tip;
                    // Over the belt, the tip stays at or above a toy's middle (where the jaws close on it).
                    const FVector Off=Tip-D.Slot(0);
                    const float Across=FMath::Abs(FVector::DotProduct(Off,FVector(-D.Along.Y,D.Along.X,0)));
                    if (Across<25) Dip=FMath::Min(Dip,float(Tip.Z-(D.First.Z+D.ItemSize*.5f)));
                }
                for (int I=0;I+1<Poses.Num();++I)
                    for (const FVector& A:{Poses[I].Elbow,Poses[I].Wrist,Poses[I].Tip})
                        for (const FVector& B:{Poses[I+1].Elbow,Poses[I+1].Wrist,Poses[I+1].Tip})
                            Apart=FMath::Min(Apart,float(FVector::Dist(A,B)));
            }
            for (const L::FArmDef& A:D.Arms) {
                bool Hold; float Work;
                Wrap=FMath::Max(Wrap,float(FVector::Dist(L::TipAt(D,A,D.Period-1e-4f,Cycle,Hold,Work),L::TipAt(D,A,0,Cycle+1,Hold,Work))));
            }
        }
        TestTrue(FString::Printf(TEXT("%s: every arm reaches its whole cycle (%.1f cm short at worst)"),*Name,Unreached),Unreached==0);
        TestTrue(FString::Printf(TEXT("%s: no jumps (%.1f cm in 1/120 s at most)"),*Name,Jump),Jump<4);
        TestTrue(FString::Printf(TEXT("%s: each cycle ends where the next begins (%.2f cm)"),*Name,Wrap),Wrap<.5f);
        TestTrue(FString::Printf(TEXT("%s: the jaws never go into a toy or the belt (%.1f cm above the toys' middle at lowest)"),*Name,Dip),Dip>-.5f);
        if (D.Arms.Num()>1) TestTrue(FString::Printf(TEXT("%s: neighbouring arms keep %.0f cm apart"),*Name,Apart),Apart>40);
        for (const L::FArmDef& A:D.Arms) {
            L::FArmPose Rest;
            TestTrue(Name+TEXT(": the folded pose is in reach"),L::SolveArm(A,L::RestTip(D,A),Rest));
            bool Hold; float Work;
            const FVector Middle=FVector(0,0,D.ItemSize*.5f);
            if (A.Role==L::ERole::Load)
                TestTrue(Name+TEXT(": the loader puts its toy down on slot 0"),
                    FVector::Dist(L::TipAt(D,A,4.5f,0,Hold,Work),D.Slot(0)+Middle)<.5f && !Hold);
            if (A.Role==L::ERole::Unload || A.Role==L::ERole::Stack) {
                float Lift=-1;   // the moment its jaws close
                for (float T=0;T<D.Period && Lift<0;T+=1/120.f) { L::TipAt(D,A,T,0,Hold,Work); if (Hold) Lift=T; }
                TestTrue(Name+TEXT(": the last arm lifts its toy off the last slot, once the belt has stopped"),Lift>=1.2f &&
                    FVector::Dist(L::TipAt(D,A,Lift,0,Hold,Work),D.Slot(D.Slots-1)+Middle)<1.f);
            }
        }
        if (D.Item==L::EItem::Carton) {
            const L::FArmDef& A=D.Arms[0];
            TSet<FIntVector> Spots;
            bool OnPallet=true;
            for (int Cycle=0;Cycle<12;++Cycle) {
                bool Hold; float Work;
                const FVector Q=L::TipAt(D,A,5.3f,Cycle,Hold,Work);
                Spots.Add(FIntVector(FMath::RoundToInt(Q.X),FMath::RoundToInt(Q.Y),FMath::RoundToInt(Q.Z)));
                OnPallet&=FMath::Abs(Q.X-D.Pallet.X)+20<=56 && FMath::Abs(Q.Y-D.Pallet.Y)+15<=48 && Q.Z>D.Pallet.Z;
            }
            TestTrue(TEXT("The stacker puts twelve cartons in twelve places on its pallet"),Spots.Num()==12 && OnPallet);
        }
    }
    return !HasAnyErrors();
}
#endif
