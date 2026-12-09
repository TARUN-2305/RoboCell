#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "RoboCell/Simulation.h"
#include "RoboCell/Frames.h"
#include "RoboCell/game/Pilot.h"
#include "RoboCellSimSubsystem.generated.h"

enum class ECellAction { Workshop, Claw, ClawGrip, Tool, Buy, NextPhase, ReadMail, Preset, Puzzle, TeachSelect, TeachReplace, TeachDelete, TeachLoops, TeachSpeed, TeachStep, TeachPreview, TeachRename, Telemetry, TelemetryExport, Mode, Auto, ConfiguredLimits, Profile, Speed, PoseWarnings, AutoElbow, Swept, Self, Registry, PhysicalDrops, Energy, InjectFault, ClearFault, Conveyor, Scan, Traffic, TwoTier, Interlocks, Emergency, ReleaseStop, Acknowledge, Resume, Door, LogEvents, Bypass, Select, Step, Grip, Elbow, Target, Reset, OperatorMove, Patrol, Zone, Record, Playback, Clear, Save, Load, Bounds, Axes, ManualHitDemo, Line, Clip, MapZoom, MapPan,
    LoadProgress,     // Order No. 1: replace the workshop with the save in Text (game/Save.h)
    Pendant,          // the teach pendant: Value is a RoboCell::PendantOp, Target.x its loop count or speed percent
    Name };           // a name the keeper chose: Value 0 the badge, 1 the arm; the name in Text
struct FCellCommand {
    ECellAction Action;
    int Value = 0;
    RoboCell::Vec3 Target{};
    FString Text;
};

UCLASS(Config=Game)
class URoboCellSimSubsystem : public UTickableWorldSubsystem {
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void Deinitialize() override;
    virtual TStatId GetStatId() const override;
    const RoboCell::App& State() const { return WorldState; }
    void Queue(FCellCommand Cmd) { Commands.Add(Cmd); }
    void Advance(int Steps);
    void ObserveDrop(int Index,RoboCell::Vec3 Position,bool Settled);
    bool FrozenForCapture = false;
    // Fixed steps simulated since the world started (replay timeline).
    int64 Steps() const { return StepCount; }
    // Replay support (URoboCellReplaySubsystem only).
    void RestoreState(const RoboCell::App& Snapshot);
    void ApplyRecordedCommand(const FCellCommand& Cmd);
    void ApplyRecordedDrop(int Index,RoboCell::Vec3 Position,bool Settled);
    void Notify(const char* Message) { WorldState.showMessage(Message); }
    FString LastTelemetryFile;
    // Order No. 1 text and tables (DA_OrderNo1); null when the asset is missing and Core defaults are in use.
    const class UOrderNo1Data* GameData() const { return OrderNo1Data; }
    // Order No. 1 saves (Gate 07). Once enabled, progress is written to Path whenever it changes (a box packed, a letter
    // read, a new night, half an hour on the clock) and when the world ends.
    void EnableSaves(const FString& Path);
    bool WriteSave(const FString& Path) const;   // the game as it stands, through a temporary file, the old one kept as .bak
    static FString SaveFile(const FString& Slot);   // Saved/SaveGames/<Slot>.json
    const FString& SavePath() const { return SaveTo; }
private:
    UPROPERTY() TObjectPtr<class UOrderNo1Data> OrderNo1Data;
    UPROPERTY(Config) int CorrectPartPoints=100;
    UPROPERTY(Config) int WrongBinPenalty=150;
    UPROPERTY(Config) int ProductiveBypassBonus=50;
    UPROPERTY(Config) int BypassIncidentPenalty=500;
    UPROPERTY(Config) int MaxEfficiencyBonus=100;
    UPROPERTY(Config) float EnergyPar=5000;
    UPROPERTY(Config) float EnergyGain=1;
    UPROPERTY(Config) float GraspRadius=.12f;
    UPROPERTY(Config) float GraspHeight=.25f;
    UPROPERTY(Config) float GraspHalfAngle=20;
    UPROPERTY(Config) float GraspAngleTolerance=35;
    UPROPERTY(Config) float PartMassKg=.25f;
    UPROPERTY(Config) int32 FeedSeed=1;
    UPROPERTY(Config) float BeltSpeed=2.5f;
    UPROPERTY(Config) float ScanSeconds=.18f;
    UPROPERTY(Config) int32 TelemetryCapacity=3600;
    UPROPERTY(Config) TArray<int32> PuzzleOneRoute;
    UPROPERTY(Config) TArray<int32> PuzzleTwoRoute;
    RoboCell::App WorldState;
    FString SaveTo;
    FString SavedSignature;
    void AutoSave();
    void ConfigureState();
    bool ApplyPuzzle(const FCellCommand& Cmd);
    TArray<FCellCommand> Commands;
    double Remainder = 0;
    int64 StepCount = 0;
    bool bReplaying = false;
    void RefreshObstacles();
    void Apply(const FCellCommand& Cmd);
};

inline FVector CellPosition(RoboCell::Vec3 V) {
    auto P=RoboCell::Frames{}.position(V);
    return FVector(P.x,P.y,P.z);
}
inline RoboCell::Vec3 CorePosition(FVector P) {
    return RoboCell::Frames{}.fromPosition({float(P.X),float(P.Y),float(P.Z)});
}
