#include "RoboCellSimSubsystem.h"
#include <algorithm>

void URoboCellSimSubsystem::Initialize(FSubsystemCollectionBase& Collection) {
    Super::Initialize(Collection);
    RoboCell::resetWorld(WorldState);
}
TStatId URoboCellSimSubsystem::GetStatId() const {
    RETURN_QUICK_DECLARE_CYCLE_STAT(URoboCellSimSubsystem,STATGROUP_Tickables);
}
void URoboCellSimSubsystem::Tick(float Dt) {
    if (FrozenForCapture || !GetWorld()->IsGameWorld()) return;
    Remainder+=Dt;
    const int Steps=int(Remainder*60);
    Remainder-=Steps/60.0;
    Advance(Steps);
}
void URoboCellSimSubsystem::Advance(int Steps) {
    for (int I=0; I<Steps; ++I) {
        for (const auto& Cmd:Commands) Apply(Cmd);
        Commands.Reset();
        RoboCell::updateSimulation(WorldState,1.f/60);
    }
}
void URoboCellSimSubsystem::Apply(const FCellCommand& Cmd) {
    using namespace RoboCell;
    auto& S=WorldState;
    auto& A=S.arm;
    switch(Cmd.Action) {
    case ECellAction::Reset: resetWorld(S); break;
    case ECellAction::Mode:
        A.mode=(A.mode+1)%MODE_COUNT;
        S.teach.playing=false;
        if (A.mode==MODE_AUTO) behaviourStart(S);
        else S.fsm.running=false;
        break;
    case ECellAction::Auto:
        if (S.fsm.running) behaviourStop(S); else behaviourStart(S);
        break;
    case ECellAction::Select: A.selectedJoint=(Cmd.Value+J_COUNT)%J_COUNT; break;
    case ECellAction::Elbow: A.elbowUp=!A.elbowUp; break;
    case ECellAction::Target:
        if (A.mode==MODE_IK) commandIK(S,Cmd.Target);
        break;
    case ECellAction::Step:
    case ECellAction::Grip:
        if (A.mode!=MODE_MANUAL) {
            A.mode=MODE_MANUAL;
            A.moving=S.fsm.running=S.teach.playing=false;
        }
        if (A.halted) break;
        if (Cmd.Action==ECellAction::Grip) { toggleManualGripper(S); break; }
        float Angles[J_COUNT];
        std::copy_n(A.theta,J_COUNT,Angles);
        Angles[A.selectedJoint]+=Cmd.Value*(A.selectedJoint==J_GRIPPER ? .05f : 2.f);
        tryApplyAngles(S,Angles);
        break;
    }
}
