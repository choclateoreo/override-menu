// GTA 6 mode: the wheel with items, two rifles and two pistols on you and the rest in your trunk, talking to people,
// six stars with witnesses and a description, crouching, and fuel. One switch turns all of it on or off. Pauses in missions.
#include "data.h"
#include "features.h"
#include "natives.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <string_view>

static bool six, wheelOn = true, peopleOn = true, policeOn = true, crouchOn = true, fuelOn = true;
struct Tint { int r, g, b; };
static constexpr Tint PINK{255, 92, 158}, WHITE{240, 240, 245}, GREY{120, 124, 134}, DARK{16, 14, 24};

static bool onPad() { return !g::IS_USING_KEYBOARD_AND_MOUSE(0); }
static bool held(int control) { return g::IS_DISABLED_CONTROL_PRESSED(0, control) || g::IS_CONTROL_PRESSED(0, control); }
static void block(std::initializer_list<int> controls) { for (int c : controls) g::DISABLE_CONTROL_ACTION(0, c, true); }
static float squash() { const float a = g::GET_ASPECT_RATIO(false); return a > 0.5f ? 1 / a : 0.5625f; }     // one height, as a width
struct Press { bool down = false; bool hit(bool now) { const bool first = now && !down; down = now; return first; } };

// The game only gives us rectangles, so the round corners are a few thin ones.
static void card(float x, float y, float w, float h, Tint c, int a) {
    static constexpr int STEPS = 6;
    const float wide = squash(), r = 0.02f, thin = r / STEPS;
    g::DRAW_RECT(x, y, w * wide, h - 2 * r, c.r, c.g, c.b, a, false);
    for (int i = 0; i < STEPS; ++i) {
        const float up = (i + 0.5f) * thin, in = r - std::sqrt(r * r - up * up), dy = h / 2 - r + up;
        for (float side : {-dy, dy}) g::DRAW_RECT(x, y + side, (w - 2 * in) * wide, thin, c.r, c.g, c.b, a, false);
    }
}
static void star(float x, float y, float r, Tint c, int a) {
    static constexpr int ROWS = 11;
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
        for (const auto &[from, to] : SPANS[row]) g::DRAW_RECT(x + (from + to) / 2 * r * wide, y - r + (row + 0.5f) * h, (to - from) * r * wide, h, c.r, c.g, c.b, a, false);
}

// ---- Guns: what's on you, and what's in the trunk. Nothing is ever taken away, it just isn't on the wheel.
enum Group { Side, Long, Melee, Thrown };
struct Mine { unsigned hash; const char *name; Group group; };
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
            made.push_back({joaat(gun.model), gun.name, group});
        }
        return made;
    }();
    return all;
}
static const Mine *gunBy(unsigned hash) { for (const Mine &m : allGuns()) if (m.hash == hash) return &m; return nullptr; }
static constexpr int SLOTS = 6;
static constexpr Group SLOT[SLOTS] = {Side, Side, Long, Long, Melee, Thrown};
struct Loadout { unsigned gun[SLOTS]{}; bool filled = false; };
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
static void checkGuns() {
    static unsigned long long next = 0;
    if (nowMs() < next) return;
    next = nowMs() + 400;
    Loadout &l = onMe();
    for (unsigned &gun : l.gun) if (gun && !have(gun)) { gun = 0; l.filled = false; }
    if (!l.filled) {
        l.filled = true;
        for (const Mine &m : allGuns()) for (int i = 0; i < SLOTS; ++i) if (!l.gun[i] && SLOT[i] == m.group && !carried(l, m.hash) && have(m.hash)) { l.gun[i] = m.hash; break; }
    }
    const unsigned now = g::GET_SELECTED_PED_WEAPON(me());
    if (now != FIST && !carried(l, now)) if (const Mine *picked = gunBy(now)) carry(l, *picked);        // you just picked it up
}
static int trunkCar() {                        // the car whose trunk you're standing at
    if (myCar()) return 0;
    const int car = g::GET_PLAYERS_LAST_VEHICLE();
    if (!car || !g::DOES_ENTITY_EXIST(car)) return 0;
    Vec3 low, high;
    g::GET_MODEL_DIMENSIONS(g::GET_ENTITY_MODEL(car), &low, &high);
    return apart(g::GET_ENTITY_COORDS(me(), false), g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car, 0, low.y - 0.5f, 0)) < 1.9f ? car : 0;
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

