// GTA 6 mode: the wheel with items, one long gun and two pistols on you and the rest in your trunk, talking to people,
// six stars with witnesses and a description, crouching, and fuel. One switch turns all of it on or off. Pauses in missions.
#include "data.h"
#include "mods.h"
#include "natives.h"
#include "six.h"
#include "six_art.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <set>
#include <string_view>

static bool six, wheelOn = true, peopleOn = true, policeOn = true, fuelOn = true, carsOn = true, storesOn = true;

bool onPad() { return !g::IS_USING_KEYBOARD_AND_MOUSE(0); }
bool held(int control) { return g::IS_DISABLED_CONTROL_PRESSED(0, control) || g::IS_CONTROL_PRESSED(0, control); }
void block(std::initializer_list<int> controls) { for (int c : controls) g::DISABLE_CONTROL_ACTION(0, c, true); }
float squash() {
    static float v = 0.5625f; static unsigned long long at = 0;       // asked once a second: every bar and card needs it several times a frame
    if (nowMs() >= at) { at = nowMs() + 1000; const float a = g::GET_ASPECT_RATIO(false); v = a > 0.5f ? 1 / a : 0.5625f; }
    return v;
}

static void slab(float x, float y, float w, float h, Tint c, int a) { g::DRAW_RECT(x, y, w * squash(), h, c.r, c.g, c.b, a, false); }
// Steps of a few pixels on a 4K screen, so a full phone stays near 400 pieces a frame. Solid shapes also get a half see-through piece in every step, which the eye reads as a smooth edge.
void smooth(float x, float y, float w, float h, float r, Tint c, int a) {
    r = std::min({r, w / 2, h / 2});
    const int n = r <= 0 ? 0 : std::clamp(static_cast<int>(std::ceil(r * 330)), 1, 9);
    const auto in = [&](float i) { return r * (1 - std::cos(i / n * 1.5707963f)); };                       // from the side, at this part of the curve
    const auto down = [&](float i) { return r * (1 - std::sin(i / n * 1.5707963f)); };                     // and from the top
    if (a >= 255) {
        for (int i = 0; i < n; ++i) slab(x, y, w - 2 * in(static_cast<float>(i)), h - 2 * down(i + 1.0f), c, 120);
        for (int i = 0; i <= n; ++i) slab(x, y, w - 2 * (n ? in(static_cast<float>(i)) : 0), h - 2 * (n ? down(static_cast<float>(i)) : 0), c, a);
        return;
    }
    slab(x, y, w - 2 * r, h, c, a);            // see-through: slices side by side, so none is painted twice
    for (int i = 0; i < n; ++i) {
        const float from = in(static_cast<float>(i)), wide = in(i + 1.0f) - from, tall = h - 2 * down(i + 0.5f);
        for (const float side : {-1.0f, 1.0f}) slab(x + side * (w / 2 - from - wide / 2) * squash(), y, wide, tall, c, a);
    }
}
void taper(float x, float y, float w, float h, float to, Tint c, int a) {
    const int n = std::clamp(static_cast<int>(std::ceil(h * 330)), 3, 9);
    for (int i = 0; i < n; ++i) {
        const float top = w + (to - w) * i / n, low = w + (to - w) * (i + 1) / n, at = y - h / 2 + h * (i + 0.5f) / n;
        if (a >= 255) slab(x, at, std::max(top, low), h / n, c, 120);
        slab(x, at, a >= 255 ? std::min(top, low) : (top + low) / 2, h / n, c, a);
    }
}

// A star is a stack of rows.
static void star(float x, float y, float r, Tint c, int a) {
    static constexpr int ROWS = 15;
    static const auto SPANS = [] {              // where each row of a five-pointed star starts and ends, worked out once
        std::array<std::vector<std::pair<float, float>>, ROWS> rows;
        float px[10], py[10];
        for (int i = 0; i < 10; ++i) { const float a_ = i * 0.6283185f, r_ = i % 2 ? 0.42f : 1.0f; px[i] = std::sin(a_) * r_; py[i] = -std::cos(a_) * r_; }
        for (int row = 0; row < ROWS; ++row) {
            const float y_ = -1 + (row + 0.5f) * 1.81f / ROWS;
            std::vector<float> cross;
            for (int i = 0; i < 10; ++i) { const int j = (i + 1) % 10; if ((py[i] > y_) != (py[j] > y_)) cross.push_back(px[i] + (y_ - py[i]) / (py[j] - py[i]) * (px[j] - px[i])); }
            std::sort(cross.begin(), cross.end());
            for (size_t i = 0; i + 1 < cross.size(); i += 2) rows[row].emplace_back(cross[i], cross[i + 1]);
        }
        return rows;
    }();
    const float h = 1.81f / ROWS * r, wide = squash();
    for (int row = 0; row < ROWS; ++row)
        for (const auto &[from, to] : SPANS[row]) {
            const float at = x + (from + to) / 2 * r * wide, y_ = y - r + (row + 0.5f) * h;
            if (a >= 255) slab(at, y_, (to - from) * r + h * 0.9f, h, c, 110);      // the soft edge
            slab(at, y_, (to - from) * r, h, c, a);
        }
}

// ---- Guns: what's on you, and what's in the trunk. Nothing is ever taken away, it just isn't on the wheel.
// The game's own weapon pictures, by the names its scripts use. Newer guns have none, so they get the closest shape.
static constexpr const char *ICONS = "mpkillquota";
static constexpr struct { const char *gun, *icon; } ICON[] = {
    {"advancedrifle", "rifle_advanced"}, {"appistol", "pistol_ap"}, {"assaultrifle", "rifle_assault"}, {"assaultshotgun", "shotgun_assault"},
    {"assaultsmg", "smg_assault"}, {"battleaxe", "battle_axe"}, {"battlerifle", "heavy_rifle"}, {"bullpupshotgun", "shotgun_bullpup"}, {"bzgas", "thrown_bz_gas"},
    {"candycane", "nightstick"}, {"carbinerifle", "rifle_carbine"}, {"ceramicpistol", "snspistol"}, {"combatmg", "lmg_combat"}, {"combatpistol", "pistol_combat"},
    {"combatshotgun", "shotgun_assault"}, {"emplauncher", "compact_grenade_launcher"}, {"compactlauncher", "compact_grenade_launcher"}, {"doubleaction", "revolver"},
    {"strickler", "smg_assault"}, {"fertilizercan", "jerry_can"}, {"flaregun", "flare_gun"}, {"fireextinguisher", "thrown_bz_gas"}, {"acidpackage", "thrown_bz_gas"}, {"grenade", "thrown_grenade"}, {"grenadelauncher", "heavy_grenade_launcher"},
    {"hazardcan", "jerry_can"}, {"heavyrifle", "heavy_rifle"}, {"heavysniper", "sniper_heavy"}, {"petrolcan", "jerry_can"}, {"mg", "lmg"}, {"microsmg", "smg_micro"},
    {"militaryrifle", "rifle_advanced"}, {"minismg", "mini_smg"}, {"minigun", "heavy_minigun"}, {"navyrevolver", "revolver"}, {"gadgetpistol", "marksmanpistol"},
    {"pistol50", "pistol_50"}, {"poolcue", "pool_cue"}, {"precisionrifle", "sniper"}, {"proxmine", "proximine"}, {"pumpshotgun", "shotgun_pump"},
    {"railgunxm3", "railgun"}, {"rpg", "heavy_rpg"}, {"sawnoffshotgun", "shotgun_sawnoff"}, {"tacticalrifle", "rifle_carbine"}, {"sniperrifle", "sniper"},
    {"snowlauncher", "compact_grenade_launcher"}, {"stickybomb", "thrown_sticky"}, {"stone_hatchet", "hatchet"}, {"autoshotgun", "automatic_shotgun"},
    {"tecpistol", "machinepistol"}, {"smokegrenade", "thrown_bz_gas"}, {"stunrod", "nightstick"}, {"raycarbine", "programmable_ar"}, {"raypistol", "stungun"},
    {"rayminigun", "heavy_minigun"}, {"pistolxm3", "pistol"}};
static std::string iconFor(std::string_view model) {
    model.remove_prefix(std::min(model.size(), std::string_view("weapon_").size()));
    if (model.ends_with("_mk2")) model.remove_suffix(4);
    for (const auto &i : ICON) if (model == i.gun) return std::string("weapon_") + i.icon;
    return "weapon_" + std::string(model);
}
enum Group { Side, Long, Melee, Thrown };
struct Mine { unsigned hash; const char *name; Group group; std::string icon; };
static const std::vector<Mine> &allGuns() {
    static const std::vector<Mine> all = [] {
        static constexpr const char *SIDE[] = {"pistol", "revolver", "weapon_doubleaction", "weapon_stungun", "weapon_flaregun"};
        static constexpr const char *MELEE[] = {"dagger", "_bat", "battleaxe", "bottle", "candycane", "crowbar", "flashlight", "golfclub", "hammer", "hatchet", "knife", "knuckle", "machete", "nightstick", "wrench", "poolcue", "switchblade", "stunrod"};
        static constexpr const char *THROWN[] = {"acidpackage", "_ball", "bzgas", "can", "fireextinguisher", "weapon_flare", "weapon_grenade", "molotov", "pipebomb", "proxmine", "weapon_snowball", "stickybomb", "smokegrenade"};
        const auto any = [](std::string_view name, const auto &words) { return std::any_of(std::begin(words), std::end(words), [&](const char *w) { return name.find(w) != std::string_view::npos; }); };
        std::vector<Mine> made;
        for (const Gun &gun : GUNS) {
            const std::string_view n = gun.model;
            const Group group = n == "weapon_grenadelauncher" ? Long : any(n, SIDE) ? Side : any(n, MELEE) ? Melee : any(n, THROWN) ? Thrown : Long;
            made.push_back({joaat(gun.model), gun.name, group, iconFor(gun.model)});
        }
        return made;
    }();
    return all;
}
static const Mine *gunBy(unsigned hash) { for (const Mine &m : allGuns()) if (m.hash == hash) return &m; return nullptr; }
static constexpr int SLOTS = 6;
static constexpr Group SLOT[SLOTS] = {Side, Side, Long, Thrown, Melee, Thrown};
static constexpr int BACK = 2;                 // the slot of the only long gun
struct Loadout { unsigned gun[SLOTS]{}; };
static std::map<unsigned, Loadout> loadouts;   // one for each character
static Loadout &onMe() { return loadouts[g::GET_ENTITY_MODEL(me())]; }
static bool have(unsigned hash) { return g::HAS_PED_GOT_WEAPON(me(), hash, false); }
static bool carried(const Loadout &l, unsigned hash) { return std::find(std::begin(l.gun), std::end(l.gun), hash) != std::end(l.gun); }
static void hold(unsigned hash) { g::SET_CURRENT_PED_WEAPON(me(), hash, true); }
static const unsigned FIST = joaat("weapon_unarmed");

