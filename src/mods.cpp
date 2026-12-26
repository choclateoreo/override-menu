// Runs the bigger extras in src/mod_*.cpp, and the things they share.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <map>

static const Mod *const MODS[] = {&socialMod, &streetlifeMod, &wildlifeMod, &dailyMod, &jobsMod, &racesMod, &heistsMod, &copsMod, &empireMod, &gamesMod,
    &powersMod, &stuntsMod, &gadgetsMod, &stormsMod, &cameraMod, &hudMod, &policeMod, &beachMod, &phoneMod, &drivingMod, &nightMod, &servicesMod, &burgleMod, &looksMod, &aliveMod, &storyMod, &lootMod,
    &partnerMod, &movesMod, &chatterMod};                   // last: their small prompts only get a key nobody else wants
bool posed, phoneOpen, drunk;
static bool busy, paused; static unsigned long long pausedFor;
static void (*activityStop)();
static std::string bigTitle, bigSmall; static unsigned long long bigUntil;
static int hudRow, askRow, askedMask; static bool wasDown[4];

static bool allowed() { return !g::GET_MISSION_FLAG() && !chaosLeft() && !g::IS_CUTSCENE_PLAYING() && !g::IS_PLAYER_DEAD(g::PLAYER_ID()) && !g::IS_PLAYER_SWITCH_IN_PROGRESS() && !g::IS_MINIGAME_IN_PROGRESS(); }
static void stopAll() { activityStop = nullptr; bigUntil = 0; for (const Mod *m : MODS) m->stop(); }
void modsLoad() { for (const Mod *m : MODS) m->page(); whenOff(stopAll); }
void modLinks(Page &page, In where) { for (const Mod *m : MODS) if (m->where == where) page.items.push_back(link(m->label, m->hint, &m->page())); }
unsigned long long playMs() { return nowMs() - pausedFor; }
static int busyness = 1;
float pace() { return busyness == 0 ? 2.0f : busyness == 1 ? 1.0f : 0.5f; }
bool mayHappen(int seconds) {
    static unsigned long long last = 0; static std::map<int, unsigned long long> own;     // by kind of thing: a remark doesn't hold up a street scene
    if (activityStop || posed || phoneOpen || handsBusy() || g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) > 0) return false;
    const auto t = playMs(); auto &mine = own[seconds];
    const bool big = seconds >= 60;
    if (mine && t - mine < seconds * 1000 * pace()) return false;
    if (big && last && t - last < 90000 * pace()) return false;
    mine = t; if (big) last = t;
    return true;
}
void sixGroups(Page &page) {
    static const struct { const char *label, *hint; std::vector<const Mod *> mods; } GROUPS[] = {
        {"People and police", "Partner, talking, filming, police and house break-ins.", {&partnerMod, &chatterMod, &socialMod, &policeMod, &burgleMod}},
        {"Places and things to do", "Street scenes, beaches, nights out and animals.", {&streetlifeMod, &beachMod, &nightMod, &wildlifeMod, &aliveMod, &storyMod}},
        {"You and your day", "How you move, food, sleep, gym and people to call.", {&movesMod, &dailyMod, &looksMod, &lootMod, &servicesMod}},
        {"Screen, phone and driving", "Health bars, your phone and heavier cars.", {&hudMod, &phoneMod, &drivingMod}},
    };
    static Page pages[std::size(GROUPS)];
    rememberNumber("SixBusy", &busyness, 3);
    page.items.push_back(choice("How much happens", "How often things start by themselves.", &busyness, {"Calm", "Normal", "Busy"}, [] {}));
    for (size_t i = 0; i < std::size(GROUPS); ++i) {
        pages[i].title = std::string("GTA 6 mode / ") + GROUPS[i].label;
        for (const Mod *m : GROUPS[i].mods) pages[i].items.push_back(link(m->label, m->hint, &m->page()));
        page.items.push_back(link(GROUPS[i].label, GROUPS[i].hint, &pages[i]));
    }
}
void modsTick() {
    static unsigned long long seen = 0;
    const auto t = nowMs();
    if (seen && g::IS_PAUSE_MENU_ACTIVE()) pausedFor += t - seen;
    seen = t;
    if (busy) { hudRow = 0; return; }                          // a mod is waiting for a model, which runs frames
    busy = true;
    const bool ok = allowed();
    static bool sixWas = false;
    if (!ok) { if (!paused) stopAll(); }
    else if (!g::IS_PAUSE_MENU_ACTIVE()) {
        const bool six = sixIsOn();
        for (const Mod *m : MODS) {
            if (m->where == In::Six && !six) { if (sixWas) m->stop(); continue; }
            m->tick();
        }
        sixWas = six;
        for (int i = 0; i < 4; ++i) if (!(askedMask >> i & 1)) wasDown[i] = true;       // a key already held when a choice appears doesn't count
        if (nowMs() < bigUntil) {
            drawText(bigTitle, 0.5f, 0.2f, 1.1f, 4, PINK.r, PINK.g, PINK.b, 255, 1);
            if (!bigSmall.empty()) drawText(bigSmall, 0.5f, 0.275f, 0.5f, 4, 255, 255, 255, 255, 1);
        }
    }
    hudRow = askRow = askedMask = 0;          // at the end: the wheel, locked cars and stores draw before this and share the same rows and keys
    paused = !ok; busy = false;
}

