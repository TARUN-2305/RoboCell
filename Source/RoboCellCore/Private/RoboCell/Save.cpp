#include "RoboCell/game/Save.h"
#include "RoboCell/App.h"
#include "RoboCell/game/Workshop.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace RoboCell {
namespace {
const char* GAME = "OrderNo1";
const char* PHASES[] = {"morning", "shift", "evening"};

// Written by hand so the text is the same for the same state (floats at 9 digits read back exactly).
struct Writer {
    std::string out;
    int depth = 0;
    bool first = true;
    void indent() { out += '\n'; out.append(size_t(depth) * 2, ' '); }
    void key(const char* k) {
        if (!first) out += ',';
        first = false;
        if (k) { indent(); out += '"'; out += k; out += "\": "; }
        else indent();
    }
    static std::string quote(const std::string& s) {
        std::string q = "\"";
        for (char c : s) {
            if (c == '"' || c == '\\') { q += '\\'; q += c; }
            else if (uint8_t(c) < 0x20) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", c); q += b; }
            else q += c;
        }
        return q + '"';
    }
    void value(const char* k, const std::string& raw) { key(k); out += raw; }
    void num(const char* k, int v) { value(k, std::to_string(v)); }
    void num(const char* k, uint32_t v) { value(k, std::to_string(v)); }
    void num(const char* k, float v) { char b[32]; std::snprintf(b, sizeof b, "%.9g", v); value(k, b); }
    void flag(const char* k, bool v) { value(k, v ? "true" : "false"); }
    void text(const char* k, const std::string& v) { value(k, quote(v)); }
    void open(const char* k, char bracket) { key(k); out += bracket; ++depth; first = true; }
    void close(char bracket) { --depth; if (!first) indent(); out += bracket; first = false; }
};

using FObject = TSharedPtr<FJsonObject>;
std::string utf8(const FString& s) { return std::string(TCHAR_TO_UTF8(*s)); }
FString wide(const char* s) { return FString(UTF8_TO_TCHAR(s)); }

struct Reader {
    FObject o;
    std::string* missing;
    double number(const char* k, double fallback, bool required = false) const {
        double v = 0;
        if (o && o->TryGetNumberField(wide(k), v)) return v;
        if (required && missing && missing->empty()) *missing = k;
        return fallback;
    }
    int whole(const char* k, int fallback = 0, bool required = false) const { return int(std::lround(number(k, fallback, required))); }
    float real(const char* k, float fallback = 0) const { return float(number(k, fallback)); }
    bool flag(const char* k) const { bool v = false; return o && o->TryGetBoolField(wide(k), v) && v; }
    std::string text(const char* k) const { FString v; return o && o->TryGetStringField(wide(k), v) ? utf8(v) : std::string(); }
    Reader child(const char* k) const {
        const TSharedPtr<FJsonObject>* c = nullptr;
        return {o && o->TryGetObjectField(wide(k), c) && c ? *c : nullptr, missing};
    }
    TArray<TSharedPtr<FJsonValue>> list(const char* k) const {
        const TArray<TSharedPtr<FJsonValue>>* a = nullptr;
        return o && o->TryGetArrayField(wide(k), a) && a ? *a : TArray<TSharedPtr<FJsonValue>>();
    }
};

FObject parse(const std::string& text) {
    FObject root;
    const TSharedRef<TJsonReader<>> json = TJsonReaderFactory<>::Create(wide(text.c_str()));
    if (!FJsonSerializer::Deserialize(json, root)) return nullptr;
    return root;
}

int beatIndex(const Workshop& w, const std::string& id) {
    for (int i = 0; i < int(w.data.beats.size()); ++i) if (w.data.beats[i].id == id) return i;
    return -1;
}

void fireQuietly(Workshop& w, int beat) {
    if (std::find(w.story.fired.begin(), w.story.fired.end(), beat) != w.story.fired.end()) return;
    w.story.fired.push_back(beat);
    ++w.story.serial;
}

// Beats the save never saw (added to the game since) that belong to what the keeper has already lived through: the
// nights before this one, and (thisNight) this night as far as it has gone.
void catchUp(Workshop& w, bool thisNight) {
    const DayCycle& c = w.cycle;
    for (int i = 0; i < int(w.data.beats.size()); ++i) {
        const StoryBeat& b = w.data.beats[i];
        bool lived = false;
        if (b.day > 0 && b.day < c.day) lived = true;
        else if (b.when == BeatWhen::FirstCoin) lived = w.ordersDone > 0;
        else if (thisNight && (b.day == c.day || b.day == 0)) {
            if (b.when == BeatWhen::OrderPacked) lived = c.phase != DayPhase::Morning && b.count <= c.ordersToday;
            if (b.when == BeatWhen::DayEnd) lived = c.phase == DayPhase::Evening;
            if (b.when == BeatWhen::DayStart && b.day == c.day) {
                bool posted = false;
                for (const Letter& l : w.post.letters) posted |= l.kind == LetterKind::Note && l.ref == i;
                if (!posted && b.kind == BeatKind::Note && c.phase == DayPhase::Morning) w.post.letters.insert(w.post.letters.begin(), {LetterKind::Note, i, false});
                else lived = !posted;
            }
        }
        if (lived) fireQuietly(w, i);
    }
}
} // namespace