static void carry(Loadout &l, const Mine &gun) {       // into an empty slot, else in place of the one in your hand
    const unsigned now = g::GET_SELECTED_PED_WEAPON(me());
    int into = -1;
    for (int i = 0; i < SLOTS; ++i) if (SLOT[i] == gun.group && (into < 0 || !l.gun[i] || (l.gun[into] && l.gun[i] == now))) into = i;
    l.gun[into] = gun.hash;
}
static unsigned inUse, before;                  // the gun in your hand and the one before it, for tapping the wheel
static const char *goodFor(const Mine &m) {
    const auto is = [&](const char *w) { return m.icon.find(w) != std::string::npos; };
    if (is("stungun")) return "Drops people without killing.";
    if (m.group == Melee) return "Quiet, but you have to get close.";
    if (is("rpg") || is("launcher") || is("railgun") || is("sticky") || is("proximine") || is("grenade") || is("pipebomb")) return "For cars and crowds.";
    if (m.group == Thrown) return "Throw it and stand back.";
    if (is("shotgun")) return "Hits hard up close.";
    if (is("sniper")) return "For long shots.";
    if (is("smg") || is("machinepistol")) return "Fast fire, good from a car.";
    if (is("lmg") || is("minigun") || is("_mg")) return "Lots of bullets, slow to move.";
    return m.group == Side ? "Quick to draw." : "Good at any range.";
}
static void checkGuns() {
    static unsigned long long next = 0;
    if (nowMs() < next) return;
    next = nowMs() + 400;
    Loadout &l = onMe();
    unsigned now = g::GET_SELECTED_PED_WEAPON(me());
    const Mine *picked = now != FIST && !carried(l, now) ? gunBy(now) : nullptr;                         // you just got it
    for (unsigned &gun : l.gun) if (gun && !have(gun)) gun = 0;
    if (picked && (picked->group != Long || !l.gun[BACK])) carry(l, *picked);
    else if (picked) {                         // a second long gun can only come out of the trunk
        static unsigned told = 0;
        if (told != now) { told = now; toast(std::string(picked->name) + " is in your trunk. Swap long guns there."); }
        now = myCar() ? (l.gun[0] ? l.gun[0] : FIST) : carried(l, inUse) ? inUse : l.gun[BACK];
        hold(now);
    }
    std::vector<unsigned> longs;               // empty slots take something you own: any long gun, else the first that fits
    for (const Mine &m : allGuns()) {
        int empty = -1;
        for (int i = SLOTS - 1; i >= 0; --i) if (!l.gun[i] && SLOT[i] == m.group) empty = i;
        if (empty < 0 || carried(l, m.hash) || !have(m.hash)) continue;
        if (empty == BACK) longs.push_back(m.hash); else l.gun[empty] = m.hash;
    }
    if (!longs.empty()) l.gun[BACK] = longs[dice(static_cast<int>(longs.size()))];
    if (now != inUse) { before = inUse; inUse = now; }
}
// The long gun you're not holding hangs on your back. The game has no such thing, so it's a copy of the gun fixed to your spine.
bool wearingBag;
static Stuff onBack;
static void backTick() {
    static unsigned long long next = 0; static unsigned shown = 0; static int owner = 0; static bool bag = false;
    if (nowMs() < next) return;
    next = nowMs() + 100;
    unsigned gun = onMe().gun[BACK];
    if (gun && (myCar() || g::GET_SELECTED_PED_WEAPON(me()) == gun)) gun = 0;
    const bool there = !onBack.things.empty() && g::DOES_ENTITY_EXIST(onBack.things[0]);
    if (gun == shown && owner == me() && bag == wearingBag && (there || !gun)) return;
    onBack.clear(); shown = 0; owner = me(); bag = wearingBag;
    if (!gun) return;
    std::string name;                          // the magazine is a model of its own
    for (const Gun &g_ : GUNS) if (joaat(g_.model) == gun) name = std::string(g_.model).substr(7);
    const unsigned model = g::GET_WEAPONTYPE_MODEL(gun), clip = g::GET_WEAPON_COMPONENT_TYPE_MODEL(joaat(("component_" + name + "_clip_01").c_str()));
    if (!g::IS_MODEL_VALID(model)) { shown = gun; return; }
    const bool mags = clip && g::IS_MODEL_VALID(clip);
    if (!g::HAS_MODEL_LOADED(model)) return g::REQUEST_MODEL(model);               // next time round
    if (mags && !g::HAS_MODEL_LOADED(clip)) return g::REQUEST_MODEL(clip);
    const int obj = onBack.prop(model, myPlace(), false);
    if (!obj) return;
    shown = gun;
    g::ATTACH_ENTITY_TO_ENTITY(obj, me(), g::GET_PED_BONE_INDEX(me(), 24816), 0.075f, bag ? -0.32f : -0.15f, -0.02f, 0, 165, 0, false, false, false, false, 2, true, 0);
    if (const int at = mags ? g::GET_ENTITY_BONE_INDEX_BY_NAME(obj, "WAPClip") : -1; at >= 0)
        if (const int mag = onBack.prop(clip, myPlace(), false)) g::ATTACH_ENTITY_TO_ENTITY(mag, obj, at, 0, 0, 0, 0, 0, 0, false, false, false, false, 2, true, 0);
}
static Vec3 behind(int car);
static int trunkCar() {                        // the car whose trunk you're standing at
    if (myCar()) return 0;
    const int car = g::GET_PLAYERS_LAST_VEHICLE();
    if (!car || !g::DOES_ENTITY_EXIST(car)) return 0;
    return apart(g::GET_ENTITY_COORDS(me(), false), behind(car)) < 1.9f ? car : 0;
}
static int walking, opened;                     // the car you're walking round to, and the one whose trunk we opened
static unsigned long long walkUntil;
static Vec3 behind(int car) {
    Vec3 low, high;
    g::GET_MODEL_DIMENSIONS(g::GET_ENTITY_MODEL(car), &low, &high);
    return g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car, 0, low.y - 0.5f, 0);
}
static Page &trunkPage() {
    static Page p;
    p.title = "Trunk"; p.empty = "";
    if (!p.open) p.open = [](Page &page) {
        page.items.clear();
        static constexpr const char *KIND[] = {"Pistol", "Long gun", "Melee", "Thrown"};
        const Loadout &l = onMe();
        for (Group group : {Side, Long, Melee, Thrown}) for (const Mine &m : allGuns()) if (m.group == group && !carried(l, m.hash) && have(m.hash)) {
            page.items.push_back(action(m.name, "Take it. The one it replaces goes in the trunk.", [&m] {
                if (!trunkCar()) return toast("Stand at your car's trunk.");
                carry(onMe(), m); hold(m.hash); toast(std::string(m.name) + " is on you now.");
            }));
            page.items.back().tag = KIND[group];
        }
    };
    return p;
}
static void openTrunk(int car) { g::SET_VEHICLE_DOOR_OPEN(car, 5, false, false); opened = car; menuShow(trunkPage()); }
static void walkStop() { if (walking) g::CLEAR_PED_TASKS(me()); walking = 0; }
static void trunkTick() {
    if (opened && !walking && !menuOpen()) { if (g::DOES_ENTITY_EXIST(opened)) g::SET_VEHICLE_DOOR_SHUT(opened, 5, false); opened = 0; }
    if (!walking) return;
    const bool steering = std::abs(g::GET_DISABLED_CONTROL_NORMAL(0, 30)) > 0.5f || std::abs(g::GET_DISABLED_CONTROL_NORMAL(0, 31)) > 0.5f;
    if (steering || menuOpen() || myCar() || nowMs() > walkUntil || !g::DOES_ENTITY_EXIST(walking)) return walkStop();      // your stick wins
    if (trunkCar() != walking) return;
    const int car = walking;
    walkStop(); openTrunk(car);
}

// ---- Items
enum What { Pills, Shot, Armor, Snack, Smoke, Helmet, Binoculars, FuelCan, ITEMS };
static constexpr struct { const char *name, *hint; int most; } ITEM[ITEMS] = {
    {"Painkillers", "Half your health back", 3}, {"Energy shot", "Fills your special ability", 3}, {"Body armor", "Full armor", 2}, {"Snack", "A little health", 5},
    {"Cigarette", "Light one up", 9}, {"Helmet", "Hides your face from police", 0}, {"Binoculars", "Look far away", 0}, {"Fuel can", "A quarter tank for your car", 2}};
static int left_[ITEMS];
static std::map<int, float> tanks;             // fuel in each car, 0 to 1
static int lastCar;
static void heal(float part) { const int most = g::GET_ENTITY_MAX_HEALTH(me()); g::SET_ENTITY_HEALTH(me(), std::min(most, g::GET_ENTITY_HEALTH(me()) + static_cast<int>((most - 100) * part)), 0, 0); }
bool play(int ped, const char *dict, const char *name, int flag, int ms) {
    if (!g::HAS_ANIM_DICT_LOADED(dict)) { g::REQUEST_ANIM_DICT(dict); return false; }
    g::TASK_PLAY_ANIM(ped, dict, name, 8, -8, ms, flag, 0, false, false, false);
    return true;
}
static void nope(const char *why) { g::PLAY_SOUND_FRONTEND(-1, "ERROR", "HUD_FRONTEND_DEFAULT_SOUNDSET", false); toast(why); }
static bool wheel_open();
static int using_ = -1, startHealth; static unsigned long long useAt, useEnds;
static const char *useDict() { return using_ == Armor ? "clothingtie" : "mp_player_inteat@burger"; }
static const char *useClip() { return using_ == Armor ? "try_tie_positive_a" : "mp_player_int_eat_burger"; }
static void useStop(bool finished) {
    if (using_ < 0) return;
    g::STOP_ANIM_TASK(me(), useDict(), useClip(), 2);
    if (!finished) ++left_[using_];
    else if (using_ == Armor) g::SET_PED_ARMOUR(me(), 100);
    else heal(using_ == Pills ? 0.5f : 0.15f);
    using_ = -1;
}
static bool inScene;                           // smoking or looking through binoculars, until you move
static void sceneEnd() { if (inScene) { inScene = false; if (!posed) g::CLEAR_PED_TASKS(me()); } }
static void useTick() {
    if (inScene && (std::abs(g::GET_DISABLED_CONTROL_NORMAL(0, 30)) > 0.3f || std::abs(g::GET_DISABLED_CONTROL_NORMAL(0, 31)) > 0.3f || held(22) || held(24) || held(25))) sceneEnd();
    if (using_ < 0) return;
    const auto t = nowMs();
    if (myCar() != 0 && using_ == Armor) return useStop(false);
    if (g::IS_PED_RAGDOLL(me()) || g::IS_PED_SHOOTING(me()) || g::IS_PED_IN_MELEE_COMBAT(me()) || held(21) || held(24) || held(25) || g::GET_ENTITY_HEALTH(me()) < startHealth) {
        useStop(false); return toast("Interrupted. You still have it.");
    }
    if (t >= useEnds) return useStop(true);
    if (!g::IS_ENTITY_PLAYING_ANIM(me(), useDict(), useClip(), 3)) play(me(), useDict(), useClip(), 49);
    if (!wheel_open()) hudBar(ITEM[using_].name, (t - useAt) / static_cast<float>(useEnds - useAt));
}
static void useItem(int i) {
    if (using_ >= 0 && (i == Pills || i == Snack || i == Armor || i == Shot)) return;      // one thing at a time
    if (ITEM[i].most && !left_[i]) return nope("None left. You get more every day in the game.");
    if ((i == Pills || i == Snack) && g::GET_ENTITY_HEALTH(me()) >= g::GET_ENTITY_MAX_HEALTH(me())) return nope("Your health is already full.");
    if (i == Armor && g::GET_PED_ARMOUR(me()) >= 100) return nope("Your armor is already full.");
    switch (i) {
    case Pills: case Snack: case Armor:
        using_ = i; useAt = nowMs(); useEnds = useAt + (i == Armor ? 2600 : 1800); startHealth = g::GET_ENTITY_HEALTH(me());
        play(me(), useDict(), useClip(), 49); break;
    case Shot: g::SPECIAL_ABILITY_FILL_METER(g::PLAYER_ID(), true, 0); play(me(), "mp_player_intdrink", "loop_bottle", 49, 1600); break;
    case Smoke: case Binoculars:
        if (myCar()) return nope("Get out of the car first.");
        g::TASK_START_SCENARIO_IN_PLACE(me(), i == Smoke ? "WORLD_HUMAN_SMOKING" : "WORLD_HUMAN_BINOCULARS", 0, true); inScene = true; break;
    case Helmet: if (g::IS_PED_WEARING_HELMET(me())) g::REMOVE_PED_HELMET(me(), false); else g::GIVE_PED_HELMET(me(), false, 4096, -1); break;
    case FuelCan:
        if (!lastCar || !g::DOES_ENTITY_EXIST(lastCar) || distanceTo(lastCar) > 5) return nope("Stand next to your car.");
        if (tanks[lastCar] > 0.99f) return nope("The tank is already full.");
        tanks[lastCar] = std::min(1.0f, tanks[lastCar] + 0.25f); toast("A quarter tank more."); break;
    }
    if (ITEM[i].most) --left_[i];
}

