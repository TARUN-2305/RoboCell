// Toys.h - Order No. 1 (docs/12 §7-§10): toy and tool catalogue and the grip-quality model.
// Pure rules, no state: every grab outcome is a deterministic function of where and how the player grabbed.
#pragma once
#include <cstdint>
#include <string>
#include "RoboCell/math/Vec3.h"

namespace RoboCell {

enum class ToyKind : uint8_t { Block, Ball, Duck, Bear, Count };
enum class ToolKind : uint8_t { Jaws, VJaws, SoftFingers, Count };
constexpr int TOY_KINDS = int(ToyKind::Count);
constexpr int TOOL_KINDS = int(ToolKind::Count);

struct ToySpec {
    std::string id;
    std::string name;
    float halfWidth;        // half the jaw-closing width (world units, 1 = 50 cm)
    float height;           // body height above its base
    float massKg;
    float softness;         // 0 rigid .. 1 plush: squishes, so carries less acceleration
    float centreTolerance;  // centre offset at which the grip is lost
    float yawPeriod;        // grasp symmetry in degrees (90 block, 180 duck); 0 = any angle (ball)
    float yawTolerance;     // yaw error at which the grip is lost
    int coins;
    int fromDay = 1;        // the first day this toy can be ordered (docs/12 §9)
    float halfLength = 0;   // half size across the grasp axis (collision footprint, game/Contact.h); 0 = halfWidth
};
struct ToolSpec {
    std::string id;
    std::string name;
    float fit[TOY_KINDS];   // 0..1, how well this end effector suits each toy
    bool takesPads;         // rubber pads improve it
};
struct ToyCatalog {
    ToySpec toys[TOY_KINDS];
    ToolSpec tools[TOOL_KINDS];
    float padFitBonus = .1f;        // per rubber-pad level, jaw-type tools only
    float secureQuality = .7f;      // at or above: Secure
    float wobblyQuality = .42f;     // at or above: Wobbly; below: slips on lift
    float transitBase = 4, transitGain = 26, softnessTransitLoss = .4f;
    const ToySpec& toy(ToyKind k) const { return toys[int(k)]; }
    const ToolSpec& tool(ToolKind k) const { return tools[int(k)]; }
};
ROBOCELLCORE_API ToyCatalog defaultToyCatalog();

enum class GripOutcome : uint8_t { None, Secure, Wobbly, SlipLift };
enum class SlipReason : uint8_t { None, OffCentre, Twisted, WrongTool, TooFast, NothingThere };

struct GripInput {
    ToyKind toy = ToyKind::Block;
    ToolKind tool = ToolKind::Jaws;
    int padLevel = 0;
    float offset = 0;       // horizontal distance from the toy's grasp point
    float yawError = 0;     // degrees, already folded by the toy's symmetry
};
struct GripResult {
    float quality = 0;      // 0..1
    float centre = 0, alignment = 0, fit = 0;   // the three factors, for the HUD and the slip reason
    GripOutcome outcome = GripOutcome::None;
    SlipReason reason = SlipReason::None;
    float transitLimit = 0; // acceleration (units/s^2) above which a held toy slips out
};

// Smallest yaw difference between the jaws and the toy, folded by the toy's symmetry period.
ROBOCELLCORE_API float foldedYawError(float jawYawDeg, float toyYawDeg, float periodDeg);
ROBOCELLCORE_API GripResult evaluateGrip(const ToyCatalog& catalog, const GripInput& in);
// A held toy slips when the claw accelerates harder than the grip can carry.
inline bool transitSlips(const GripResult& grip, float acceleration) { return acceleration > grip.transitLimit; }
// Unit direction of a yaw in the Core frame (Ry convention), used for jaw and toy grasp axes alike.
inline Vec3 yawAxis(float yawDeg) { return {std::sin(deg2rad(yawDeg)), 0, std::cos(deg2rad(yawDeg))}; }
ROBOCELLCORE_API const char* slipReasonText(SlipReason r);

} // namespace RoboCell