std::string saveGame(const App& a) {
    const Workshop& w = a.workshop;
    const DayCycle& c = w.cycle;
    Writer j;
    j.open(nullptr, '{');
    j.text("game", GAME);
    j.num("version", SAVE_VERSION);
    j.num("night", c.day);
    j.text("phase", PHASES[int(c.phase)]);
    j.num("minutes", c.minutes);
    j.num("phaseTime", c.phaseTime);
    j.num("ordersToday", c.ordersToday);
    j.open("today", '{');
    j.num("orders", c.today.orders); j.num("stars", c.today.stars); j.num("earned", c.today.earned);
    j.num("electricity", c.today.electricity); j.num("drops", c.today.drops); j.num("slips", c.today.slips);
    j.close('}');
    j.num("travelToday", a.claw.travel - c.travelAtStart);
    j.num("slipsToday", w.slips - c.slipsAtStart);
    j.num("dropsToday", w.drops - c.dropsAtStart);
    j.num("coins", w.coins);
    j.num("ordersDone", w.ordersDone);
    j.num("lastPayout", w.lastPayout);
    j.num("lastStars", w.lastStars);
    j.num("grips", w.grips); j.num("slips", w.slips); j.num("drops", w.drops);
    j.open("upgrades", '[');
    for (int u = 0; u < int(Upgrade::Count); ++u) if (w.owned[u]) j.text(nullptr, w.data.upgrades[u].id);
    j.close(']');
    j.num("padLevel", w.padLevel);
    j.text("tool", w.data.catalog.tool(w.tool).id);
    j.num("rng", w.rng);
    j.num("orderNumber", w.order.number);
    j.open("tonight", '[');
    for (const Order& o : w.tonight) {
        j.open(nullptr, '{');
        j.num("number", o.number);
        j.num("shop", o.shop);
        j.open("need", '{');
        for (int k = 0; k < TOY_KINDS; ++k) if (o.need[k]) j.num(w.data.catalog.toys[k].id.c_str(), o.need[k]);
        j.close('}');
        j.close('}');
    }
    j.close(']');
    j.open("post", '{');
    j.flag("arrived", w.post.arrived);
    j.flag("loaded", w.post.loaded);
    j.open("letters", '[');
    for (const Letter& l : w.post.letters) {
        j.open(nullptr, '{');
        if (l.kind == LetterKind::Note) j.text("note", w.data.beats[l.ref].id);
        else j.num("order", l.ref);
        j.flag("read", l.read);
        j.close('}');
    }
    j.close(']');
    j.close('}');
    j.num("dockBoxes", w.dockBoxes);
    j.num("shipped", w.shipped);
    j.open("story", '[');
    for (int i : w.story.fired) j.text(nullptr, w.data.beats[i].id);
    j.close(']');
    // Version 3: the names on the badge and the arm, and the teach pendant's program.
    j.text("keeper", w.keeperName);
    j.text("arm", w.armName);
    j.open("pendant", '{');
    j.num("loops", w.pendant.loops);
    j.num("speed", w.pendant.speedPercent);
    j.open("points", '[');
    for (const ClawWaypoint& p : w.pendant.points) {
        j.open(nullptr, '{');
        j.num("x", p.at.x); j.num("y", p.at.y); j.num("z", p.at.z);
        j.num("roll", p.roll);
        j.flag("closed", p.closed);
        j.close('}');
    }
    j.close(']');
    j.close('}');
    j.close('}');
    return j.out + '\n';
}