// ---- The car page of the wheel
enum Part { Engine, Lights, Hazards, LeftSignal, RightSignal, Trunk, Hood, Roof, PARTS };
static constexpr const char *PART[PARTS] = {"Engine", "Headlights", "Hazard lights", "Left signal", "Right signal", "Trunk", "Hood", "Roof"};
int blinking; static int lights;                   // blinking: 1 left, 2 right, 3 both
static bool engineOff;
static void door(int car, int which) { if (g::GET_VEHICLE_DOOR_ANGLE_RATIO(car, which) > 0.1f) g::SET_VEHICLE_DOOR_SHUT(car, which, false); else g::SET_VEHICLE_DOOR_OPEN(car, which, false, false); }
static void usePart(int car, int part) {
    switch (part) {
    case Engine: engineOff = !engineOff; g::SET_VEHICLE_ENGINE_ON(car, !engineOff, false, engineOff); break;
    case Lights: lights = (lights + 1) % 3; g::SET_VEHICLE_LIGHTS(car, lights); toast(lights == 0 ? "Headlights automatic." : lights == 1 ? "Headlights off." : "Headlights on."); break;
    case Hazards: case LeftSignal: case RightSignal: {
        const int want = part == Hazards ? 3 : part == LeftSignal ? 1 : 2;
        blinking = blinking == want ? 0 : want;
        g::SET_VEHICLE_INDICATOR_LIGHTS(car, 1, blinking & 1); g::SET_VEHICLE_INDICATOR_LIGHTS(car, 0, blinking & 2); break;
    }
    case Trunk: door(car, 5); break;
    case Hood: door(car, 4); break;
    case Roof:
        if (!g::IS_VEHICLE_A_CONVERTIBLE(car, false)) return nope("This roof doesn't open.");
        if (g::GET_CONVERTIBLE_ROOF_STATE(car) == 0) g::LOWER_CONVERTIBLE_ROOF(car, false); else g::RAISE_CONVERTIBLE_ROOF(car, false);
    }
}

// ---- The wheel. Hold Tab or LB, point at something, let go. The game keeps running behind it.
static struct { bool open = false; int tab = 0, pick = -1; float x = 0, y = 0; } wheel;
static unsigned long long openedAt, pickedAt;
static bool wheel_open() { return wheel.open; }
static float ease(unsigned long long since, int ms = 120) {     // 0 to 1, quick at first
    const auto t = nowMs();
    const float left = 1 - std::clamp(t > since ? (t - since) / static_cast<float>(ms) : 0.0f, 0.0f, 1.0f);
    return 1 - left * left;
}
enum Tab { GunTab, ItemTab, CarTab };
static const char *const TABS[] = {"WEAPONS", "ITEMS", "VEHICLE"};
void click(const char *name) { g::PLAY_SOUND_FRONTEND(-1, name, "HUD_FRONTEND_DEFAULT_SOUNDSET", false); }

