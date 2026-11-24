#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "RoboCell/Simulation.h"
#include "RoboCell/Frames.h"
#include "RoboCellSimSubsystem.generated.h"

enum class ECellAction { Mode, Auto, ConfiguredLimits, Profile, Speed, PoseWarnings, AutoElbow, Swept, Self, Registry, Traffic, TwoTier, Interlocks, Emergency, ReleaseStop, Acknowledge, Resume, Door, LogEvents, Bypass, Select, Step, Grip, Elbow, Target, Reset, OperatorMove, Patrol, Zone, Record, Playback, Clear, Save, Load, Bounds, Axes, ManualHitDemo, Line, Clip, MapZoom, MapPan };
struct FCellCommand {
    ECellAction Action;
    int Value = 0;
    RoboCell::Vec3 Target{};
};

UCLASS()
class URoboCellSimSubsystem : public UTickableWorldSubsystem {
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual TStatId GetStatId() const override;
    const RoboCell::App& State() const { return WorldState; }
    void Queue(FCellCommand Cmd) { Commands.Add(Cmd); }
    void Advance(int Steps);
    bool FrozenForCapture = false;
private:
    RoboCell::App WorldState;
    TArray<FCellCommand> Commands;
    double Remainder = 0;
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
