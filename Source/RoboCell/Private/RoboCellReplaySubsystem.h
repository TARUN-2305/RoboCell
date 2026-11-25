#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "RoboCellSimSubsystem.h"
#include "RoboCellReplaySubsystem.generated.h"

// One input to the simulation: a command applied at the start of a fixed step, or a Chaos drop
// observation reported before that step. Drops come before commands within a step, as in live play.
struct FRecordedInput {
    int64 Step=0;
    bool bDrop=false;
    FCellCommand Command{ECellAction::Reset};
    int32 Part=0;
    RoboCell::Vec3 Position{};
    bool bSettled=false;
};

// Deterministic replay: starting state snapshot (includes the feed seed) + recorded input stream.
// Playing back restores the snapshot and re-applies each input at its step, then compares the
// final state hash with the one taken when recording stopped.
UCLASS()
class URoboCellReplaySubsystem : public UWorldSubsystem {
    GENERATED_BODY()
public:
    enum class EMode { Idle, Recording, Playing };
    enum class EResult { None, Matched, Diverged };

    bool StartRecording(URoboCellSimSubsystem& Sim);
    bool StopRecording(URoboCellSimSubsystem& Sim);
    bool StartPlayback(URoboCellSimSubsystem& Sim);
    void StopPlayback();

    EMode Mode() const { return CurrentMode; }
    EResult LastResult() const { return Result; }
    bool HasRecording() const { return bComplete; }
    int64 LengthSteps() const { return Length; }
    int64 Elapsed(const URoboCellSimSubsystem& Sim) const { return Sim.Steps()-StartStep; }
    uint64 RecordedHash() const { return FinalHash; }
    int RecordedScore() const { return FinalScore; }
    int PlayedScore() const { return ReplayScore; }
    uint64 PlayedHash() const { return ReplayHash; }

    // Called by URoboCellSimSubsystem.
    void NoteCommand(const URoboCellSimSubsystem& Sim,const FCellCommand& Command);
    void NoteDrop(const URoboCellSimSubsystem& Sim,int32 Part,RoboCell::Vec3 Position,bool bSettled);
    void FeedStep(URoboCellSimSubsystem& Sim);
    void AfterStep(URoboCellSimSubsystem& Sim);

private:
    EMode CurrentMode=EMode::Idle;
    EResult Result=EResult::None;
    bool bComplete=false;
    RoboCell::App Start;
    TArray<FRecordedInput> Inputs;
    int64 StartStep=0, Length=0;
    int32 Cursor=0;
    int FinalScore=0, ReplayScore=0;
    uint64 FinalHash=0, ReplayHash=0;
};