static constexpr int WHERE[8] = {1, 2, 0, 7, 3, 4, 5, 6};         // clockwise from the top: which gun slot, 0 empty hands, 7 the trunk
static void wheelChoose() {
    if (wheel.pick < 0) return;
    if (wheel.tab == ItemTab) return useItem(wheel.pick);
    if (wheel.tab == CarTab) { if (const int car = myCar()) usePart(car, wheel.pick); return; }
    const int i = WHERE[wheel.pick];
    if (i == 0) return hold(FIST);
    if (i == 7) {
        const int car = trunkCar();
        if (car) return openTrunk(car);
        const int mine = g::GET_PLAYERS_LAST_VEHICLE();
        if (myCar() || !mine || !g::DOES_ENTITY_EXIST(mine)) return nope("Stand at your car's trunk to swap guns.");
        const Vec3 at = behind(mine);
        if (apart(g::GET_ENTITY_COORDS(me(), false), at) > 4) return nope("Stand at your car's trunk to swap guns.");
        walking = mine; walkUntil = nowMs() + 6000;
        g::TASK_FOLLOW_NAV_MESH_TO_COORD(me(), at.x, at.y, at.z, 1, 6000, 0.4f, 0, g::GET_ENTITY_HEADING(mine));
        return;
    }
    if (const unsigned gun = onMe().gun[i - 1]) hold(gun);
    else nope("Nothing in that slot yet.");
}
// The look follows GTA 6's: see-through cards in a ring, the picked one bright with a white edge, names only in the middle.
static constexpr Tint STRIP{40, 38, 46}, TEAL{37, 209, 185}, NAVY{25, 28, 45}, INK{30, 30, 35};
static float acrossK;                          // keeps shapes right on wide screens
static float mid(float u) { return 0.5f + (u - 0.5f) * acrossK; }
static float fromLeft(float u) { return u * acrossK; }
static float fromRight(float u) { return 1 - (1 - u) * acrossK; }
static void rect(float x, float y, float w, float h, Tint c, int a) { g::DRAW_RECT(x, y, w * acrossK, h, c.r, c.g, c.b, a, false); }
static void soft(float x, float y, float w, float h, float r, Tint c, int a) { smooth(x, y, w * 1.7778f, h, r, c, a); }      // the same with round corners
static void label(const std::string &t, float x, float y, float size, int shade, int align = 1) { drawText(t, x, y - size * 0.0385f, size, 4, shade, shade, shade, 255, align); }     // y is its middle
static void drawArt(const Art &bits, float x, float y, float h, int a) { for (const Bit &b : bits) smooth(x + b.x * h * squash(), y + b.y * h, b.w * h, b.h * h, b.r * h, b.c, a); }
static bool picture(const std::string &icon, float x, float y, float h) {               // false until the game has loaded them
    if (!g::HAS_STREAMED_TEXTURE_DICT_LOADED(ICONS)) { g::REQUEST_STREAMED_TEXTURE_DICT(ICONS, false); return false; }
    g::DRAW_SPRITE(ICONS, icon.c_str(), x, y, 2 * h * squash(), h, 0, 255, 255, 255, 255, false, 0);      // twice as wide as tall
    return true;
}
static std::string upper(std::string s) { for (char &c : s) if (c >= 'a' && c <= 'z') c -= 32; return s; }
static void ammoText(unsigned gun, float x, float y, float size) {                       // in the gun, then the rest a little darker
    int in = 0;
    g::GET_AMMO_IN_CLIP(me(), gun, &in);
    const std::string a = std::to_string(in), b = std::to_string(std::max(0, g::GET_AMMO_IN_PED_WEAPON(me(), gun) - in));
    const float split = x + (static_cast<float>(a.size()) - static_cast<float>(b.size())) * 0.0075f * size * acrossK;
    label(a, split - 0.002f * acrossK, y, size, 255, 2); label(b, split + 0.002f * acrossK, y, size, 200, 0);
}
static void tabs(int count) {
    static constexpr float WIDE[] = {0.064f, 0.047f, 0.060f};
    float all = 0.003f * (count - 1);
    for (int t = 0; t < count; ++t) all += WIDE[t];
    float x = 0.5f - all / 2;
    soft(mid(0.5f), 0.064f, 0.015f, 0.022f, 0.005f, WHITE, 255); label(onPad() ? "RB" : "E", mid(0.5f), 0.064f, 0.3f, 30);
    for (int t = 0; t < count; ++t) {
        const bool on = t == wheel.tab;
        for (int i = 0; i < 4; ++i) {          // edges between tabs lean like a slash
            const float lean = (1.5f - i) * 0.0011f, l = x + (t ? lean : 0), r = x + WIDE[t] + (t < count - 1 ? lean : 0);
            rect(mid((l + r) / 2), 0.0884f + 0.00775f * (i + 0.5f), r - l, 0.00775f, on ? Tint{255, 255, 255} : NAVY, on ? 255 : 190);
        }
        label(TABS[t], mid(x + WIDE[t] / 2), 0.1039f, 0.36f, on ? INK.r : 255);
        x += WIDE[t] + 0.003f;
    }
}
static void corners() {                        // health top left, money top right, quick use bottom left
    const int most = g::GET_ENTITY_MAX_HEALTH(me());
    const float health = std::clamp((g::GET_ENTITY_HEALTH(me()) - 100) / std::max(1.0f, most - 100.0f), 0.0f, 1.0f);
    static float fullBreath = 1;               // the game only says how many seconds of sprint are left, so the most we've seen is full
    const float seconds = g::GET_PLAYER_SPRINT_TIME_REMAINING(g::PLAYER_ID());
    fullBreath = std::max(fullBreath, seconds);
    const float breath = std::clamp(seconds / fullBreath, 0.0f, 1.0f), armor = std::clamp(g::GET_PED_ARMOUR(me()) / 100.0f, 0.0f, 1.0f);
    const struct { float y, part, length; Tint c; } BARS[] = {{0.040f, health, 0.111f, {244, 170, 198}}, {0.072f, breath, 0.081f, {113, 232, 212}}, {0.103f, armor, 0.069f, {159, 135, 255}}};
    for (const auto &b : BARS) {
        soft(fromLeft(0.021f), b.y, 0.0125f, 0.022f, 0.006f, {24, 22, 30}, 220); soft(fromLeft(0.021f), b.y, 0.0055f, 0.0098f, 0.0049f, b.c, 255);
        soft(fromLeft(0.031f + b.length / 2), b.y, b.length, 0.012f, 0.006f, {20, 20, 26}, 130);
        if (b.part > 0) soft(fromLeft(0.031f + b.length * b.part / 2), b.y, b.length * b.part, 0.012f, 0.006f, b.c, 255);
    }
    const float y = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) ? 0.112f : 0.043f;
    soft(fromRight(0.977f), y, 0.011f, 0.013f, 0.003f, {92, 200, 104}, 255); soft(fromRight(0.977f), y, 0.0034f, 0.006f, 0.003f, {24, 22, 30}, 255); label(money(cashNow()), fromRight(0.966f), y, 0.52f, 255, 2);
    for (int i : {0, 1}) {
        const float x = fromLeft(i ? 0.1115f : 0.0465f);
        rect(x, 0.858f, 0.055f, 0.068f, {34, 34, 34}, 190); rect(x, 0.907f, 0.055f, 0.030f, {38, 32, 46}, 230);
        drawArt(art::ITEMS[i], x, 0.857f, 0.052f, left_[i] ? 255 : 90);
        label(std::to_string(left_[i]), x - 0.007f * acrossK, 0.907f, 0.38f, 255); soft(x + 0.007f * acrossK, 0.907f, 0.006f, 0.0105f, 0.00525f, i ? Tint{255, 196, 60} : Tint{244, 150, 190}, 255);
        soft(x, 0.957f, 0.017f, 0.030f, 0.006f, WHITE, 255); label(onPad() ? (i ? "Y" : "X") : (i ? "2" : "1"), x, 0.957f, 0.36f, 30);
    }
}
static void wheelDraw() {
    static constexpr float CX[8] = {0.5f, 0.62f, 0.65f, 0.62f, 0.5f, 0.38f, 0.35f, 0.38f}, CY[8] = {0.231f, 0.325f, 0.485f, 0.643f, 0.729f, 0.643f, 0.485f, 0.325f};
    static constexpr const char *ROLE[] = {"SIDEARM", "SIDEARM", "SIDEARM", "LONG GUN", "EXPLOSIVES", "MELEE", "EXPLOSIVES", "VEHICLE"};
    static constexpr const char *KIND[] = {"HEALTH", "ENERGY", "ARMOR", "FOOD", "SMOKES", "HEADWEAR", "GEAR", "VEHICLE"};
    acrossK = 1.7778f * squash();
    g::DRAW_RECT(0.5f, 0.5f, 1, 1, 0, 0, 0, 115, false);
    tabs(myCar() ? 3 : 2);
    corners();
    std::string title, role, note;
    const int car = trunkCar();
    const float in = 0.88f + 0.12f * ease(openedAt), grow = ease(pickedAt);
    for (int i = 0; i < 8; ++i) {              // slots are drawn even when empty, with a plus
        const bool on = i == wheel.pick;
        const float x = mid(0.5f + (CX[i] - 0.5f) * in), y = 0.48f + (CY[i] - 0.48f) * in, w = on ? 0.098f + 0.006f * grow : 0.098f, h = on ? 0.112f + 0.009f * grow : 0.112f, strip = y + h / 2 - 0.015f, icon = y - 0.014f;
        const int what = WHERE[i];
        const Mine *m = wheel.tab == GunTab && what >= 1 && what <= SLOTS && onMe().gun[what - 1] ? gunBy(onMe().gun[what - 1]) : nullptr;
        if (on) for (int s = 0; s < 10; ++s) rect(x, y - h / 2 + h / 10 * (s + 0.5f), w, h / 10, {255, 255, 255}, 122 - s * 7);
        else rect(x, y, w, h, {78, 78, 84}, 112);
        const auto glow = [&](float from, float step, Tint c) { for (int s = 0; s < 9; ++s) rect(x, from + step * (s + 0.5f), w * 0.94f * std::sqrt(1 - (s + 0.5f) * (s + 0.5f) / 81), std::abs(step), c, 175 - s * 19); };
        if (wheel.tab == ItemTab) {
            drawArt(art::ITEMS[i], x, icon, 0.05f, ITEM[i].most && !left_[i] ? 90 : 255);
            rect(x, strip, w - (on ? 0.004f : 0), 0.030f, STRIP, 230);
            label(ITEM[i].most ? std::to_string(left_[i]) : i == Helmet ? (g::IS_PED_WEARING_HELMET(me()) ? "ON" : "OFF") : "USE", x, strip, 0.4f, 255);
            if (on) { title = ITEM[i].name; role = KIND[i]; note = ITEM[i].hint; }
        } else if (wheel.tab == CarTab) {
            drawArt(art::PARTS[i], x, y, 0.05f, 255);
            if (on) { title = PART[i]; role = "VEHICLE"; }
        } else if (what == 7) {
            drawArt(art::PARTS[Trunk], x, y, 0.05f, car ? 255 : 110);
            if (on) { title = "Trunk"; role = ROLE[7]; note = car ? "Swap what you carry" : "Stand at your car's trunk"; }
        } else if (what == 0) {
            glow(y - h / 2 + 0.004f, 0.0025f, {225, 121, 155});
            if (!picture("weapon_unarmed", x, y, 0.055f)) label("FISTS", x, y, 0.36f, 255);
            if (on) { title = "Unarmed"; role = ROLE[0]; }
        } else if (m) {
            if (m->group == Side || m->group == Long) glow(strip - 0.015f, -0.0025f, TEAL);
            if (!picture(m->icon, x, icon, 0.055f)) label(upper(m->name), x, icon, 0.3f, 255);     // its name until the pictures are loaded
            if (m->group != Melee) {
                rect(x, strip, w - (on ? 0.004f : 0), 0.030f, STRIP, 230);
                if (m->group == Thrown) label(std::to_string(g::GET_AMMO_IN_PED_WEAPON(me(), m->hash)), x, strip, 0.4f, 255); else ammoText(m->hash, x, strip, 0.4f);
            }
            if (on) { title = m->name; role = ROLE[what]; note = m->group != Melee && !g::GET_AMMO_IN_PED_WEAPON(me(), m->hash) ? "Out of ammo." : goodFor(*m); }
        } else {
            rect(x, y, 0.0085f, 0.0015f, {200, 200, 200}, 180); rect(x, y, 0.0009f, 0.015f, {200, 200, 200}, 180);
            if (on) { title = "Empty"; role = ROLE[what]; }
        }
        if (on) for (float side : {-1.0f, 1.0f}) { rect(x, y + side * (h / 2 - 0.0018f), w, 0.0036f, {255, 255, 251}, 255); rect(x + side * (w / 2 - 0.001f) * acrossK, y, 0.002f, h, {255, 255, 251}, 255); }
    }
    if (title.empty()) return;
    label(upper(title), mid(0.5f), 0.467f, title.size() > 18 ? 0.42f : 0.5f, 255); label(role, mid(0.5f), 0.5f, 0.38f, 190);
    if (!note.empty()) label(note, mid(0.5f), 0.53f, 0.3f, 160);
}
static void wheelClose(bool choose) {
    if (!wheel.open) return;
    wheel.open = false;
    g::TRIGGER_SCREENBLUR_FADE_OUT(150);
    if (choose) wheelChoose();
}
static void wheelTick() {
    static Press next, more, less;
    const int car = myCar();
    const bool pad = onPad();
    block({12, 13, 14, 15, 16, 17, 37, 157, 158, 159, 160, 161, 162, 163, 164, 165});     // the game's own wheel and number keys
    checkGuns();
    // A controller aims with LB in a car, so there it's hold D-pad left and push the right stick up.
    static bool viaRadio = false;
    if (pad && car) { if (!held(85)) viaRadio = false; else if (g::GET_DISABLED_CONTROL_NORMAL(0, 2) < -0.7f) viaRadio = true; } else viaRadio = false;
    const bool want = (pad && car ? viaRadio : held(37)) && !menuOpen();
    const bool up = more.hit(held(15) || held(17)), down = less.hit(held(14) || held(16));
    if (!want) {
        if (wheel.open && wheel.tab == GunTab && wheel.pick < 0 && nowMs() - openedAt < 220) {     // a tap: back to the last one
            const unsigned now = g::GET_SELECTED_PED_WEAPON(me()), to = now == inUse ? before : inUse;
            if (to && to != now && (to == FIST || (carried(onMe(), to) && have(to)))) { hold(to); before = now; inUse = to; }
        }
        wheelClose(true);
        if ((up || down) && !car && !menuOpen() && !held(25)) {                           // the scroll wheel swaps between what's on you
            const Loadout &l = onMe();
            const unsigned now = g::GET_SELECTED_PED_WEAPON(me());
            int at = -1;
            for (int i = 0; i < SLOTS; ++i) if (l.gun[i] && l.gun[i] == now) at = i;
            for (int n = 0; n < SLOTS + 1; ++n) {
                at = (at + 1 + (down ? 1 : SLOTS) + SLOTS + 1) % (SLOTS + 1) - 1;          // -1 is unarmed
                if (at < 0 || l.gun[at]) break;
            }
            hold(at < 0 ? FIST : l.gun[at]);
        }
        return;
    }
    if (!wheel.open) { wheel = {true, car ? CarTab : GunTab, -1, 0, 0}; g::TRIGGER_SCREENBLUR_FADE_IN(150); click("SELECT"); openedAt = nowMs(); }
    block({1, 2, 24, 25, 38, 44, 45, 46, 51, 52, 68, 69, 70, 80, 85, 86, 91, 92, 106, 114, 140, 141, 142, 206, 257, 263, 264});
    if (next.hit(pad ? g::IS_DISABLED_CONTROL_PRESSED(2, 206) || g::IS_CONTROL_PRESSED(2, 206) : keyDown('E'))) { wheel.tab = (wheel.tab + 1) % (car ? 3 : 2); wheel.pick = -1; wheel.x = wheel.y = 0; click("NAV_LEFT_RIGHT"); }
    if (wheel.tab == CarTab && !car) wheel.tab = GunTab;
    static Press quick[2];
    for (int i : {0, 1}) if (quick[i].hit(pad ? g::IS_DISABLED_CONTROL_PRESSED(2, 203 + i) || g::IS_CONTROL_PRESSED(2, 203 + i) : keyDown('1' + i))) { useItem(i); openedAt = 0; }
    const float dx = g::GET_DISABLED_CONTROL_NORMAL(0, 1), dy = g::GET_DISABLED_CONTROL_NORMAL(0, 2);
    if (pad) { wheel.x = dx; wheel.y = dy; } else { wheel.x += dx * 0.6f; wheel.y += dy * 0.6f; }
    const float far = std::sqrt(wheel.x * wheel.x + wheel.y * wheel.y);
    if (far > 1) { wheel.x /= far; wheel.y /= far; }
    int pick = wheel.pick;
    if (far > 0.5f) pick = static_cast<int>(std::lround(std::atan2(wheel.x, -wheel.y) / 0.7853982f) + 8) % 8;
    if (up || down) { pick = (std::max(pick, up ? 0 : -1) + (up ? 7 : 1)) % 8; wheel.x = wheel.y = 0; }
    if (pick != wheel.pick) { wheel.pick = pick; pickedAt = nowMs(); click("NAV_UP_DOWN"); }
    wheelDraw();
}