bool activityStart(const char *name, void (*stop)()) {
    if (!allowed()) { toast(chaosLeft() ? "Stop the chaos first." : "Finish the mission first."); return false; }
    if (activityStop) { const auto old = activityStop; activityStop = nullptr; old(); }
    if (posed) movesMod.stop();                // you were sitting or leaning: that pose is over
    activityStop = stop; bigText(name);
    return true;
}
void activityEnd() { activityStop = nullptr; }
bool activityOn() { return activityStop; }

void hudLine(const std::string &text, Tint c) { drawText(text, 0.985f, 0.2f + 0.034f * hudRow++, 0.4f, 4, c.r, c.g, c.b, 255, 2); }
void hudBar(const char *label, float full, Tint c) {
    const float y = 0.2f + 0.034f * hudRow++, w = 0.16f * squash(), x = 0.985f - w / 2;
    full = std::clamp(full, 0.0f, 1.0f);
    drawText(label, 0.985f - w - 0.012f * squash(), y, 0.36f, 4, 240, 240, 245, 255, 2);
    smooth(x, y + 0.017f, 0.16f, 0.012f, 0.006f, DARK, 200);
    if (full > 0) smooth(0.985f - w + w * full / 2, y + 0.017f, 0.16f * full, 0.012f, 0.006f, c);
}
void bigText(const std::string &title, const std::string &small, int ms) { bigTitle = title; bigSmall = small; bigUntil = nowMs() + ms; }

bool needSix() { if (sixIsOn()) return true; toast("Turn on GTA 6 mode first."); return false; }
std::string clockOf(int s) { return std::to_string(s / 60) + (s % 60 < 10 ? ":0" : ":") + std::to_string(s % 60); }
bool loadAnim(const char *dict) {
    for (const auto end = nowMs() + 2000; !g::HAS_ANIM_DICT_LOADED(dict); frame()) { if (nowMs() > end) return false; g::REQUEST_ANIM_DICT(dict); }
    return true;
}
std::string howFar(float meters) {
    if (meters < 160) return std::to_string(static_cast<int>(meters * 0.328f) * 10) + " feet";
    const int tenths = static_cast<int>(meters / 160.9f + 0.5f);
    return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10) + " miles";
}
bool canAsk() { return !menuOpen() && !handsBusy() && !atLockedCar() && !inStore() && !phoneOpen; }
bool ask(Key key, const char *label) {
    static const char *KEYS[] = {"E", "R", "T", "G"}, *PADS[] = {"A", "X", "R3", "B"};
    static constexpr int VK[] = {'E', 'R', 'T', 'G'}, PAD[] = {201, 203, 210, 202};
    const int i = static_cast<int>(key);
    if (!canAsk() || askedMask >> i & 1) return false;           // someone else has that key this frame
    if (!posed && !activityStop && g::IS_HELP_MESSAGE_BEING_DISPLAYED()) return false;      // the game is asking something itself: gun shops, beds, doors
    askedMask |= 1 << i;
    const bool pad = onPad();
    optionRow(0.858f - 0.036f * askRow++, pad ? PADS[i] : KEYS[i], label);
    if (pad) { if (i == 0) block({18, 21, 22}); else if (i == 1) block({22, 140}); else if (i == 2) block({26, 29}); else block({45, 80, 140}); }
    else { if (i == 0) block({38, 46, 51, 86}); else if (i == 1) block({45, 80, 140}); else if (i == 2) block({245}); else block({47, 58, 113}); }
    const bool down = pad ? g::IS_DISABLED_CONTROL_PRESSED(2, PAD[i]) || g::IS_CONTROL_PRESSED(2, PAD[i]) : keyDown(VK[i]);
    const bool first = down && !wasDown[i];
    wasDown[i] = down;
    return first;
}

