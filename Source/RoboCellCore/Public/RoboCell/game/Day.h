// Day.h - Order No. 1 days and story beats (docs/12 §6, §11, §13). A day is a morning ritual, a shift of orders and an
// evening receipt. Story beats are data rows: Core decides when each one fires; the runtime shows its text.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace RoboCell {

// Morning: from waking until the shift starts (the ritual plays first). Shift: the night's work. Evening: after the
// shift, until the keeper sleeps or the next evening comes (play-test 5: a 24-hour clock runs through all three).
enum class DayPhase : uint8_t { Morning, Shift, Evening };

// The 24-hour clock (play-test 5, docs/12 §23). Times are hours of the day (0-24). The keeper works nights: wakes in the
// evening, the shift starts at shiftStart by itself (or earlier from the desk) and ends at shiftEnd, packed or not,
// and sleeping (or staying up until the next wake) starts the next night. sunrise and sunset drive the sky.
struct ClockPlan {
    float dayRealMinutes = 20;     // one whole day takes this long to play
    float wake = 18.5f, shiftStart = 20, shiftEnd = 4;
    float sunrise = 6, sunset = 18;
    // The lorry (play-test 5, stage 3) backs up to the dock at this hour with the night's mail, and waits this many
    // minutes while the boxes packed since its last visit go on.
    float lorry = 19, lorryWait = 20;
    float minutesPerSecond() const { return 1440.f / (dayRealMinutes * 60.f); }
    // Hours from waking until this time of day (0 to 24).
    float sinceWake(float hour) const { float h = hour - wake; while (h < 0) h += 24; while (h >= 24) h -= 24; return h; }
};

// One UDayDefinition row. Days past the end of the table repeat its last row.
struct DayPlan {
    int day = 1;
    int act = 1;
    int orders = 5;            // orders in the day's shift
    float ritualSeconds = 9;   // the morning ritual, which can be skipped
};

// The evening receipt. The electricity bill never exceeds the coins you have: there is no debt (docs/12 §11, §17).
struct Receipt {
    int day = 0, orders = 0, stars = 0, earned = 0, electricity = 0, drops = 0, slips = 0;
    int net() const { return earned - electricity; }
};

struct DayCycle {
    int day = 1;
    DayPhase phase = DayPhase::Morning;
    float phaseTime = 0;       // seconds spent in the current phase
    float minutes = 0;         // clock minutes since this night's wake (0 to 1440)
    int ordersToday = 0;
    Receipt today;             // added to through the shift; final once the evening starts
    float travelAtStart = 0;   // claw travel when the day started (the electricity bill)
    int slipsAtStart = 0, dropsAtStart = 0;
};

// Beat table (docs/12 §19): (id, condition, text in the DataAsset, world change).
enum class BeatWhen : uint8_t { DayStart, FirstCoin, OrderPacked, DayEnd };
enum class BeatKind : uint8_t { Card, Note, Page };   // a card read on arrival, a note pinned on the board, a notebook page
struct StoryBeat {
    std::string id;
    int day = 0;               // the day it belongs to; 0 means the first day its condition holds
    BeatWhen when = BeatWhen::DayStart;
    int count = 0;             // OrderPacked: fires when this many orders are packed in the day
    BeatKind kind = BeatKind::Note;
    std::string world;         // a world change the presentation applies once the beat has fired ("dock", ...)
};
struct StoryState {
    std::vector<int> fired;    // beat indices, in firing order
    unsigned serial = 0;       // bumps whenever a beat fires, so the presentation can refresh
};

} // namespace RoboCell