// ---- People: stop next to someone with no gun out and the camera moves in, then pick what to say or do.
struct Met { int insults = 0; bool ours = false, tied = false, robbed = false; unsigned long long until = 0; const char *answer = nullptr, *backup = nullptr, *move = nullptr; unsigned long long at = 0; int greets = 0; unsigned long long callAt = 0, keep = 0, up = 0; unsigned wore = 0; bool away = false; };
static unsigned looks(int d); static bool sees(int ped);      // with the police, further down
static std::map<int, Met> met;                 // people we've taken over from the game for a while
enum Holding { Nobody, Shield, Shoulder };
static int heldPed; static Holding holding_;
static constexpr const char *HOSTAGE = "anim@gangops@hostage@", *CARRY = "missfinale_c2mcs_1", *CUFFED = "mp_arresting";
static struct { int ped = 0, stars = 0; unsigned long long calls = 0; Vec3 at; } witness;      // at: where they saw you do it
static constexpr int CALL_MS = 20000;          // how long a witness has to live before the police know

static Met &meet(int ped, int ms) {
    Met &m = met[ped];
    if (!m.ours) { m.ours = true; g::SET_ENTITY_AS_MISSION_ENTITY(ped, true, true); g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped, true); }
    m.until = nowMs() + ms;
    return m;
}
static void forget(int ped, bool posedByUs) {
    if (!g::DOES_ENTITY_EXIST(ped)) return;
    if (posedByUs) g::CLEAR_PED_TASKS(ped);      // no one is left cuffed or on the phone for good
    g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped, false);
    g::SET_ENTITY_AS_NO_LONGER_NEEDED(&ped);
}
static int talking; static unsigned long long talkUntil;      // who the camera is on
static void stopTalking() {
    if (!talking) return;
    const auto it = met.find(talking);
    if (it != met.end() && !it->second.at && !it->second.tied && talking != heldPed && talking != witness.ped) { it->second.until = 0; g::CLEAR_PED_TASKS(talking); }      // nothing was said, so they carry on
    talking = 0;
    g::STOP_GAMEPLAY_HINT(false); g::TASK_CLEAR_LOOK_AT(me());
}
static void answer(int ped, Met &m, const char *line, const char *backup, const char *move) { m.answer = line; m.backup = backup; m.move = move; m.at = nowMs() + 1500; g::TASK_TURN_PED_TO_FACE_ENTITY(ped, me(), 6000); g::TASK_LOOK_AT_ENTITY(ped, me(), 6000, 0, 2); }
static void letGo(bool hurt = false) {
    if (!heldPed) return;
    const int ped = heldPed;
    heldPed = 0;
    if (holding_ == Shield) g::SET_POLICE_IGNORE_PLAYER(g::PLAYER_ID(), false);
    holding_ = Nobody;
    g::CLEAR_PED_TASKS(me());
    if (!g::DOES_ENTITY_EXIST(ped)) return;
    g::DETACH_ENTITY(ped, true, false);
    g::CLEAR_PED_TASKS(ped);
    if (hurt) g::SET_PED_TO_RAGDOLL(ped, 6000, 6000, 0, false, false, false);
}
static void grab(int ped, Holding how) {
    meet(ped, 600000);
    heldPed = ped; holding_ = how;
    hold(FIST);
    if (how == Shield) { g::ATTACH_ENTITY_TO_ENTITY(ped, me(), 0, -0.24f, 0.11f, 0, 0.5f, 0.5f, 0, false, false, false, false, 2, false, 0); say(ped, "GENERIC_FRIGHTENED_HIGH", "GENERIC_SHOCKED_HIGH"); }
    else g::ATTACH_ENTITY_TO_ENTITY(ped, me(), 0, 0.27f, 0.15f, 0.63f, 0.5f, 0.5f, 180, false, false, false, false, 2, false, 0);
}
static bool isCop(int ped) { const int type = g::GET_PED_TYPE(ped); return type == 6 || type == 27 || type == 29; }
static void takeCash(int ped, Met &m) {
    if (m.robbed) { say(ped, "GENERIC_NO", "GENERIC_FRIGHTENED_MED"); return toast("They have nothing left."); }
    m.robbed = true; m.keep = nowMs() + 180000; m.wore = looks(1);      // they'll know those clothes for a while
    const int cash = 20 + dice(280);
    if (pay(cash)) toast("You took $" + std::to_string(cash) + ".");
    say(ped, "GUN_BEG", "GENERIC_FRIGHTENED_HIGH");
}
struct Option { const char *label; std::function<void()> run; };
static std::vector<Option> optionsFor(int ped, bool gun) {
    std::vector<Option> o;
    if (holding_ == Shield) return {
        {"Let go", [] { const int p = heldPed; letGo(); g::TASK_SMART_FLEE_PED(p, me(), 80, 15000, false, false); Met &m = met[p]; m.until = nowMs() + 20000; if (p % 2) m.callAt = nowMs() + 6000; }},
        {"Tie up", [] { const int p = heldPed; letGo(); Met &m = meet(p, 600000); m.tied = true; g::TASK_STAND_STILL(p, -1); if (witness.ped == p) witness.ped = 0; }},
        {"Take their cash", [] { takeCash(heldPed, met[heldPed]); }},
        {"Shove", [] { Met &m = met[heldPed]; m.until = nowMs() + 20000; if (heldPed % 2) m.callAt = nowMs() + 8000; letGo(true); }}};
    if (holding_ == Shoulder) return {{"Put down", [] { const int p = heldPed; letGo(); met[p].tied = true; g::TASK_STAND_STILL(p, -1); }}};
    if (!ped) return o;
    if (!g::IS_PED_HUMAN(ped)) return {
        {"Pet", [ped] { meet(ped, 5000); g::TASK_TURN_PED_TO_FACE_ENTITY(ped, me(), 3000); play(me(), "creatures@rottweiler@tricks@", "petting_franklin", 0, 3500); }},
        {"Scold", [ped] { say(me(), "GENERIC_INSULT_MED"); g::TASK_SMART_FLEE_PED(ped, me(), 25, 6000, false, false); }}};
    const auto it = met.find(ped);
    if (it != met.end() && it->second.tied) return {
        {"Pick up", [ped] { grab(ped, Shoulder); }},
        {"Untie", [ped] { Met &m = met[ped]; m.tied = false; m.until = nowMs() + 9000; g::CLEAR_PED_TASKS(ped); g::TASK_SMART_FLEE_PED(ped, me(), 60, 9000, false, false); }},
        {"Take their cash", [ped] { takeCash(ped, met[ped]); }}};
    const int stars = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
    if (gun) { if (!isCop(ped)) o.push_back({"Rob", [ped] {
            Met &m = meet(ped, 12000);
            say(me(), "GENERIC_INSULT_MED");
            if (!m.robbed && ped % 5 == 0) { say(ped, "FIGHT", "GENERIC_CURSE_HIGH"); g::TASK_COMBAT_PED(ped, me(), 0, 16); return; }     // one in five fights back
            takeCash(ped, m);
            if (ped % 5 == 1) g::TASK_SMART_FLEE_PED(ped, me(), 80, 12000, false, false);      // throws it down and runs
            else if (ped % 5 == 2) g::TASK_COWER(ped, 9000);
            else g::TASK_HANDS_UP(ped, 9000, me(), -1, false);
        }}); return o; }
    if (isCop(ped)) {
        if (stars == 1) o.push_back({"Defuse", [ped] {
            say(me(), "GENERIC_THANKS"); gesture(me(), "gesture_easy_now");
            if (dice(10) < 6) { sixCalm(); say(ped, "GENERIC_WHATEVER"); toast("They let it go."); } else { say(ped, "GENERIC_INSULT_MED"); toast("They aren't buying it."); }
        }});
        return o;
    }
    const bool angry = it != met.end() && it->second.insults;
    if (angry || witness.ped == ped) o.push_back({"Defuse", [ped] {
        Met &m = meet(ped, 8000);
        say(me(), "GENERIC_THANKS"); gesture(me(), "gesture_easy_now");
        if (dice(10) < 7) { m.insults = 0; g::CLEAR_PED_TASKS(ped); if (witness.ped == ped) { witness.ped = 0; toast("They won't call the police."); } answer(ped, m, "APOLOGY_NO_TROUBLE", "GENERIC_WHATEVER", "gesture_easy_now"); }
        else answer(ped, m, "GENERIC_INSULT_MED", nullptr, "gesture_no_way");
    }});
    else o.push_back({"Greet", [ped] {
        Met &m = meet(ped, 9000);
        say(me(), "GENERIC_HI"); gesture(me(), "gesture_hello");
        const int hour = g::GET_CLOCK_HOURS();
        if (m.robbed) answer(ped, m, "GENERIC_FRIGHTENED_MED", "GENERIC_NO", "gesture_no_way");
        else if (++m.greets > 2) answer(ped, m, "GENERIC_BYE", "GENERIC_WHATEVER", "gesture_shrug_soft");
        else if (m.greets == 2) answer(ped, m, "CHAT_STATE", "GENERIC_HOWS_IT_GOING", "gesture_point");
        else if (hour >= 23 || hour < 5) answer(ped, m, "GENERIC_WHATEVER", "GENERIC_BYE", "gesture_shrug_soft");     // nobody likes a stranger at night
        else answer(ped, m, "GENERIC_HI", "GENERIC_HOWS_IT_GOING", ped % 3 ? "gesture_hello" : "gesture_nod_yes_soft");
    }});
    o.push_back({angry ? "Provoke" : "Taunt", [ped] {
        Met &m = meet(ped, 15000);
        say(me(), "GENERIC_INSULT_MED"); gesture(me(), "gesture_you_hard");
        if (++m.insults < 2) return answer(ped, m, "PROVOKE_GENERIC", "GENERIC_INSULT_MED", "gesture_what_hard");
        if (ped % 3) { say(ped, "FIGHT", "GENERIC_CURSE_HIGH"); g::TASK_COMBAT_PED(ped, me(), 0, 16); }
        else { say(ped, "GENERIC_FRIGHTENED_HIGH", "GENERIC_SHOCKED_HIGH"); g::TASK_SMART_FLEE_PED(ped, me(), 60, 12000, false, false); }
        stopTalking();                         // the camera and buttons are yours again for the fight
    }});
    o.push_back({"Question", [ped] { Met &m = meet(ped, 11000); gesture(me(), "gesture_what_soft"); answer(ped, m, m.robbed ? "GENERIC_NO" : m.insults ? "GENERIC_WHATEVER" : m.greets ? "CHAT_RESP" : "CHAT_STATE", "GENERIC_WHATEVER", ped % 2 ? "gesture_shrug_soft" : "gesture_point");
        if (m.greets && !m.insults && !m.robbed && ped % 4 == 0) { g::TASK_FOLLOW_TO_OFFSET_OF_ENTITY(ped, me(), 0.8f, -0.8f, 0, 1, 8000, 1.5f, true); toast("They walk with you a moment."); }
    }});
    o.push_back({"Grab", [ped] { grab(ped, Shield); }});
    return o;
}
static int someoneAhead(float reach) {
    static int all[256], n = 0; static unsigned long long fresh = 0;
    if (nowMs() >= fresh) { fresh = nowMs() + 250; n = worldGetAllPeds(all, 256); }
    const Vec3 mine = g::GET_ENTITY_COORDS(me(), false);
    int best = 0;
    for (int i = 0; i < n; ++i) {
        const int ped = all[i];
        if (ped == me() || !g::DOES_ENTITY_EXIST(ped)) continue;
        const Vec3 at = g::GET_ENTITY_COORDS(ped, false);
        const float d = apart(mine, at);
        if (d >= reach || !watching(mine, at) || g::IS_PED_DEAD_OR_DYING(ped, true) || g::IS_PED_IN_ANY_VEHICLE(ped, false) || g::IS_PED_RUNNING(ped) || g::IS_PED_SPRINTING(ped) || isMine(ped) || (g::IS_ENTITY_A_MISSION_ENTITY(ped) && !met.count(ped))) continue;
        reach = d; best = ped;
    }
    return best;
}
bool handsBusy() { return wheel.open || heldPed || talking; }
static bool upset(int ped) { return g::IS_PED_IN_COMBAT(ped, me()) || g::IS_PED_FLEEING(ped); }
static int talkTo(unsigned long long t) {      // who you're talking to, 0: nobody
    static int near_ = 0, last = 0; static unsigned long long since = 0, moved = 0, looked = 0;
    const float speed = g::GET_ENTITY_SPEED(me());
    if (speed > 0.4f) moved = t;
    if (last && (!g::DOES_ENTITY_EXIST(last) || distanceTo(last) > 3.5f)) last = 0;      // step away and back to talk again
    const bool busy = posed || speed > 2.2f || held(25) || atLockedCar() || g::IS_PED_IN_MELEE_COMBAT(me()) || g::IS_PED_RAGDOLL(me()) || g::IS_PED_SWIMMING(me()) || g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) > 1 || !g::IS_PLAYER_CONTROL_ON(g::PLAYER_ID());
    if (talking) {
        if (busy || !g::DOES_ENTITY_EXIST(talking) || g::IS_PED_DEAD_OR_DYING(talking, true) || distanceTo(talking) > 3.2f || t > talkUntil || upset(talking)) { last = talking; stopTalking(); looked = t + 800; }
        return talking;
    }
    if (t < looked) return 0;
    looked = t + 150;
    // Only when you walked up and stopped: not for people passing by, and not over the game's own "press E" messages or cameras.
    const int ped = busy || speed > 1 || t - moved > 1500 || g::IS_HELP_MESSAGE_BEING_DISPLAYED() || g::IS_GAMEPLAY_HINT_ACTIVE() ? 0 : someoneAhead(2.4f);
    if (ped != near_) { near_ = ped; since = t; }
    if (!ped || ped == last || t - since < 300 || upset(ped) || optionsFor(ped, false).empty()) return 0;
    near_ = 0; talking = ped; talkUntil = t + 9000;
    if (!met.count(ped) && witness.ped != ped && !g::IS_PED_STILL(ped)) { meet(ped, 9000); g::TASK_TURN_PED_TO_FACE_ENTITY(ped, me(), 9000); }      // someone sitting down stays down
    g::TASK_LOOK_AT_ENTITY(ped, me(), 9000, 0, 2); g::TASK_LOOK_AT_ENTITY(me(), ped, 9000, 0, 2);
    if (g::GET_FOLLOW_PED_CAM_VIEW_MODE() != 4) {      // the game's own numbers for a talk on foot; first person is close enough already
        g::SET_GAMEPLAY_ENTITY_HINT(ped, 0, 0, 0.5f, true, -1, 700, 700, 0);
        g::SET_GAMEPLAY_HINT_FOLLOW_DISTANCE_SCALAR(0.6f); g::SET_GAMEPLAY_HINT_CAMERA_RELATIVE_SIDE_OFFSET(0.015f); g::SET_GAMEPLAY_HINT_CAMERA_RELATIVE_VERTICAL_OFFSET(0.05f); g::SET_GAMEPLAY_HINT_FOV(35);
    }
    return ped;
}
static float slide;                            // how far right a row still is while it comes in
void optionRow(float y, const char *key, const char *label) {
    static constexpr float H = 0.036f;
    const float wide = squash(), right = 0.985f + slide;
    smooth(right - 0.14f * wide, y + H / 2, 0.28f, H - 0.004f, 0.007f, DARK, 190);
    smooth(right - 0.018f * wide, y + H / 2, 0.029f, H - 0.011f, 0.006f, PINK);
    drawText(key, right - 0.018f * wide, y + 0.004f, 0.36f, 4, 255, 255, 255, 255, 1);
    drawText(label, right - 0.046f * wide, y + 0.004f, 0.36f, 4, 240, 240, 245, 255, 2);
}
static void keepPeople() {
    const auto t = nowMs();
    for (auto it = met.begin(); it != met.end();) {
        const int ped = it->first; Met &m = it->second;
        const bool gone = !g::DOES_ENTITY_EXIST(ped) || g::IS_PED_DEAD_OR_DYING(ped, true);
        if (ped == heldPed && gone) letGo();
        const float d = gone ? 0 : distanceTo(ped);
        if (gone || (ped != heldPed && ped != talking && ped != witness.ped && (t > std::max(m.until, m.keep) || d > (t < m.keep ? 150 : 70)))) { forget(ped, !gone && (m.tied || ped == witness.ped)); it = met.erase(it); continue; }
        if (m.answer && t >= m.at) { say(ped, m.answer, m.backup); gesture(ped, m.move); m.answer = nullptr; }
        if (m.callAt && t >= m.callAt && ped != heldPed) {      // they got away, and now they phone it in
            m.callAt = 0;
            if (policeOn && !witness.ped && !g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID())) {
                witness = {ped, 1, t + CALL_MS, myPlace()}; m.until = t + CALL_MS + 5000;
                g::CLEAR_PED_TASKS(ped); g::TASK_START_SCENARIO_IN_PLACE(ped, "WORLD_HUMAN_STAND_MOBILE", 0, true); say(ped, "PHONE_CALL_COPS", "GENERIC_SHOCKED_HIGH");
                toast("They're calling the police.");
            }
        }
        if (m.keep > t && m.ours && !m.tied && ped != heldPed && ped != talking && t > m.until) { m.ours = false; g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped, false); }
        if (m.robbed && d > 25) m.away = true;
        if (m.away && d < 14 && !m.tied && ped != heldPed && m.wore == looks(1) && looks(0) && sees(ped) && mayHappen(60)) {
            m.away = false; m.callAt = t + 3000; meet(ped, 12000);
            say(ped, "GENERIC_SHOCKED_HIGH", "GENERIC_FRIGHTENED_HIGH"); g::TASK_SMART_FLEE_PED(ped, me(), 60, 9000, false, false);
            toast("Someone you robbed recognizes you.");
        }
        if (m.tied && ped != heldPed && !g::IS_ENTITY_PLAYING_ANIM(ped, CUFFED, "idle", 3)) play(ped, CUFFED, "idle", 49);
        ++it;
    }
}
static void peopleTickSix() {
    static Press keys[4];
    static int focus = 0, shown = 0; static unsigned long long looked = 0, shownAt = 0;
    const auto t = nowMs();
    if (heldPed && (myCar() || g::IS_PED_RAGDOLL(me()) || g::IS_PED_SWIMMING(me()))) letGo();
    if (heldPed) {                             // keep both of you in the pose
        const bool shield = holding_ == Shield;
        if (shield) g::SET_POLICE_IGNORE_PLAYER(g::PLAYER_ID(), true);                  // they won't risk the shot
        if (!g::IS_ENTITY_PLAYING_ANIM(me(), shield ? HOSTAGE : CARRY, shield ? "perp_idle" : "fin_c2_mcs_1_camman", 3)) play(me(), shield ? HOSTAGE : CARRY, shield ? "perp_idle" : "fin_c2_mcs_1_camman", 49);
        if (!g::IS_ENTITY_PLAYING_ANIM(heldPed, shield ? HOSTAGE : "nm", shield ? "victim_idle" : "firemans_carry", 3)) play(heldPed, shield ? HOSTAGE : "nm", shield ? "victim_idle" : "firemans_carry", shield ? 49 : 33);
        block({21, 22, 23, 24, 25, 37, 44, 75});
    }
    if (menuOpen() || wheel.open || myCar()) { stopTalking(); focus = 0; return; }
    const bool gun = g::IS_PED_ARMED(me(), 4);
    if (heldPed || gun) stopTalking();
    if (!heldPed) {
        if (!gun) focus = talkTo(t);
        else if (!held(25)) focus = 0;
        else if (t >= looked) { looked = t + 150; focus = someoneAhead(9); }
    }
    if (!heldPed && !focus) { shown = 0; return; }
    if (shown != (heldPed ? heldPed : focus)) { shown = heldPed ? heldPed : focus; shownAt = t; }
    if (focus && !g::DOES_ENTITY_EXIST(focus)) { focus = 0; return; }
    static int aimedAt = 0; static unsigned long long aimSince = 0;
    if (!gun || !focus || aimedAt != focus) { aimedAt = gun ? focus : 0; aimSince = t; }
    else if (t - aimSince > 400 && focus % 5 && met[focus].up < t && !met[focus].tied && g::IS_PED_HUMAN(focus) && !isCop(focus) && !g::IS_PED_IN_COMBAT(focus, me())) {     // one in five won't
        Met &m = meet(focus, 9000); m.up = t + 9000;
        g::TASK_HANDS_UP(focus, 9000, me(), -1, false); say(focus, "GENERIC_FRIGHTENED_HIGH", "GENERIC_SHOCKED_HIGH");
    }
    const auto options = optionsFor(focus, gun && !heldPed);
    if (options.empty()) return;
    // Keyboard E R T G; controller A X R3 B. F and Y stay free for getting in a car, and you can still throw a punch or run off.
    // A gun in your hand keeps R and X for reloading, and then there's only one choice.
    static constexpr int KEYS[] = {'E', 'R', 'T', 'G'}, PADS[] = {201, 203, 210, 202};
    static constexpr const char *KEYNAME[] = {"E", "R", "T", "G"}, *PADNAME[] = {"A", "X", "R3", "B"};
    const bool pad = onPad();
    if (gun && options.size() == 1) block({21, 38, 46, 51}); else block({26, 28, 29, 38, 44, 45, 46, 47, 51, 52, 58, 80, 140, 141, 143, 263, 264});
    if (pad) block({21, 22});
    int chosen = -1;
    const float h = 0.036f, top = 0.90f - h * options.size();
    for (size_t i = 0; i < options.size(); ++i) {
        slide = 0.05f * (1 - ease(shownAt + 60 * i));
        optionRow(top + h * i, pad ? PADNAME[i] : KEYNAME[i], options[i].label);
        slide = 0;
        if (keys[i].hit(pad ? g::IS_DISABLED_CONTROL_PRESSED(2, PADS[i]) || g::IS_CONTROL_PRESSED(2, PADS[i]) : keyDown(KEYS[i]))) chosen = static_cast<int>(i);
    }
    if (talking) {
        const bool human = g::IS_PED_HUMAN(focus), cop = human && isCop(focus);
        const auto it = met.find(focus);
        const Met m = it == met.end() ? Met{} : it->second;
        const char *mood = !human ? "Curious" : cop ? "Keeping an eye on you" : witness.ped == focus ? "Calling it in" : m.robbed ? "Shaken" : m.insults ? "Annoyed" : m.greets ? "Friendly" : "Minding their business";
        drawText(!human ? "Animal" : cop ? "Police" : "Stranger", 0.985f, top - 0.056f, 0.36f, 4, WHITE.r, WHITE.g, WHITE.b, 255, 2);
        drawText(mood, 0.985f, top - 0.028f, 0.28f, 4, GREY.r, GREY.g, GREY.b, 255, 2);
    }
    if (chosen >= 0) { talkUntil = t + 9000; options[chosen].run(); }
}

