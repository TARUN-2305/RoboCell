// Toys.cpp - default toy/tool catalogue (tunable; DataAsset-driven in the runtime) and the grip model.
#include "RoboCell/game/Toys.h"
#include <algorithm>
#include <cmath>

namespace RoboCell {

ToyCatalog defaultToyCatalog() {
    ToyCatalog c;
    //                 id        name           halfW height mass  soft  centreTol yawPer yawTol coins fromDay halfL
    c.toys[0] = {"block", "Wooden block", .15f, .30f, .20f, .0f, .14f, 90, 50, 1, 1, .15f};
    c.toys[1] = {"ball",  "Ball",         .16f, .32f, .15f, .1f, .12f,  0,  0, 2, 2, .16f};
    c.toys[2] = {"duck",  "Rubber duck",  .12f, .30f, .10f, .3f, .11f, 180, 45, 2, 4, .22f};
    c.toys[3] = {"bear",  "Plush bear",   .15f, .42f, .12f, .8f, .12f, 180, 70, 3, 10, .14f};
    //                  id            name                block ball duck bear   pads
    c.tools[0] = {"jaws",   "Old jaws",      {.95f, .58f, .75f, .55f}, true};
    c.tools[1] = {"vjaws",  "V-jaws",        {.60f, .95f, .55f, .35f}, true};
    c.tools[2] = {"soft",   "Soft fingers",  {.70f, .60f, .95f, .95f}, false};
    return c;
}

float foldedYawError(float jaw, float toy, float period) {
    if (period <= 0) return 0;
    float d = std::fmod(jaw - toy, period);
    if (d < 0) d += period;
    return std::min(d, period - d);
}

GripResult evaluateGrip(const ToyCatalog& c, const GripInput& in) {
    const ToySpec& toy = c.toy(in.toy);
    const ToolSpec& tool = c.tool(in.tool);
    GripResult r;
    r.fit = clampf(tool.fit[int(in.toy)] + (tool.takesPads ? c.padFitBonus * float(in.padLevel) : 0.f), 0, 1);
    r.centre = clampf(1 - in.offset / toy.centreTolerance, 0, 1);
    r.alignment = toy.yawPeriod <= 0 ? 1.f : clampf(1 - in.yawError / toy.yawTolerance, 0, 1);
    r.quality = r.fit * (.55f * r.centre + .45f * r.alignment);
    if (r.centre <= 0) r.quality = 0;
    if (r.alignment <= 0) r.quality = 0;
    r.transitLimit = (c.transitBase + c.transitGain * r.quality * r.quality) * (1 - c.softnessTransitLoss * toy.softness);
    if (r.quality >= c.secureQuality) r.outcome = GripOutcome::Secure;
    else if (r.quality >= c.wobblyQuality) r.outcome = GripOutcome::Wobbly;
    else r.outcome = GripOutcome::SlipLift;
    // The weakest factor explains a slip or a wobble (honest hands, docs/12 pillar 3).
    if (r.outcome != GripOutcome::Secure) {
        const float weakest = std::min({r.fit, r.centre, r.alignment});
        r.reason = weakest == r.centre ? SlipReason::OffCentre : weakest == r.alignment ? SlipReason::Twisted : SlipReason::WrongTool;
    }
    return r;
}

const char* slipReasonText(SlipReason r) {
    switch (r) {
    case SlipReason::OffCentre: return "Off-centre: line up over the middle";
    case SlipReason::Twisted: return "Twisted: turn the jaws to match (R / F)";
    case SlipReason::WrongTool: return "Wrong tool for this toy";
    case SlipReason::TooFast: return "Too fast for that grip: hold Shift to carry gently";
    case SlipReason::NothingThere: return "Nothing between the jaws";
    default: return "";
    }
}

} // namespace RoboCell