// ---- Items
enum What { Pills, Shot, Armor, Snack, Smoke, Helmet, Binoculars, FuelCan, ITEMS };
static constexpr struct { const char *name, *hint; int most; } ITEM[ITEMS] = {
    {"Painkillers", "Half your health back", 3}, {"Energy shot", "Fills your special ability", 3}, {"Body armor", "Full armor", 2}, {"Snack", "A little health", 5},
    {"Cigarette", "Light one up", 9}, {"Helmet", "Hides your face from police", 0}, {"Binoculars", "Look far away", 0}, {"Fuel can", "A quarter tank for your car", 2}};
static int left_[ITEMS];
static std::map<int, float> tanks;             // fuel in each car, 0 to 1
static int lastCar;
static void heal(float part) { const int most = g::GET_ENTITY_MAX_HEALTH(me()); g::SET_ENTITY_HEALTH(me(), std::min(most, g::GET_ENTITY_HEALTH(me()) + static_cast<int>((most - 100) * part)), 0, 0); }
static bool play(int ped, const char *dict, const char *name, int flag, int ms = -1) {
    if (!g::HAS_ANIM_DICT_LOADED(dict)) { g::REQUEST_ANIM_DICT(dict); return false; }
    g::TASK_PLAY_ANIM(ped, dict, name, 8, -8, ms, flag, 0, false, false, false);
    return true;
}
static void useItem(int i) {
    if (ITEM[i].most && !left_[i]) return toast("None left. You get more every day in the game.");
    switch (i) {
    case Pills: case Snack: heal(i == Pills ? 0.5f : 0.15f); play(me(), "mp_player_inteat@burger", "mp_player_int_eat_burger", 49, 1600); break;
    case Shot: g::SPECIAL_ABILITY_FILL_METER(g::PLAYER_ID(), true, 0); play(me(), "mp_player_intdrink", "loop_bottle", 49, 1600); break;
    case Armor: g::SET_PED_ARMOUR(me(), 100); break;
    case Smoke: case Binoculars:
        if (myCar()) return toast("Get out of the car first.");
        g::TASK_START_SCENARIO_IN_PLACE(me(), i == Smoke ? "WORLD_HUMAN_SMOKING" : "WORLD_HUMAN_BINOCULARS", 0, true); break;
    case Helmet: if (g::IS_PED_WEARING_HELMET(me())) g::REMOVE_PED_HELMET(me(), false); else g::GIVE_PED_HELMET(me(), false, 4096, -1); break;
    case FuelCan:
        if (!lastCar || !g::DOES_ENTITY_EXIST(lastCar) || distanceTo(lastCar) > 5) return toast("Stand next to your car.");
        tanks[lastCar] = std::min(1.0f, tanks[lastCar] + 0.25f); toast("A quarter tank more."); break;
    }
    if (ITEM[i].most) --left_[i];
}

// ---- The car page of the wheel
enum Part { Engine, Lights, Hazards, LeftSignal, RightSignal, Trunk, Hood, Roof, PARTS };
static constexpr const char *PART[PARTS] = {"Engine", "Headlights", "Hazard lights", "Left signal", "Right signal", "Trunk", "Hood", "Roof"};
static int blinking, lights;                   // blinking: 1 left, 2 right, 3 both
static bool engineOff;
static void door(int car, int which) { if (g::GET_VEHICLE_DOOR_ANGLE_RATIO(car, which) > 0.1f) g::SET_VEHICLE_DOOR_SHUT(car, which, false); else g::SET_VEHICLE_DOOR_OPEN(car, which, false, false); }
static void usePart(int car, int part) {
    switch (part) {
    case Engine: engineOff = !engineOff; g::SET_VEHICLE_ENGINE_ON(car, !engineOff, false, engineOff); break;
    case Lights: lights = (lights + 1) % 3; g::SET_VEHICLE_LIGHTS(car, lights); toast(lights == 0 ? "Headlights: automatic" : lights == 1 ? "Headlights: off" : "Headlights: on"); break;
    case Hazards: case LeftSignal: case RightSignal: {
        const int want = part == Hazards ? 3 : part == LeftSignal ? 1 : 2;
        blinking = blinking == want ? 0 : want;
        g::SET_VEHICLE_INDICATOR_LIGHTS(car, 1, blinking & 1); g::SET_VEHICLE_INDICATOR_LIGHTS(car, 0, blinking & 2); break;
    }
    case Trunk: door(car, 5); break;
    case Hood: door(car, 4); break;
    case Roof:
        if (!g::IS_VEHICLE_A_CONVERTIBLE(car, false)) return toast("This roof doesn't open.");
        if (g::GET_CONVERTIBLE_ROOF_STATE(car) == 0) g::LOWER_CONVERTIBLE_ROOF(car, false); else g::RAISE_CONVERTIBLE_ROOF(car, false);
    }
}