// ---- Police: someone has to see it and call it in. Then they know your face, clothes, car and gun until you change them.
enum Detail { Face, Clothes, Car, GunSeen, DETAILS };
static constexpr const char *DETAIL[DETAILS] = {"FACE", "CLOTHES", "CAR", "GUN"};
static struct { bool known = false; unsigned as = 0; } file[DETAILS];
static unsigned long long fileUntil, learnAt, spottedSince, fiveSince; static int starsWere, worst; static bool sixth, seen;
static unsigned looks(int d) {                 // how that detail looks right now, 0: nothing to see
    if (d == Face) return g::IS_PED_WEARING_HELMET(me()) ? 0 : 1;
    if (d == Car) return static_cast<unsigned>(myCar());
    if (d == GunSeen) return g::IS_PED_ARMED(me(), 4) ? static_cast<unsigned>(g::GET_SELECTED_PED_WEAPON(me())) : 0;
    unsigned h = 17;
    for (int part : {3, 4, 6, 8, 11}) h = h * 31 + g::GET_PED_DRAWABLE_VARIATION(me(), part) * 64 + g::GET_PED_TEXTURE_VARIATION(me(), part);
    return h | 1;
}
static bool matches(int d) { return file[d].known && file[d].as == looks(d); }
// The police know where it happened, not where you are: they go there and look until one of them sees you.
static struct { Vec3 at; unsigned long long until = 0; bool officer = false, told = true; } hunt;
bool policeSearching() { return hunt.until > nowMs(); }
static void lookFor(Vec3 at, bool officer = false) { hunt = {at, nowMs() + 60000, officer, false}; }
static bool sees(int ped) { return g::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(ped, me(), 17); }
static bool copSees(float reach) { int n = 0; for (int ped : closestPeds(reach)) if (isCop(ped) && ++n <= 6 && sees(ped)) return true; return false; }
static int copKilled() {                       // a dead officer who's your doing, once each
    static std::set<int> counted;
    if (counted.size() > 60) counted.clear();
    static int all[256]; const int n = worldGetAllPeds(all, 256);
    for (int i = 0; i < n; ++i) {
        const int ped = all[i];
        if (counted.count(ped) || !isCop(ped) || !g::IS_PED_DEAD_OR_DYING(ped, true)) continue;
        counted.insert(ped);
        if (const int by = g::GET_PED_SOURCE_OF_DEATH(ped); by == me() || (by && by == myCar())) return ped;
    }
    return 0;
}
static void showWitness() {                    // flashing on the map for as long as they're on the phone
    static Stuff pin; static int on = 0;
    if (on == witness.ped) return;
    pin.clear(); on = witness.ped;
    if (!on) return;
    if (const int b = pin.blipOn(on, 1, 1, "Witness")) g::SET_BLIP_FLASHES(b, true);
}
static void sixCloseFile() { hunt.until = 0; for (auto &f : file) f = {}; fileUntil = 0; worst = 0; sixth = false; spottedSince = 0; }
unsigned long long calmedAt; bool crouchOn = true;
void sixCalm() { calmedAt = nowMs(); g::CLEAR_PLAYER_WANTED_LEVEL(g::PLAYER_ID()); starsWere = 0; sixCloseFile(); }
static void setStars(int n) { g::SET_PLAYER_WANTED_LEVEL(g::PLAYER_ID(), n, false); g::SET_PLAYER_WANTED_LEVEL_NOW(g::PLAYER_ID(), false); starsWere = n; }
void crime(int stars, bool alarm, bool found) {
    if (g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) >= stars || (!policeOn && !alarm)) return;
    setStars(stars);
    if (policeOn && alarm && !found && !copSees(60)) lookFor(myPlace());
    if (policeOn && !alarm) starsWere = 0;     // looks new to policeTick, which goes looking for a witness
}

