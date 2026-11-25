#include "RoboCellReplaySubsystem.h"

bool URoboCellReplaySubsystem::StartRecording(URoboCellSimSubsystem& Sim) {
    if (CurrentMode!=EMode::Idle) return false;
    Start=Sim.State();
    Inputs.Reset();
    StartStep=Sim.Steps();
    Length=0;
    bComplete=false;
    Result=EResult::None;
    CurrentMode=EMode::Recording;
    return true;
}

bool URoboCellReplaySubsystem::StopRecording(URoboCellSimSubsystem& Sim) {
    if (CurrentMode!=EMode::Recording) return false;
    Length=Sim.Steps()-StartStep;
    FinalScore=Sim.State().shiftScore.total(Sim.State());
    FinalHash=RoboCell::stateHash(Sim.State());
    bComplete=true;
    CurrentMode=EMode::Idle;
    return true;
}

bool URoboCellReplaySubsystem::StartPlayback(URoboCellSimSubsystem& Sim) {
    if (CurrentMode!=EMode::Idle || !bComplete) return false;
    Sim.RestoreState(Start);
    StartStep=Sim.Steps();
    Cursor=0;
    Result=EResult::None;
    CurrentMode=EMode::Playing;
    if (Length==0) AfterStep(Sim);
    return true;
}

void URoboCellReplaySubsystem::StopPlayback() {
    if (CurrentMode==EMode::Playing) CurrentMode=EMode::Idle;
}

void URoboCellReplaySubsystem::NoteCommand(const URoboCellSimSubsystem& Sim,const FCellCommand& Command) {
    if (CurrentMode!=EMode::Recording) return;
    FRecordedInput& Input=Inputs.AddDefaulted_GetRef();
    Input.Step=Sim.Steps()-StartStep;
    Input.Command=Command;
}

void URoboCellReplaySubsystem::NoteDrop(const URoboCellSimSubsystem& Sim,int32 Part,RoboCell::Vec3 Position,bool bSettled) {
    if (CurrentMode!=EMode::Recording) return;
    FRecordedInput& Input=Inputs.AddDefaulted_GetRef();
    Input.Step=Sim.Steps()-StartStep;
    Input.bDrop=true;
    Input.Part=Part;
    Input.Position=Position;
    Input.bSettled=bSettled;
}

void URoboCellReplaySubsystem::FeedStep(URoboCellSimSubsystem& Sim) {
    if (CurrentMode!=EMode::Playing) return;
    const int64 Step=Sim.Steps()-StartStep;
    // Inputs are stored in the order they happened, so drops precede the step's commands.
    while (Cursor<Inputs.Num() && Inputs[Cursor].Step==Step) {
        const FRecordedInput& Input=Inputs[Cursor++];
        if (Input.bDrop) Sim.ApplyRecordedDrop(Input.Part,Input.Position,Input.bSettled);
        else Sim.ApplyRecordedCommand(Input.Command);
    }
}

void URoboCellReplaySubsystem::AfterStep(URoboCellSimSubsystem& Sim) {
    if (CurrentMode!=EMode::Playing || Sim.Steps()-StartStep<Length) return;
    ReplayHash=RoboCell::stateHash(Sim.State());
    ReplayScore=Sim.State().shiftScore.total(Sim.State());
    Result=ReplayHash==FinalHash && ReplayScore==FinalScore?EResult::Matched:EResult::Diverged;
    CurrentMode=EMode::Idle;
    Sim.Notify(Result==EResult::Matched?"Replay matched the recording":"Replay diverged from the recording");
}