// ---- The wheel. Hold Tab or LB, point at something, let go. The game keeps running behind it.
static struct { bool open = false; int tab = 0, pick = -1; float x = 0, y = 0; } wheel;
enum Tab { GunTab, ItemTab, CarTab };
static const char *const TABS[] = {"WEAPONS", "ITEMS", "VEHICLE"};
static void click(const char *name) { g::PLAY_SOUND_FRONTEND(-1, name, "HUD_FRONTEND_DEFAULT_SOUNDSET", false); }

static void wheelChoose() {
    const int i = wheel.pick;
    if (i < 0) return;
    if (wheel.tab == ItemTab) return useItem(i);
    if (wheel.tab == CarTab) { if (const int car = myCar()) usePart(car, i); return; }
    if (i == 0) return hold(FIST);
    if (i == 7) {
        const int car = trunkCar();
        if (!car) return toast("Stand at your car's trunk to swap guns.");
        g::SET_VEHICLE_DOOR_OPEN(car, 5, false, false);
        return menuShow(trunkPage());
    }
    if (const unsigned gun = onMe().gun[i - 1]) hold(gun);
}
static void wheelDraw() {
    static constexpr float CX = 0.5f, CY = 0.5f, RING = 0.26f;
    const float wide = squash();
    g::DRAW_RECT(0.5f, 0.5f, 1, 1, 10, 6, 20, 120, false);
    const int car = myCar(), tabs = car ? 3 : 2;
    for (int t = 0; t < tabs; ++t) {
        const float x = CX + (t - (tabs - 1) / 2.0f) * 0.2f * wide;
        const bool on = t == wheel.tab;
        drawText(TABS[t], x, 0.105f, 0.42f, 4, on ? 255 : 170, on ? 255 : 170, on ? 255 : 180, on ? 255 : 170, 1);
        if (on) g::DRAW_RECT(x, 0.14f, 0.12f * wide, 0.004f, PINK.r, PINK.g, PINK.b, 255, false);
    }
    drawText(onPad() ? "RB" : "E", CX + (tabs * 0.1f + 0.05f) * wide, 0.108f, 0.36f, 4, 170, 170, 180, 220, 1);
    drawText("$" + std::to_string(std::max(0, cashNow())), 0.985f, 0.085f, 0.5f, 4, 150, 230, 150, 255, 2);
    std::string title, note;
    for (int i = 0; i < 8; ++i) {
        std::string name, under; bool there = true;
        if (wheel.tab == ItemTab) {
            name = ITEM[i].name; there = !ITEM[i].most || left_[i];
            if (ITEM[i].most) under = "x" + std::to_string(left_[i]);
            if (i == wheel.pick) note = ITEM[i].hint;
        } else if (wheel.tab == CarTab) name = PART[i];
        else if (i == 0) name = "Unarmed";
        else if (i == 7) { name = "Trunk"; there = trunkCar() != 0; if (i == wheel.pick) note = there ? "Swap guns" : "Stand at your car's trunk"; }
        else {
            const unsigned gun = onMe().gun[i - 1];
            const Mine *m = gun ? gunBy(gun) : nullptr;
            static constexpr const char *EMPTY[] = {"Pistol", "Pistol", "Long gun", "Long gun", "Melee", "Thrown"};
            name = m ? m->name : EMPTY[i - 1]; there = m;
            if (m && m->group != Melee) under = std::to_string(g::GET_AMMO_IN_PED_WEAPON(me(), gun));
            if (!m && i == wheel.pick) note = "Empty";
        }
        const float turn = i * 0.7853982f, x = CX + std::sin(turn) * RING * wide, y = CY - std::cos(turn) * RING;
        const bool on = i == wheel.pick;
        card(x, y, on ? 0.176f : 0.164f, on ? 0.118f : 0.108f, on ? PINK : DARK, on ? 240 : 210);
        const Tint c = there ? WHITE : GREY;
        const auto space = name.size() > 14 ? name.find(' ', 3) : std::string::npos;       // long names take two lines
        if (space == std::string::npos) drawText(name, x, y - 0.018f, 0.3f, 0, c.r, c.g, c.b, 255, 1);
        else { drawText(name.substr(0, space), x, y - 0.032f, 0.28f, 0, c.r, c.g, c.b, 255, 1); drawText(name.substr(space + 1), x, y - 0.013f, 0.28f, 0, c.r, c.g, c.b, 255, 1); }
        if (!under.empty()) drawText(under, x, y + 0.012f, 0.32f, 4, c.r, c.g, c.b, 220, 1);
        if (on) title = name;
    }
    if (!title.empty()) drawText(title, CX, CY - 0.03f, 0.55f, 4, 255, 255, 255, 255, 1);
    if (!note.empty()) drawText(note, CX, CY + 0.012f, 0.3f, 0, 200, 200, 210, 255, 1);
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
    if (!wheel.open) { wheel = {true, car ? CarTab : GunTab, -1, 0, 0}; g::TRIGGER_SCREENBLUR_FADE_IN(150); click("SELECT"); }
    block({1, 2, 24, 25, 38, 44, 45, 46, 51, 52, 68, 69, 70, 80, 85, 86, 91, 92, 106, 114, 140, 141, 142, 206, 257, 263, 264});
    if (next.hit(pad ? g::IS_DISABLED_CONTROL_PRESSED(2, 206) || g::IS_CONTROL_PRESSED(2, 206) : keyDown('E'))) { wheel.tab = (wheel.tab + 1) % (car ? 3 : 2); wheel.pick = -1; wheel.x = wheel.y = 0; click("NAV_LEFT_RIGHT"); }
    if (wheel.tab == CarTab && !car) wheel.tab = GunTab;
    const float dx = g::GET_DISABLED_CONTROL_NORMAL(0, 1), dy = g::GET_DISABLED_CONTROL_NORMAL(0, 2);
    if (pad) { wheel.x = dx; wheel.y = dy; } else { wheel.x += dx * 0.6f; wheel.y += dy * 0.6f; }
    const float far = std::sqrt(wheel.x * wheel.x + wheel.y * wheel.y);
    if (far > 1) { wheel.x /= far; wheel.y /= far; }
    int pick = wheel.pick;
    if (far > 0.5f) pick = static_cast<int>(std::lround(std::atan2(wheel.x, -wheel.y) / 0.7853982f) + 8) % 8;
    if (up || down) { pick = (std::max(pick, up ? 0 : -1) + (up ? 7 : 1)) % 8; wheel.x = wheel.y = 0; }
    if (pick != wheel.pick) { wheel.pick = pick; click("NAV_UP_DOWN"); }
    wheelDraw();
}