static void policeTick() {
    static unsigned long long next = 0, nextBody = 0;
    const int player = g::PLAYER_ID();
    const auto t = nowMs();
    int stars = g::GET_PLAYER_WANTED_LEVEL(player);
    if (g::IS_PLAYER_DEAD(player) || g::IS_PLAYER_BEING_ARRESTED(player, true)) { sixCloseFile(); witness.ped = 0; starsWere = stars; return; }
    // A dead officer is missed at once: three stars, but nobody saw where you went.
    if (stars < 3 && (t >= nextBody || stars > starsWere)) {
        nextBody = t + 1000;
        if (const int ped = copKilled(); ped && g::GET_MAX_WANTED_LEVEL() >= 3) {
            witness.ped = 0; setStars(stars = 3);
            if (!copSees(60)) lookFor(g::GET_ENTITY_COORDS(ped, false), true);
        }
    }
    // Small crimes need a witness. Three stars or more at once is an alarm or a restricted place, and those know already.
    if (stars && !starsWere && stars <= 2 && !menuOpen() && !inStore()) {
        if (!copSees(60)) {
            int who = 0; bool other = false;
            if (!witness.ped) for (int ped : closestPeds(40)) if (ped != heldPed && !met.count(ped) && g::IS_PED_HUMAN(ped) && !g::IS_PED_IN_ANY_VEHICLE(ped, false) && sees(ped)) { who = ped; break; }
            if (!who && !witness.ped) { static int all[256]; const int n = worldGetAllPeds(all, 256); for (int i = 0; i < n && !other; ++i) other = all[i] != me() && g::IS_ENTITY_A_MISSION_ENTITY(all[i]) && !met.count(all[i]) && distanceTo(all[i]) < 15; }
            if (!other) {                      // a shop's own people have an alarm
                g::CLEAR_PLAYER_WANTED_LEVEL(player);
                if (who) {
                    meet(who, CALL_MS + 5000); witness = {who, stars, t + CALL_MS, myPlace()};
                    g::CLEAR_PED_TASKS(who); g::TASK_START_SCENARIO_IN_PLACE(who, "WORLD_HUMAN_STAND_MOBILE", 0, true); say(who, "PHONE_CALL_COPS", "GENERIC_SHOCKED_HIGH");
                    toast("Someone saw you and is calling the police. They flash on your map.");
                } else if (witness.ped) witness.stars = std::max(witness.stars, stars);
                else { static unsigned long long told = 0; if (t > told) { told = t + 30000; toast("Nobody saw that."); } }
                stars = 0;
            }
        }
    }
    if (witness.ped) {
        const int ped = witness.ped;
        if (!g::DOES_ENTITY_EXIST(ped) || g::IS_PED_DEAD_OR_DYING(ped, true) || heldPed == ped) witness.ped = 0;
        else {
            const Vec3 at = g::GET_ENTITY_COORDS(ped, false);
            g::DRAW_MARKER(0, at.x, at.y, at.z + 1.3f, 0, 0, 0, 0, 0, 0, 0.3f, 0.3f, 0.3f, PINK.r, PINK.g, PINK.b, 220, true, true, 2, false, nullptr, nullptr, false);
            drawText("Calling the police: " + std::to_string((witness.calls > t ? witness.calls - t : 0) / 1000 + 1), 0.5f, 0.86f, 0.42f, 4, 255, 150, 190, 255, 1);
            if (t >= witness.calls) {
                stars = witness.stars; witness.ped = 0; g::CLEAR_PED_TASKS(ped); setStars(stars);
                if (!copSees(60)) lookFor(witness.at);
                for (int d : {Clothes, Car}) if (looks(d)) file[d] = {true, looks(d)};
            }
        }
    }
    if (stars > starsWere && !policeSearching() && !copSees(60)) lookFor(myPlace());
    if (t >= next) {
        next = t + 300;
        bool any = false; for (int d = 0; d < DETAILS; ++d) any |= file[d].known;
        seen = (stars || any) && copSees(stars ? 70.0f : 28.0f);
        if (!stars || seen) hunt.until = 0;
        if (policeSearching()) {
            g::SET_PLAYER_WANTED_CENTRE_POSITION(player, hunt.at.x, hunt.at.y, hunt.at.z);
            if (!hunt.told) { hunt.told = true; toast(hunt.officer ? "Officer down. They're searching for you." : "Police are on the way. They don't know where you are."); }
        }
        if (stars) {
            worst = std::max(worst, stars); fileUntil = t + 240000; spottedSince = 0;
            if (seen && t >= learnAt) for (int d = 0; d < DETAILS; ++d) if (looks(d) && !matches(d)) { file[d] = {true, looks(d)}; learnAt = t + 1500; break; }
            if (stars < 5) { fiveSince = 0; sixth = false; } else if (!fiveSince) fiveSince = t;
            else if (!sixth && t - fiveSince > 60000 && seen) { sixth = true; toast("Six stars. They always know where you are."); }
            if (sixth) { const Vec3 at = g::GET_ENTITY_COORDS(me(), false); g::SET_PLAYER_WANTED_CENTRE_POSITION(player, at.x, at.y, at.z); }
        } else if (any) {
            sixth = false; fiveSince = 0;
            int same = 0; for (int d = 0; d < DETAILS; ++d) same += matches(d) ? 1 : 0;
            if (t > fileUntil || !same) { sixCloseFile(); toast("The police have stopped looking for you."); }
            else if (!seen || same < 2) spottedSince = 0;
            else if (!spottedSince) spottedSince = t;
            else if (t - spottedSince > 1800) { stars = std::clamp(worst, 1, 2); setStars(stars); toast("The police recognized you."); }
        }
    }
    starsWere = stars;

    g::HIDE_HUD_COMPONENT_THIS_FRAME(1);       // the game's own five
    bool any = false; for (const auto &f : file) any |= f.known;
    if (!stars && !any) return;
    const float wide = squash(), y = 0.040f, step = 0.0349f * wide;
    const bool blink = t / 400 % 2;
    const int shown = stars >= 5 && sixth ? 6 : stars;
    for (int i = 0; i < 6; ++i) {
        const bool on = 5 - i < shown;          // they fill from the right, like the game's
        const Tint c = !on ? Tint{70, 70, 82} : sixth || seen ? Tint{230, 45, 55} : blink ? WHITE : GREY;
        star(0.976f - (5 - i) * step, y, 0.0135f, c, on ? 255 : 130);
    }
    float x = 0.984f;
    static constexpr float UNDER = 0.075f;
    for (int d = DETAILS - 1; d >= 0; --d) if (file[d].known) {
        const float w = (0.018f + 0.0115f * std::string_view(DETAIL[d]).size()) * wide;
        const bool same = matches(d);
        smooth(x - w / 2, UNDER, w / squash(), 0.024f, 0.006f, same ? PINK : Tint{40, 40, 50}, same ? 225 : 170);
        drawText(DETAIL[d], x - w / 2, UNDER - 0.0125f, 0.29f, 4, 255, 255, 255, same ? 255 : 120, 1);
        x -= w + 0.006f * wide;
    }
}