int saveVersion(const std::string& text) {
    const FObject root = parse(text);
    std::string missing;
    const Reader r{root, &missing};
    return root && r.text("game") == GAME ? r.whole("version") : 0;
}

bool loadGame(App& a, const std::string& text, std::string* error) {
    auto fail = [&](const std::string& why) { if (error) *error = why; return false; };
    const FObject root = parse(text);
    if (!root) return fail("not readable JSON");
    std::string missing;
    const Reader r{root, &missing};
    if (r.text("game") != GAME) return fail("not an Order No. 1 save");
    const int version = r.whole("version");
    if (version < 1) return fail("no version");
    if (version > SAVE_VERSION) return fail("made by a newer version of the game (save version " + std::to_string(version) + ")");
    const int night = r.whole("night", 1, true);
    const std::string phase = r.text("phase");
    r.whole("coins", 0, true);
    r.whole("ordersDone", 0, true);
    r.number("rng", 0, true);
    if (!missing.empty()) return fail("missing \"" + missing + "\"");
    int phaseIndex = -1;
    for (int p = 0; p < 3; ++p) if (phase == PHASES[p]) phaseIndex = p;
    if (phaseIndex < 0) return fail("unknown phase \"" + phase + "\"");

    App out = a;
    startWorkshop(out);
    Workshop& w = out.workshop;
    DayCycle& c = w.cycle;
    // The career, the same in every version.
    w.coins = std::max(0, r.whole("coins"));
    w.ordersDone = std::max(0, r.whole("ordersDone"));
    w.lastPayout = r.whole("lastPayout");
    w.lastStars = r.whole("lastStars");
    w.grips = r.whole("grips"); w.slips = r.whole("slips"); w.drops = r.whole("drops");
    for (const auto& v : r.list("upgrades"))
        for (int u = 0; u < int(Upgrade::Count); ++u) if (utf8(v->AsString()) == w.data.upgrades[u].id) w.owned[u] = true;
    w.padLevel = std::clamp(r.whole("padLevel"), 0, w.owned[int(Upgrade::RubberPads)] ? 9 : 0);
    const std::string tool = r.text("tool");
    for (int t = 0; t < TOOL_KINDS; ++t) if (w.data.catalog.tools[t].id == tool) w.tool = ToolKind(t);
    w.rng = uint32_t(r.number("rng", w.seed));
    w.story = StoryState{};
    for (const auto& v : r.list("story")) { const int i = beatIndex(w, utf8(v->AsString())); if (i >= 0) fireQuietly(w, i); }
    c.day = std::max(1, night);

    if (version == 1) {
        // Before the lorry, boxes left as they were packed and there was no clock or post: resume at the next waking.
        if (phaseIndex != int(DayPhase::Morning)) ++c.day;
        w.order.number = r.whole("orderNumber", w.ordersDone);
        w.shipped = w.ordersDone;
        w.dockBoxes = 0;
        catchUp(w, false);
        restartNight(out);
    } else {
        c.phase = DayPhase(phaseIndex);
        c.minutes = std::clamp(r.real("minutes"), 0.f, 1440.f);
        c.phaseTime = std::max(0.f, r.real("phaseTime"));
        c.ordersToday = std::max(0, r.whole("ordersToday"));
        const Reader t = r.child("today");
        c.today = Receipt{};
        c.today.day = c.day;
        c.today.orders = t.whole("orders"); c.today.stars = t.whole("stars"); c.today.earned = t.whole("earned");
        c.today.electricity = t.whole("electricity"); c.today.drops = t.whole("drops"); c.today.slips = t.whole("slips");
        c.travelAtStart = out.claw.travel - r.real("travelToday");
        c.slipsAtStart = w.slips - r.whole("slipsToday");
        c.dropsAtStart = w.drops - r.whole("dropsToday");
        w.tonight.clear();
        for (const auto& v : r.list("tonight")) {
            const Reader o{v->AsObject(), nullptr};
            Order order;
            order.number = o.whole("number");
            order.shop = o.whole("shop");
            const Reader need = o.child("need");
            for (int k = 0; k < TOY_KINDS; ++k)   // toys the game no longer has are left out
                order.need[k] = std::max(0, need.whole(w.data.catalog.toys[k].id.c_str()));
            if (order.items() == 0) order.need[int(ToyKind::Block)] = 1;   // a toy that no longer exists
            w.tonight.push_back(order);
        }
        const Reader post = r.child("post");
        w.post = Post{};
        w.post.arrived = post.flag("arrived");
        w.post.loaded = post.flag("loaded");
        for (const auto& v : post.list("letters")) {
            const Reader l{v->AsObject(), nullptr};
            Letter letter;
            letter.read = l.flag("read");
            const std::string note = l.text("note");
            if (!note.empty()) {
                letter.kind = LetterKind::Note;
                letter.ref = beatIndex(w, note);
                if (letter.ref < 0) continue;
            } else {
                letter.kind = LetterKind::Order;
                letter.ref = l.whole("order", -1);
                if (letter.ref < 0 || letter.ref >= int(w.tonight.size())) continue;
            }
            w.post.letters.push_back(letter);
        }
        w.dockBoxes = std::max(0, r.whole("dockBoxes"));
        w.shipped = std::max(0, r.whole("shipped"));
        // The order on the bench starts again with an empty box.
        if (c.phase != DayPhase::Evening && c.ordersToday < int(w.tonight.size())) w.order = w.tonight[c.ordersToday];
        else { w.order = Order{}; w.order.number = r.whole("orderNumber"); }
        catchUp(w, true);
        const uint32_t rng = w.rng;
        resumeNight(out);
        w.rng = rng;   // stocking the hopper draws nothing from the night's dice: the save stays the save
    }
    if (version >= 3) {
        w.keeperName = cleanName(r.text("keeper"));
        w.armName = cleanName(r.text("arm"));
        const Reader p = r.child("pendant");
        w.pendant = Pendant{};
        w.pendant.loops = std::clamp(p.whole("loops", 1), 1, 9);
        const int speed = p.whole("speed", 100);
        w.pendant.speedPercent = speed >= 25 && speed <= 100 && speed % 25 == 0 ? speed : 100;
        const ClawState& claw = out.claw;
        for (const auto& v : p.list("points")) {
            if (int(w.pendant.points.size()) >= w.data.pendant.maxPoints) break;
            const Reader q{v->AsObject(), nullptr};
            ClawWaypoint wp;
            // Kept inside the claw's reach as the game data has it now; a point outside it is dropped.
            wp.at = {q.real("x"), clampf(q.real("y"), claw.minHeight, claw.maxHeight), q.real("z")};
            const float reach = std::sqrt(wp.at.x * wp.at.x + wp.at.z * wp.at.z);
            if (!(reach >= claw.minReach - 1e-3f && reach <= claw.maxReach + 1e-3f)) continue;
            wp.roll = std::clamp(q.real("roll"), -180.f, 180.f);
            wp.closed = q.flag("closed");
            w.pendant.points.push_back(wp);
        }
    }
    char hello[96];
    const float hour = clockHour(w);
    std::snprintf(hello, sizeof hello, "Welcome back. Night %d, %02d:%02d", c.day, int(hour), int(std::floor((hour - std::floor(hour)) * 60)));
    out.showMessage(hello, 5);
    ++w.resumes;
    w.resumedNight = c.day;
    a = std::move(out);
    return true;
}

} // namespace RoboCell
