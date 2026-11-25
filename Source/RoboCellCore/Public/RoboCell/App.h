// App.h - the whole application state in one place (owned by main.cpp).
#pragma once
#include <deque>
#include <vector>
#include "RoboCell/Conveyor.h"
#include "RoboCell/arm/EnergyMeter.h"
#include <string>
#include "RoboCell/arm/Arm.h"
#include "RoboCell/arm/Behaviour.h"
#include "RoboCell/physics/Collision.h"
#include "RoboCell/physics/Force.h"
#include "RoboCell/safety/SafetyControl.h"
#include "RoboCell/safety/Traffic.h"
#include "RoboCell/TeachState.h"
#include "RoboCell/Telemetry.h"
#include "RoboCell/game/Workshop.h"

namespace RoboCell {



enum PartState { PART_TABLE = 0, PART_HELD, PART_FALLING, PART_BIN, PART_QUEUED, PART_ON_BELT };

struct Part {
    Vec3 pos;            // bottom centre of the Sierpinski pyramid
    int  colorIndex;     // index into the colour palette (indexed colour, Unit I)
    int  state = PART_TABLE;
    float vy = 0;        // vertical speed while falling
    Vec3 holdOffset;     // offset from fingertip while held
    float landY = 0;     // y where a falling part stops
    float massKg=.25f;
    bool slipped=false;
    bool unreachable = false;
    // Order No. 1 toys (docs/12 §9). kind < 0 is the Classic Sierpinski part.
    int kind = -1;
    float yaw = 0;          // grasp-axis yaw (deg), see yawAxis()
    float gripLimit = 0;    // transit acceleration this grip can carry
    float gripYaw = 0;      // toy yaw relative to the jaws while held
    bool packed = false;    // counted into the current order
};

struct Bin {
    Vec3 pos;            // bottom centre
    int  colorIndex;
    int  count = 0;
};

struct Operator {
    Vec3 pos{6.0f, -2.5f, 3.5f};  // feet position on the floor
    bool patrol = false;
    float patrolT = 0;            // 0..1 along the patrol line
    int dir = 1;
    AABB box() const {            // body: 0.6 x 3.4 x 0.6, head included
        return {pos + Vec3(0, 1.7f, 0), Vec3(0.3f, 1.7f, 0.3f)};
    }
};

struct Settings {
    bool depthTest = true, cullFace = true, wireframe = false, bounds = false;
    bool axes = false, lighting = true, useLists = true, showPick = false;
    bool safetyEnabled = true, stereo = false, stress = false, help = true;
    bool sound = true;
    int  sierpinskiDepth = 2;
    int  clipAlgo = 0;   // 0 Cohen-Sutherland, 1 Liang-Barsky
    int  lineAlgo = 0;   // 0 Bresenham, 1 DDA
};


struct App {
    ArmState arm;
    ArmPose  pose;
    std::vector<Part> parts;
    std::vector<Bin>  bins;
    bool sweptCollision=false, selfCollision=false, registryEnabled=false;
    float sweepDegrees=1.f;
    std::vector<AABB> registeredBoxes;
    std::vector<Capsule> registeredCapsules;
    std::vector<AABB> obstacles;    // fixed pillars
    Operator op;
    SafetyControl guards;
    Traffic traffic;
    Conveyor feed;
    EnergyMeter energy;
    bool physicalDrops=false;
    int wrongBinCount=0, physicalLandings=0;
    float partMassKg=.25f;
    float graspRadius=.12f, graspHeight=.25f, graspHalfAngle=20, graspAngleTolerance=35;
    AABB curtainVolume{{4.5f,-.8f,0},{.1f,1.7f,1}};

    Settings set;
    Behaviour fsm;
    ForceState force;
    struct TrainingScore {
        int correctPoints=100, wrongPenalty=150, bypassGain=50, incidentPenalty=500, efficiencyMax=100;
        float energyPar=5000;
        int incidents=0, bypassParts=0;
        unsigned bypassCredited=0;
        ROBOCELLCORE_API int total(const App& state) const;
    } shiftScore;
    bool enhancedPreset=false;
    TeachState teach;
    struct {
        TeachState previous;
        float draft[J_COUNT]{};
        std::vector<float> targets;
        int level=0, reached=0;
        bool awaitingArrival=false, failed=false, complete=false;
    } puzzle;
    Telemetry telemetry;
    ClawState claw;
    Workshop workshop;

    float safetyRadius = 4.1f;      // L1 + L2 + 0.3
    bool  zoneBreached = false;

    // mini-map world window (x,z ranges) - can be zoomed and panned
    float mmCx = 0, mmCz = 0, mmHalf = 6.5f;

    bool hasTarget = false;
    Vec3 target;

    int winW = 1280, winH = 760;
    float fps = 0;
    std::string message;
    unsigned messageSerial = 0;      // counts showMessage calls (telemetry events)
    std::deque<std::string> messageLog;   // latest 16 messages, so none are lost within one step
    float messageTime = 0;
    float beepCooldown = 0;
    unsigned beepSerial = 0;
    void playBeep() {
        if (set.sound && beepCooldown <= 0) { beepCooldown = 0.7f; ++beepSerial; }
    }
    void showMessage(const std::string& text, float seconds = 3.0f) {
        message = text;
        messageTime = seconds;
        ++messageSerial;
        messageLog.push_back(text);
        if (messageLog.size() > 16) messageLog.pop_front();
    }
    int   collisionCount = 0;
};

} // namespace RoboCell