// ---- People: hold aim with empty hands near someone, then pick what to say or do.
struct Met { int insults = 0; bool tied = false, robbed = false; unsigned long long until = 0; const char *answer = nullptr, *backup = nullptr, *move = nullptr; unsigned long long at = 0; };
static std::map<int, Met> met;                 // people we've taken over from the game for a while
enum Holding { Nobody, Shield, Shoulder };
static int heldPed; static Holding holding_;
static constexpr const char *HOSTAGE = "anim@gangops@hostage@", *CARRY = "missfinale_c2mcs_1", *CUFFED = "mp_arresting";
static struct { int ped = 0, stars = 0; unsigned long long calls = 0; } witness;

static Met &meet(int ped, int ms) {
    Met &m = met[ped];
    if (!m.until) { g::SET_ENTITY_AS_MISSION_ENTITY(ped, true, true); g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped, true); }
    m.until = nowMs() + ms;
    return m;
}
static void forget(int ped) {
    if (!g::DOES_ENTITY_EXIST(ped)) return;
    g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped, false);
    g::SET_ENTITY_AS_NO_LONGER_NEEDED(&ped);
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
    m.robbed = true;
    const int cash = 20 + dice(280);
    if (pay(cash)) toast("You took $" + std::to_string(cash) + ".");
    say(ped, "GUN_BEG", "GENERIC_FRIGHTENED_HIGH");
}
struct Option { const char *label; std::function<void()> run; };
static std::vector<Option> optionsFor(int ped, bool gun) {
    std::vector<Option> o;
    if (holding_ == Shield) return {
        {"Let go", [] { const int p = heldPed; letGo(); g::TASK_SMART_FLEE_PED(p, me(), 80, 15000, false, false); met[p].until = nowMs() + 15000; }},
        {"Tie up", [] { const int p = heldPed; letGo(); Met &m = meet(p, 600000); m.tied = true; g::TASK_STAND_STILL(p, -1); if (witness.ped == p) witness.ped = 0; }},
        {"Take their cash", [] { takeCash(heldPed, met[heldPed]); }},
        {"Shove", [] { met[heldPed].until = nowMs() + 9000; letGo(true); }}};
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
            g::TASK_HANDS_UP(ped, 9000, me(), -1, false); takeCash(ped, m);
        }}); return o; }
    if (isCop(ped)) {
        if (stars == 1) o.push_back({"Defuse", [ped] {
            say(me(), "GENERIC_THANKS"); gesture(me(), "gesture_easy_now");
            if (dice(10) < 6) { sixCalm(); say(ped, "GENERIC_WHATEVER"); toast("They let it go."); } else { say(ped, "GENERIC_INSULT_MED"); toast("They aren't buying it."); }
        }});
        return o;
    }
    const bool angry = it != met.end() && it->second.insults;
    o.push_back({"Greet", [ped] { Met &m = meet(ped, 9000); say(me(), "GENERIC_HI"); gesture(me(), "gesture_hello"); answer(ped, m, m.insults ? "GENERIC_WHATEVER" : "GENERIC_HI", "GENERIC_HOWS_IT_GOING", "gesture_hello"); }});
    o.push_back({"Antagonize", [ped] {
        Met &m = meet(ped, 15000);
        say(me(), "GENERIC_INSULT_MED"); gesture(me(), "gesture_you_hard");
        if (++m.insults < 2) return answer(ped, m, "PROVOKE_GENERIC", "GENERIC_INSULT_MED", "gesture_what_hard");
        if (ped % 3) { say(ped, "FIGHT", "GENERIC_CURSE_HIGH"); g::TASK_COMBAT_PED(ped, me(), 0, 16); }
        else { say(ped, "GENERIC_FRIGHTENED_HIGH", "GENERIC_SHOCKED_HIGH"); g::TASK_SMART_FLEE_PED(ped, me(), 60, 12000, false, false); }
    }});
    if (angry || witness.ped == ped) o.push_back({"Defuse", [ped] {
        Met &m = meet(ped, 8000);
        say(me(), "GENERIC_THANKS"); gesture(me(), "gesture_easy_now");
        if (dice(10) < 7) { m.insults = 0; g::CLEAR_PED_TASKS(ped); if (witness.ped == ped) { witness.ped = 0; toast("They won't call the police."); } answer(ped, m, "APOLOGY_NO_TROUBLE", "GENERIC_WHATEVER", "gesture_easy_now"); }
        else answer(ped, m, "GENERIC_INSULT_MED", nullptr, "gesture_no_way");
    }});
    else o.push_back({"Question", [ped] { Met &m = meet(ped, 11000); gesture(me(), "gesture_what_soft"); answer(ped, m, "CHAT_STATE", "GENERIC_WHATEVER", ped % 2 ? "gesture_shrug_soft" : "gesture_point"); }});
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
        if (d >= reach || !watching(mine, at) || g::IS_PED_DEAD_OR_DYING(ped, true) || g::IS_PED_IN_ANY_VEHICLE(ped, false) || isMine(ped) || (g::IS_ENTITY_A_MISSION_ENTITY(ped) && !met.count(ped))) continue;
        reach = d; best = ped;
    }
    return best;
}
static void peopleTickSix() {
    static Press keys[4];
    static int focus = 0; static unsigned long long looked = 0;
    const auto t = nowMs();
    for (auto it = met.begin(); it != met.end();) {
        const int ped = it->first; Met &m = it->second;
        const bool gone = !g::DOES_ENTITY_EXIST(ped) || g::IS_PED_DEAD_OR_DYING(ped, true);
        if (ped == heldPed && gone) letGo();
        if (gone || (ped != heldPed && (t > m.until || distanceTo(ped) > 70))) { forget(ped); it = met.erase(it); continue; }
        if (m.answer && t >= m.at) { say(ped, m.answer, m.backup); gesture(ped, m.move); m.answer = nullptr; }
        if (m.tied && ped != heldPed && !g::IS_ENTITY_PLAYING_ANIM(ped, CUFFED, "idle", 3)) play(ped, CUFFED, "idle", 49);
        ++it;
    }
    if (heldPed && (myCar() || g::IS_PED_RAGDOLL(me()) || g::IS_PED_SWIMMING(me()))) letGo();
    if (heldPed) {                             // keep both of you in the pose
        const bool shield = holding_ == Shield;
        if (shield) g::SET_POLICE_IGNORE_PLAYER(g::PLAYER_ID(), true);                  // they won't risk the shot
        if (!g::IS_ENTITY_PLAYING_ANIM(me(), shield ? HOSTAGE : CARRY, shield ? "perp_idle" : "fin_c2_mcs_1_camman", 3)) play(me(), shield ? HOSTAGE : CARRY, shield ? "perp_idle" : "fin_c2_mcs_1_camman", 49);
        if (!g::IS_ENTITY_PLAYING_ANIM(heldPed, shield ? HOSTAGE : "nm", shield ? "victim_idle" : "firemans_carry", 3)) play(heldPed, shield ? HOSTAGE : "nm", shield ? "victim_idle" : "firemans_carry", shield ? 49 : 33);
        block({21, 22, 23, 24, 25, 37, 44, 75});
    }
    if (menuOpen() || wheel.open || myCar()) { focus = 0; return; }
    const bool gun = g::IS_PED_ARMED(me(), 4), aiming = held(25);
    if (!heldPed) {
        if (!aiming) { focus = 0; return; }
        if (t >= looked) { looked = t + 150; focus = someoneAhead(gun ? 9.0f : 4.5f); }
    }
    if (!heldPed && !focus) return;
    if (focus && !g::DOES_ENTITY_EXIST(focus)) { focus = 0; return; }
    const auto options = optionsFor(focus, gun && !heldPed);
    if (options.empty()) return;
    // Keyboard E R F G; controller A X Y B. A gun in your hand keeps R and X for reloading, and then there's only one choice.
    static constexpr int KEYS[] = {'E', 'R', 'F', 'G'}, PADS[] = {201, 203, 204, 202};
    static constexpr const char *KEYNAME[] = {"E", "R", "F", "G"}, *PADNAME[] = {"A", "X", "Y", "B"};
    if (gun && options.size() == 1) block({21, 38, 46, 51}); else block({21, 22, 23, 24, 25, 38, 44, 45, 46, 47, 51, 52, 58, 80, 140, 141, 142, 143, 257, 263, 264});
    const bool pad = onPad();
    int chosen = -1;
    const float wide = squash(), h = 0.036f, top = 0.90f - h * options.size();
    for (size_t i = 0; i < options.size(); ++i) {
        const float y = top + h * i;
        g::DRAW_RECT(0.985f - 0.14f * wide, y + h / 2, 0.28f * wide, h - 0.004f, DARK.r, DARK.g, DARK.b, 190, false);
        g::DRAW_RECT(0.985f - 0.018f * wide, y + h / 2, 0.036f * wide, h - 0.004f, PINK.r, PINK.g, PINK.b, 235, false);
        drawText(pad ? PADNAME[i] : KEYNAME[i], 0.985f - 0.018f * wide, y + 0.004f, 0.36f, 4, 255, 255, 255, 255, 1);
        drawText(options[i].label, 0.985f - 0.046f * wide, y + 0.004f, 0.36f, 4, 240, 240, 245, 255, 2);
        if (keys[i].hit(pad ? g::IS_DISABLED_CONTROL_PRESSED(2, PADS[i]) || g::IS_CONTROL_PRESSED(2, PADS[i]) : keyDown(KEYS[i]))) chosen = static_cast<int>(i);
    }
    if (chosen >= 0) options[chosen].run();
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
static void sixCloseFile() { for (auto &f : file) f = {}; fileUntil = 0; worst = 0; sixth = false; spottedSince = 0; }
void sixCalm() { g::CLEAR_PLAYER_WANTED_LEVEL(g::PLAYER_ID()); starsWere = 0; sixCloseFile(); }
static void setStars(int n) { g::SET_PLAYER_WANTED_LEVEL(g::PLAYER_ID(), n, false); g::SET_PLAYER_WANTED_LEVEL_NOW(g::PLAYER_ID(), false); starsWere = n; }
static bool sees(int ped) { return g::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(ped, me(), 17); }
static bool copSees(float reach) { int n = 0; for (int ped : closestPeds(reach)) if (isCop(ped) && ++n <= 6 && sees(ped)) return true; return false; }

static void policeTick() {
    static unsigned long long next = 0;
    const int player = g::PLAYER_ID();
    const auto t = nowMs();
    int stars = g::GET_PLAYER_WANTED_LEVEL(player);
    if (g::IS_PLAYER_DEAD(player) || g::IS_PLAYER_BEING_ARRESTED(player, true)) { sixCloseFile(); witness.ped = 0; starsWere = stars; return; }
    // Small crimes need a witness. Three stars or more at once is an alarm or a restricted place, and those know already.
    if (stars && !starsWere && stars <= 2 && !menuOpen()) {
        if (!copSees(60)) {
            int who = 0; bool other = false;
            if (!witness.ped) for (int ped : closestPeds(40)) if (ped != heldPed && !met.count(ped) && g::IS_PED_HUMAN(ped) && !g::IS_PED_IN_ANY_VEHICLE(ped, false) && sees(ped)) { who = ped; break; }
            if (!who && !witness.ped) { static int all[256]; const int n = worldGetAllPeds(all, 256); for (int i = 0; i < n && !other; ++i) other = all[i] != me() && g::IS_ENTITY_A_MISSION_ENTITY(all[i]) && !met.count(all[i]) && distanceTo(all[i]) < 15; }
            if (!other) {                      // a shop's own people have an alarm
                g::CLEAR_PLAYER_WANTED_LEVEL(player);
                if (who) {
                    meet(who, 20000); witness = {who, stars, t + 8000};
                    g::CLEAR_PED_TASKS(who); g::TASK_START_SCENARIO_IN_PLACE(who, "WORLD_HUMAN_STAND_MOBILE", 0, true); say(who, "PHONE_CALL_COPS", "GENERIC_SHOCKED_HIGH");
                    toast("Someone saw you and is calling the police.");
                } else if (witness.ped) witness.stars = std::max(witness.stars, stars);
                else { static unsigned long long told = 0; if (t > told) { told = t + 30000; toast("Nobody saw that."); } }
                stars = 0;
            }
        }
    }
    if (witness.ped) {
        const int ped = witness.ped;
        if (!g::DOES_ENTITY_EXIST(ped) || g::IS_PED_DEAD_OR_DYING(ped, true) || g::IS_PED_RAGDOLL(ped) || heldPed == ped || g::IS_PED_FLEEING(ped)) witness.ped = 0;
        else {
            const Vec3 at = g::GET_ENTITY_COORDS(ped, false);
            g::DRAW_MARKER(0, at.x, at.y, at.z + 1.3f, 0, 0, 0, 0, 0, 0, 0.3f, 0.3f, 0.3f, PINK.r, PINK.g, PINK.b, 220, true, true, 2, false, nullptr, nullptr, false);
            drawText("Calling the police: " + std::to_string((witness.calls > t ? witness.calls - t : 0) / 1000 + 1), 0.5f, 0.86f, 0.42f, 4, 255, 150, 190, 255, 1);
            if (t >= witness.calls) {
                stars = witness.stars; witness.ped = 0; setStars(stars);
                for (int d : {Clothes, Car}) if (looks(d)) file[d] = {true, looks(d)};
            }
        }
    }
    if (t >= next) {
        next = t + 300;
        bool any = false; for (int d = 0; d < DETAILS; ++d) any |= file[d].known;
        seen = (stars || any) && copSees(stars ? 70.0f : 28.0f);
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
    const float wide = squash(), y = 0.06f, step = 0.031f * wide;
    const bool blink = t / 400 % 2;
    const int shown = stars >= 5 && sixth ? 6 : stars;
    for (int i = 0; i < 6; ++i) {
        const bool on = 5 - i < shown;          // they fill from the right, like the game's
        const Tint c = !on ? Tint{70, 70, 82} : sixth ? Tint{255, 60, 60} : seen || blink ? WHITE : GREY;
        star(0.976f - (5 - i) * step, y, 0.0135f, c, on ? 255 : 130);
    }
    float x = 0.976f - 5.8f * step;
    for (int d = DETAILS - 1; d >= 0; --d) if (file[d].known) {
        const float w = (0.018f + 0.0115f * std::string_view(DETAIL[d]).size()) * wide;
        const bool same = matches(d);
        g::DRAW_RECT(x - w / 2, y, w, 0.024f, same ? PINK.r : 40, same ? PINK.g : 40, same ? PINK.b : 50, same ? 225 : 170, false);
        drawText(DETAIL[d], x - w / 2, y - 0.0125f, 0.29f, 4, 255, 255, 255, same ? 255 : 120, 1);
        x -= w + 0.006f * wide;
    }
}

// ---- Crouching
static bool low;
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
    const auto settle = [&] { if (paid >= 1) { pay(-static_cast<int>(paid)); toast("Fuel: $" + std::to_string(static_cast<int>(paid)) + "."); } paid = 0; };
    bool pump = false;
    if (speed < 1) { const Vec3 at = g::GET_ENTITY_COORDS(car, false); for (const auto &p : PUMPS) pump |= apart(at, vec(p[0], p[1], p[2])) < 14; }
    if (pump && fuel < 0.98f && !menuOpen() && !wheel.open) {
        drawText(onPad() ? "Hold A to fill up" : "Hold E to fill up", 0.5f, 0.88f, 0.45f, 4, 255, 255, 255, 255, 1);
        block({38, 46, 51, 86});
        const bool filling = onPad() ? g::IS_CONTROL_PRESSED(2, 201) || g::IS_DISABLED_CONTROL_PRESSED(2, 201) : keyDown('E');
        if (filling) { const float more = std::min(1 - fuel, dt * 0.2f); fuel += more; paid += more * 80; warned = false; }
        else settle();
    } else settle();
    if (fuel > 0.25f && !pump) return;
    const float wide = squash();
    g::DRAW_RECT(0.5f, 0.945f, 0.2f * wide, 0.012f, 20, 20, 28, 200, false);
    g::DRAW_RECT(0.5f - 0.1f * wide * (1 - fuel), 0.945f, 0.2f * wide * fuel, 0.008f, fuel < 0.1f ? 255 : PINK.r, fuel < 0.1f ? 60 : PINK.g, fuel < 0.1f ? 60 : PINK.b, 255, false);
}

static void everythingBack() {
    wheelClose(false); letGo(); stand();
    for (const auto &e : met) forget(e.first);
    met.clear(); witness.ped = 0; sixCloseFile(); starsWere = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
}
void sixTick() {
    static bool was = false; static int day = -1;
    const bool on = six && !g::GET_MISSION_FLAG() && !chaosLeft() && !g::IS_CUTSCENE_PLAYING() && !g::IS_PLAYER_DEAD(g::PLAYER_ID());
    if (!on) { if (was) { was = false; everythingBack(); } return; }
    if (g::IS_PAUSE_MENU_ACTIVE()) return wheelClose(false);
    if (!was) { was = true; g::REQUEST_CLIP_SET("move_ped_crouched"); g::REQUEST_CLIP_SET("move_ped_crouched_strafing"); starsWere = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()); }
    if (const int today = g::GET_CLOCK_DAY_OF_MONTH(); today != day) { day = today; for (int i = 0; i < ITEMS; ++i) left_[i] = ITEM[i].most; }
    if (wheelOn) wheelTick(); else wheelClose(false);
    if (peopleOn && !peopleAreFighting()) peopleTickSix(); else if (heldPed) letGo();
    if (policeOn) policeTick();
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
        row("Talk to someone", "Aim with empty hands", "Stand close and look at them.");
        row("Rob someone", "Aim a gun, then E / A", "One in five fights back.");
        row("Crouch", "Ctrl / left stick", "Press again to stand up.");
        row("Fill up", "Hold E / A", "Stop at a gas station.");
    }
    return p;
}
Page &sixPage() {
    static Page p;
    if (p.items.empty()) {
        p.title = "GTA 6 mode";
        remember("Six", &six); remember("SixWheel", &wheelOn, true); remember("SixPeople", &peopleOn, true); remember("SixPolice", &policeOn, true); remember("SixCrouch", &crouchOn, true); remember("SixFuel", &fuelOn, true);
        p.items = {
            toggle("GTA 6 mode", "Turns on everything below. Pauses during missions.", &six),
            link("Controls", "Which buttons do what.", &howPage()),
            toggle("Weapon and item wheel", "2 pistols and 2 long guns on you, the rest in your trunk.", &wheelOn),
            toggle("Talk to people", "Greet, antagonize, question, grab, tie up, rob.", &peopleOn),
            toggle("Smarter police", "Witnesses, six stars, and they remember your look.", &policeOn),
            toggle("Crouch", "Real crouching instead of the sneaky walk.", &crouchOn),
            toggle("Fuel", "Fill up now and then. A tank lasts over half an hour.", &fuelOn),
        };
        whenOff(everythingBack);
    }
    return p;
}