static int made(Stuff &s, int e) { if (e) { g::SET_ENTITY_AS_MISSION_ENTITY(e, true, true); s.things.push_back(e); } return e; }
int Stuff::ped(const char *model, Vec3 at, float heading, int type) {
    const unsigned m = joaat(model);
    if (!loadModel(m)) return 0;
    const int e = made(*this, g::CREATE_PED(type, m, at.x, at.y, at.z, heading, false, false));
    g::SET_MODEL_AS_NO_LONGER_NEEDED(m);
    return e;
}
int Stuff::car(const char *model, Vec3 at, float heading) {
    const unsigned m = joaat(model);
    if (!loadModel(m)) return 0;
    const int e = made(*this, g::CREATE_VEHICLE(m, at.x, at.y, at.z, heading, false, false, false));
    g::SET_MODEL_AS_NO_LONGER_NEEDED(m);
    if (e) g::SET_VEHICLE_ON_GROUND_PROPERLY(e, 5.0f);
    return e;
}
int Stuff::prop(const char *model, Vec3 at, bool frozen) { return prop(joaat(model), at, frozen); }
int Stuff::prop(unsigned m, Vec3 at, bool frozen) {
    if (!loadModel(m)) return 0;
    const int e = made(*this, g::CREATE_OBJECT(m, at.x, at.y, at.z, false, false, false));
    g::SET_MODEL_AS_NO_LONGER_NEEDED(m);
    if (e && frozen) g::FREEZE_ENTITY_POSITION(e, true);
    return e;
}
static int named(Stuff &s, int b, int sprite, int colour, const char *name) {
    if (!b) return 0;
    g::SET_BLIP_SPRITE(b, sprite); g::SET_BLIP_COLOUR(b, colour);
    g::BEGIN_TEXT_COMMAND_SET_BLIP_NAME("STRING"); g::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME(name); g::END_TEXT_COMMAND_SET_BLIP_NAME(b);
    s.blips.push_back(b);
    return b;
}
int Stuff::blip(Vec3 at, int sprite, int colour, const char *name, bool route) {
    const int b = named(*this, g::ADD_BLIP_FOR_COORD(at.x, at.y, at.z), sprite, colour, name);
    if (b && route) { g::SET_BLIP_ROUTE(b, true); g::SET_BLIP_ROUTE_COLOUR(b, colour); }
    return b;
}
int Stuff::blipOn(int entity, int sprite, int colour, const char *name) { return g::DOES_ENTITY_EXIST(entity) ? named(*this, g::ADD_BLIP_FOR_ENTITY(entity), sprite, colour, name) : 0; }
void Stuff::unblip(int b) { if (std::erase(blips, b) && g::DOES_BLIP_EXIST(b)) g::REMOVE_BLIP(&b); }
void Stuff::letGo(int e) { if (std::erase(things, e) && g::DOES_ENTITY_EXIST(e)) g::SET_ENTITY_AS_NO_LONGER_NEEDED(&e); }
void Stuff::drop(int e) {
    if (e && e == myCar()) return letGo(e);
    if (std::erase(things, e) && g::DOES_ENTITY_EXIST(e)) { g::SET_ENTITY_AS_MISSION_ENTITY(e, true, true); g::DELETE_ENTITY(&e); }
}
void Stuff::clear() { while (!blips.empty()) unblip(blips.back()); while (!things.empty()) drop(things.back()); }

bool alive(int ped) { return ped && g::DOES_ENTITY_EXIST(ped) && !g::IS_PED_DEAD_OR_DYING(ped, true); }
Vec3 myPlace() { return g::GET_ENTITY_COORDS(me(), false); }
bool roadNear(Vec3 at, Vec3 *out, float *heading) { return g::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(at.x, at.y, at.z, out, heading, 1, 3.0f, 0); }
Vec3 spotAway(float nearest, float farthest) {
    const Vec3 mine = myPlace(); Vec3 best = mine;
    for (int i = 0; i < 8; ++i) {
        const float turn = dice(360) * 0.01745f, d = nearest + (farthest - nearest) * dice(100) / 100.0f;
        Vec3 road; float h = 0;
        if (!roadNear(vec(mine.x + std::sin(turn) * d, mine.y + std::cos(turn) * d, mine.z), &road, &h)) continue;
        best = road;
        if (const float got = std::hypot(road.x - mine.x, road.y - mine.y); got >= nearest * 0.7f && got <= farthest * 1.3f) break;
    }
    return best;
}
std::string money(int amount) {
    std::string t = std::to_string(std::abs(amount));
    for (int i = static_cast<int>(t.size()) - 3; i > 0; i -= 3) t.insert(i, ",");
    return (amount < 0 ? "-$" : "$") + t;
}