// ---- Crouching
static bool low;
bool crouching() { return low; }
static void stand() { if (!low) return; low = false; g::RESET_PED_MOVEMENT_CLIPSET(me(), 0.3f); g::RESET_PED_STRAFE_CLIPSET(me()); g::SET_PLAYER_NOISE_MULTIPLIER(g::PLAYER_ID(), 1); }
static void crouchTick() {
    static Press press; static int who = 0;
    if (me() != who) { who = me(); low = false; }
    if (myCar() || g::IS_PED_RAGDOLL(me()) || g::IS_PED_JUMPING(me()) || g::IS_PED_SWIMMING(me()) || heldPed) return stand();
    block({36});
    if (!press.hit(held(36) && !menuOpen())) return;
    if (low) return stand();
    static constexpr const char *WALK = "move_ped_crouched", *AIM = "move_ped_crouched_strafing";
    if (!g::HAS_CLIP_SET_LOADED(WALK) || !g::HAS_CLIP_SET_LOADED(AIM)) { g::REQUEST_CLIP_SET(WALK); g::REQUEST_CLIP_SET(AIM); press.down = false; return; }   // tries again next frame
    low = true;
    g::SET_PED_MOVEMENT_CLIPSET(me(), WALK, 0.35f); g::SET_PED_STRAFE_CLIPSET(me(), AIM); g::SET_PLAYER_NOISE_MULTIPLIER(g::PLAYER_ID(), 0.3f);
}

// ---- Fuel. A full tank is over half an hour of driving.
static constexpr float PUMPS[][3] = {{49.4f, 2778.8f, 58}, {263.9f, 2606.5f, 45}, {1040, 2671.1f, 39.6f}, {1207.3f, 2660.2f, 37.9f}, {2539.7f, 2594.2f, 37.9f}, {2679.9f, 3263.9f, 55.2f},
    {2005.1f, 3773.9f, 32.4f}, {1687.2f, 4929.4f, 42.1f}, {1701.3f, 6416, 32.8f}, {179.9f, 6602.8f, 31.9f}, {-94.5f, 6419.6f, 31.5f}, {-2555, 2334.4f, 33.1f}, {-1800.4f, 803.7f, 138.7f},
    {-1437.6f, -276.7f, 46.2f}, {-2096.2f, -320.3f, 13.2f}, {-724.6f, -935.2f, 19.2f}, {-526, -1211, 18.2f}, {-70.2f, -1761.8f, 29.5f}, {265.6f, -1261.3f, 29.3f}, {819.7f, -1028.8f, 26.4f},
    {1209, -1402.6f, 35.2f}, {1181.4f, -330.8f, 69.3f}, {620.8f, 269.1f, 103.1f}, {2581.3f, 362, 108.5f}, {176.6f, -1562, 29.3f}, {-319.3f, -1471.7f, 30.5f}, {1784.3f, 3330.6f, 41.3f}};
static void fuelTick(float dt) {
    static bool warned = false; static float paid = 0;
    const int car = myCar();
    if (!car) { blinking = 0; engineOff = false; paid = 0; return; }
    const unsigned model = g::GET_ENTITY_MODEL(car);
    if (!g::IS_THIS_MODEL_A_CAR(model) && !g::IS_THIS_MODEL_A_BIKE(model)) return;
    if (car != lastCar) { lastCar = car; warned = false; lights = 0; if (tanks.size() > 60) tanks.clear(); tanks.try_emplace(car, 0.5f + (car * 37u % 50) / 100.0f); }
    float &fuel = tanks[car];
    const float speed = g::GET_ENTITY_SPEED(car);
    if (g::GET_IS_VEHICLE_ENGINE_RUNNING(car)) fuel = std::max(0.0f, fuel - dt * (0.00008f + speed * 0.000014f));
    if (fuel <= 0) g::SET_VEHICLE_ENGINE_ON(car, false, true, true);
    if (fuel < 0.1f && !warned) { warned = true; toast(fuel > 0 ? "Low on fuel. Gas stations and the fuel can help." : "Out of fuel. Use the fuel can on the items wheel."); }
    const auto settle = [&] { if (paid >= 1) { pay(-std::min(static_cast<int>(paid), cashNow())); toast("Fuel cost $" + std::to_string(static_cast<int>(paid)) + "."); } paid = 0; };
    bool pump = false;
    if (speed < 1) { const Vec3 at = g::GET_ENTITY_COORDS(car, false); for (const auto &p : PUMPS) pump |= apart(at, vec(p[0], p[1], p[2])) < 14; }
    if (pump && fuel < 0.98f && !menuOpen() && !wheel.open) {
        drawText(onPad() ? "Hold A to fill up" : "Hold E to fill up", 0.5f, 0.88f, 0.45f, 4, 255, 255, 255, 255, 1);
        block({38, 46, 51, 86});
        const bool filling = onPad() ? g::IS_CONTROL_PRESSED(2, 201) || g::IS_DISABLED_CONTROL_PRESSED(2, 201) : keyDown('E');
        if (filling && cashNow() < paid + 1) { static unsigned long long told = 0; if (nowMs() > told) { told = nowMs() + 4000; toast("You can't afford it."); } }
        else if (filling) { const float more = std::min(1 - fuel, dt * 0.2f); fuel += more; paid += more * 80; warned = false; }
        else settle();
    } else settle();
    if (fuel > 0.25f && !pump) return;
    const float wide = squash();
    smooth(0.5f, 0.945f, 0.2f, 0.012f, 0.006f, {20, 20, 28}, 200);
    if (fuel > 0) smooth(0.5f - 0.098f * wide * (1 - fuel), 0.945f, 0.196f * fuel, 0.008f, 0.004f, fuel < 0.1f ? Tint{255, 60, 60} : PINK);
}

static void everythingBack() {
    wheelClose(false); onBack.clear(); walkStop(); useStop(false); sceneEnd(); stopTalking(); letGo(); stand(); breakInStop(); storeStop();
    for (const auto &e : met) forget(e.first, e.second.tied || e.first == witness.ped);
    if (lastCar && g::DOES_ENTITY_EXIST(lastCar)) {       // blinkers, lights and an engine we cut
        if (blinking) { g::SET_VEHICLE_INDICATOR_LIGHTS(lastCar, 0, false); g::SET_VEHICLE_INDICATOR_LIGHTS(lastCar, 1, false); }
        if (lights) g::SET_VEHICLE_LIGHTS(lastCar, 0);
        if (engineOff || (tanks.count(lastCar) && tanks[lastCar] <= 0)) g::SET_VEHICLE_ENGINE_ON(lastCar, true, true, false);
    }
    blinking = lights = 0; engineOff = false;
    met.clear(); witness.ped = 0; showWitness(); sixCloseFile(); starsWere = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
}
static bool running;
bool sixIsOn() { return running; }
bool oneLongGun() { return running && wheelOn; }
void sixTick() {
    static bool was = false; static int day = -1;
    const bool on = six && !g::GET_MISSION_FLAG() && !chaosLeft() && !g::IS_CUTSCENE_PLAYING() && !g::IS_PLAYER_DEAD(g::PLAYER_ID()) && !g::IS_PLAYER_SWITCH_IN_PROGRESS() && !g::IS_MINIGAME_IN_PROGRESS();
    running = on;
    if (!on) { if (was) { was = false; everythingBack(); } return; }
    if (g::IS_PAUSE_MENU_ACTIVE()) return wheelClose(false);
    if (!was) { was = true; g::REQUEST_CLIP_SET("move_ped_crouched"); g::REQUEST_CLIP_SET("move_ped_crouched_strafing"); starsWere = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()); }
    if (const int today = g::GET_CLOCK_DAY_OF_MONTH(); today != day) { day = today; for (int i = 0; i < ITEMS; ++i) left_[i] = ITEM[i].most; }
    if (wheelOn) { wheelTick(); backTick(); } else { wheelClose(false); onBack.clear(); }
    if (wheelOn && !wheel.open && !myCar() && g::IS_PED_ARMED(me(), 4)) {
        acrossK = 1.7778f * squash();
        g::HIDE_HUD_COMPONENT_THIS_FRAME(2);
        ammoText(g::GET_SELECTED_PED_WEAPON(me()), fromRight(0.962f), 0.112f, 0.46f);
    }
    if (!policeOn && witness.ped) witness.ped = 0;
    keepPeople();
    trunkTick(); useTick();
    if (peopleOn && !peopleAreFighting()) peopleTickSix(); else { stopTalking(); letGo(); }
    if (carsOn) breakInTick(g::GET_FRAME_TIME()); else breakInStop();
    if (storesOn) storeTick(g::GET_FRAME_TIME()); else storeStop();
    if (policeOn) policeTick();
    showWitness();
    if (crouchOn) crouchTick(); else stand();
    if (fuelOn) fuelTick(g::GET_FRAME_TIME());
}

static Page &howPage() {
    static Page p;
    p.title = "GTA 6 mode controls";
    if (p.items.empty()) {
        const auto row = [&](const char *label, const char *keys, const char *hint) { p.items.push_back(action(label, hint, [] {})); p.items.back().tag = keys; };
        row("The wheel", "Hold Tab / LB", "Point or scroll to something, then let go.");
        row("Next tab on the wheel", "E / RB", "Weapons, items, and your car when you're in it.");
        row("Wheel in a car, controller", "D-pad left + right stick up", "LB aims in a car, so it's this instead.");
        row("Swap guns", "Scroll wheel", "Only between what's on you.");
        row("Last gun", "Tap Tab / LB", "Swaps back to what you just held.");
        row("Talk to someone", "Walk up and stop", "No gun out. Walk away to end it.");
        row("Hands up", "Aim at someone", "Most people obey for a while.");
        row("Rob someone", "Aim a gun, then E / A", "They remember your clothes.");
        row("Locked car", "F or G / Y or B", "Stand at the driver's door.");
        row("Rob a store", "Aim at the clerk", "G / B shouts. Then crack the safe out back with E / A.");
        row("Hot-wire", "Hold A + D / both sticks in", "Left stick right, right stick left.");
        row("Crouch", "Ctrl / left stick", "Press again to stand up.");
        row("Fill up", "Hold E / A", "Stop at a gas station.");
    }
    return p;
}
Page &sixPage() {
    static Page p;
    if (p.items.empty()) {
        p.title = "GTA 6 mode";
        remember("Six", &six); remember("SixWheel", &wheelOn, true); remember("SixPeople", &peopleOn, true); remember("SixPolice", &policeOn, true); remember("SixCrouch", &crouchOn, true); remember("SixFuel", &fuelOn, true); remember("SixCars", &carsOn, true); remember("SixStores", &storesOn, true);
        p.items = {
            toggle("GTA 6 mode", "Turns on everything below. Pauses during missions.", &six),
            link("Controls", "Which buttons do what.", &howPage()),
            toggle("Weapon and item wheel", "One long gun on your back, the rest in your trunk.", &wheelOn),
            toggle("Talk to people", "Walk up and stop. Greet, taunt, question or grab.", &peopleOn),
            toggle("Smarter police", "Witnesses, six stars, and they remember your look.", &policeOn),
            toggle("Locked cars", "Pick, clone or smash your way in, then hot-wire.", &carsOn),
            toggle("Store robberies", "Shout before the clerk hits the panic button. Safes too.", &storesOn),
            toggle("Crouch", "Real crouching instead of the sneaky walk.", &crouchOn),
            toggle("Fuel", "Fill up now and then. A tank lasts over half an hour.", &fuelOn),
        };
        sixGroups(p);
        whenOff(everythingBack);
    }
    return p;
}
