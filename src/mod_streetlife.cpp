// Street life: small scenes that turn up on the road ahead, one at a time. One table places them, one switch plays them.
#include "mods.h"
#include "natives.h"
#include <cmath>

namespace {                                    // several of these files use the same names
struct Spot { const char *model; float right, ahead, turn; const char *doing = nullptr; };
struct Scene { const char *name; Spot cars[4], peds[8]; };
enum { MEET, TAKEOVER, MUGGING, ARREST, BENDER, RACE, PARTY, BUSKER, BROKEN, FOOD, FIGHT, STRANGER, SCENES };

static constexpr const char *STAND = "WORLD_HUMAN_STAND_MOBILE", *SMOKE = "WORLD_HUMAN_SMOKING", *DRINK = "WORLD_HUMAN_DRINKING",
    *CHEER = "WORLD_HUMAN_CHEERING", *FILM = "WORLD_HUMAN_MOBILE_FILM_SHOCKING", *DANCE = "WORLD_HUMAN_PARTYING",
    *HIM = "a_m_y_hipster_01", *HER = "a_f_y_hipster_02", *GUY = "a_m_y_downtown_01", *LADY = "a_f_y_business_01", *COP = "s_m_y_cop_01",
    *BOY = "a_m_y_beach_01", *GIRL = "a_f_y_beach_01";
static const Scene TABLE[SCENES] = {      // the first ped is the one you deal with
    {"Car meet", {{"adder", 6, -6, 30}, {"zentorno", 6, 0, 45}, {"banshee", 6, 6, 60}, {"dominator", 6, 12, 40}},
        {{HIM, 9, 0, 90, STAND}, {HER, 9, 2, 120, DRINK}, {GUY, 9, -4, 60, SMOKE}, {LADY, 9, 6, 100, FILM}, {BOY, 10, 9, 90, DRINK}}},
    {"Street takeover", {{"dominator", 0, 0, 0}},
        {{HIM, 9, 0, 90, CHEER}, {HER, 9, 3, 100, FILM}, {GUY, -9, 0, 270, CHEER}, {GIRL, -9, -3, 260, FILM}, {BOY, 8, -5, 60, CHEER}}},
    {"Bag snatcher", {}, {{"g_m_y_ballaeast_01", 7, 2, 0}, {LADY, 7, 0, 0}}},
    {"Roadside arrest", {{"police", 6, -5, 0}}, {{"a_m_y_skater_01", 8, 2, 90}, {COP, 8, 0, 0, "WORLD_HUMAN_COP_IDLES"}, {COP, 10, 2, 90, "WORLD_HUMAN_COP_IDLES"}}},
    {"Fender bender", {{"blista", 3, 0, 0}, {"emperor", 3, -4.6f, 8}}, {{GUY, 6, -1, 180}, {LADY, 6, -3, 0}}},
    {"Street race", {{"elegy2", -2, 0, 0}, {"sultan", 2, 0, 0}, {"kuruma", 0, -8, 0}}, {{HIM, -2, 0, 0}, {GUY, 2, 0, 0}, {HER, 0, -8, 0}}},
    {"Corner party", {{"sultan", 6, -5, 0}}, {{GIRL, 9, 0, 0, DANCE}, {BOY, 9, 2, 180, DANCE}, {HER, 11, 1, 90, DANCE}, {HIM, 8, 3, 200, DRINK}, {LADY, 11, -2, 45, DANCE}, {GUY, 12, 3, 135, DRINK}}},
    {"Busker", {}, {{"a_m_y_hippy_01", 9, 0, 90, "WORLD_HUMAN_MUSICIAN"}, {LADY, 7, 1, 270, STAND}, {GUY, 7, -1, 280, SMOKE}, {GIRL, 7, 0, 260, CHEER}}},
    {"Broken down car", {{"emperor", 4, 0, 0}}, {{GUY, 5, 3, 180, STAND}}},
    {"Food stall", {{"taco", 7, 0, 0}}, {{HIM, 9.5f, 0, 90, STAND}, {LADY, 10.5f, 0, 90, STAND}, {BOY, 11.5f, 0, 90, SMOKE}, {GIRL, 12.5f, 0, 90, DRINK}}},
    {"Bar fight", {}, {{GUY, 8, 0, 0}, {"a_m_y_musclbeac_01", 8, 1.5f, 180}, {HER, 11, 0, 90, FILM}, {BOY, 10, -3, 45, FILM}, {GIRL, 10, 4, 135, FILM}}},
    {"Stranger", {}, {{"a_m_m_tramp_01", 8, 0, 90, SMOKE}}},
};

static bool on = true, onMap = true, posing;
static int often = 1, choicePick, wanted = -1, now = -1, step, bag, blip;
static unsigned gen;
static unsigned long long nextAt, stepAt, born, checkAt;
static Stuff stuff; static int cars[4], peds[8]; static Vec3 spot; static float road;

static void wait_() { static constexpr int GAP[] = {300000, 120000, 60000}; nextAt = nowMs() + GAP[often % 3] + dice(GAP[often % 3] / 2); }
static void task(int ped, const char *doing) { if (alive(ped)) g::TASK_START_SCENARIO_IN_PLACE(ped, doing, 0, true); }
static void unpose() { if (posing) { posing = false; g::CLEAR_PED_TASKS(me()); } }
static void reset() {
    unpose();
    if (cars[0] && g::DOES_ENTITY_EXIST(cars[0])) g::SET_VEHICLE_RADIO_LOUD(cars[0], false);
    now = -1; step = bag = blip = 0;
    for (int &c : cars) c = 0;
    for (int &p : peds) p = 0;
}
static void stop() { ++gen; wanted = -1; nextAt = 0; unpose(); if (now >= 0) reset(); stuff.clear(); }
static void walk(int ped) {
    if (!alive(ped)) return;
    g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped, false);
    if (!g::IS_PED_IN_ANY_VEHICLE(ped, false)) { g::CLEAR_PED_TASKS(ped); g::TASK_WANDER_STANDARD(ped, 10.0f, 10); }
}
// The clean end: nobody vanishes, they just become the city's again.
static void finish() {
    for (int p : peds) { walk(p); stuff.letGo(p); }
    reset();
    while (!stuff.things.empty()) stuff.letGo(stuff.things.back());
    while (!stuff.blips.empty()) stuff.unblip(stuff.blips.back());
    wait_();
}
static void drive(int i, float speed) {
    if (alive(peds[i]) && g::DOES_ENTITY_EXIST(cars[i])) g::TASK_VEHICLE_DRIVE_WANDER(peds[i], cars[i], speed, speed > 25 ? 786468 : 786603);
}
static Vec3 place(float right, float ahead) {
    const float a = road * 0.01745f;
    return vec(spot.x + std::cos(a) * right - std::sin(a) * ahead, spot.y + std::sin(a) * right + std::cos(a) * ahead, spot.z);
}

static bool calm() {
    return !activityOn() && !g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) && !g::IS_ENTITY_IN_WATER(me()) && !g::GET_INTERIOR_FROM_ENTITY(me());
}

static void start(int which) {
    const float face = g::GET_ENTITY_HEADING(me()) * 0.01745f, far = 50.0f + dice(31);
    const Vec3 mine = myPlace();
    if (!roadNear(vec(mine.x - std::sin(face) * far, mine.y + std::cos(face) * far, mine.z), &spot, &road)) return;
    if (const float d = apart(mine, spot); d < 35 || d > 110) return;
    const Scene &s = TABLE[which];
    const unsigned mineGen = ++gen;
    now = which; step = 0; born = stepAt = nowMs();
    for (int i = 0; i < 4 && s.cars[i].model; ++i) {
        const Spot &c = s.cars[i];
        const int made = stuff.car(c.model, place(c.right, c.ahead), road + c.turn);
        if (gen != mineGen) return stuff.clear();
        cars[i] = made;
    }
    for (int i = 0; i < 8 && s.peds[i].model; ++i) {
        const Spot &p = s.peds[i];
        const int made = stuff.ped(p.model, place(p.right, p.ahead), road + p.turn);
        if (gen != mineGen) return stuff.clear();
        peds[i] = made;
        if (!made) continue;
        g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(made, true);
        if (p.doing) task(made, p.doing);
    }
    if (!peds[0]) return finish();
    const auto has = [](int i) { return cars[i] && g::DOES_ENTITY_EXIST(cars[i]); };
    const auto seat = [&](int i) { if (has(i) && alive(peds[i])) g::SET_PED_INTO_VEHICLE(peds[i], cars[i], -1); };
    const auto fight = [](int a, int b) { if (alive(peds[a]) && alive(peds[b])) g::TASK_COMBAT_PED(peds[a], peds[b], 0, 16); };
    switch (which) {
    case MEET: case PARTY:
        for (int i = 0; i < 4; ++i) if (has(i)) g::SET_VEHICLE_ENGINE_ON(cars[i], true, true, false);
        if (has(0)) { g::SET_VEH_RADIO_STATION(cars[0], "RADIO_09_HIPHOP_OLD"); g::SET_VEHICLE_RADIO_LOUD(cars[0], true); }
        if (which == MEET && has(1)) g::SET_VEHICLE_DOOR_OPEN(cars[1], 4, false, false);
        break;
    case TAKEOVER:                                          // the last seat in the list drives
        if (has(0)) { const int d = stuff.ped(HIM, spot); if (gen != mineGen) return stuff.clear(); peds[5] = d; if (d) g::SET_PED_INTO_VEHICLE(d, cars[0], -1); }
        break;
    case MUGGING: if (alive(peds[1])) g::TASK_SMART_FLEE_PED(peds[0], peds[1], 200.0f, -1, false, false); task(peds[1], FILM); break;
    case ARREST: if (has(0)) g::SET_VEHICLE_SIREN(cars[0], true); g::TASK_HANDS_UP(peds[0], -1, peds[1], -1, 0); break;
    case RACE: for (int i = 0; i < 3; ++i) { seat(i); drive(i, 40); } break;
    case BROKEN: if (has(0)) { g::SET_VEHICLE_DOOR_OPEN(cars[0], 4, false, false); g::SET_VEHICLE_ENGINE_HEALTH(cars[0], 200); } break;
    case FIGHT: fight(0, 1); fight(1, 0); break;
    default: break;
    }
}

static bool buy(int cost) {
    if (cashNow() >= cost && pay(-cost)) return true;
    toast("You can't afford it."); return false;
}
static void earn(int low, int high, const char *why) { const int sum = low + dice(high - low + 1); pay(sum); toast(std::string(why) + " " + money(sum) + "."); }
static void leave(const char *text) { toast(text); finish(); }

// One or two choices per scene. step counts how far it has got.
static void play_(float near) {
    const bool close = near < 12, foot = !myCar();
    const unsigned long long t = nowMs(), age = t - born;
    switch (now) {
    case MEET:
        if (alive(peds[4]) && t > stepAt) { stepAt = t + 2500; if (cars[2] && g::DOES_ENTITY_EXIST(cars[2])) g::START_VEHICLE_HORN(cars[2], 300, 0, false); }
        if (close && !step && ask(Key::E, "Join the meet")) { step = 1; for (int p : peds) task(p, CHEER); toast("They like your style."); }
        if (close && step < 2 && ask(Key::R, "Bet $200 on an engine") && buy(200)) { step = 2; if (dice(2)) earn(500, 500, "Yours was the loudest. You win"); else toast("Your pick stalled. The money is gone."); }
        break;
    case TAKEOVER:
        if (step < 2 && t > stepAt && alive(peds[5]) && g::DOES_ENTITY_EXIST(cars[0])) { stepAt = t + 1000; g::TASK_VEHICLE_TEMP_ACTION(peds[5], cars[0], 7, 1100); }
        if (close && !step && ask(Key::E, "Cheer them on")) { step = 1; say(peds[0], "GENERIC_HI"); toast("The crowd cheers with you."); }
        if (step < 2 && age > 30000) {
            step = 2;
            const unsigned mineGen = gen;
            const int car = stuff.car("police", place(0, -35), road);
            if (gen != mineGen) return stuff.clear();
            const int cop = stuff.ped(COP, place(3, -35));
            if (gen != mineGen) return stuff.clear();
            cars[1] = car; peds[6] = cop;
            if (car && cop) { g::SET_PED_INTO_VEHICLE(cop, car, -1); g::SET_VEHICLE_SIREN(car, true); g::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(cop, car, spot.x, spot.y, spot.z, 12.0f, 786603, 8.0f); }
            drive(0, 0); if (alive(peds[5]) && g::DOES_ENTITY_EXIST(cars[0])) g::TASK_VEHICLE_DRIVE_WANDER(peds[5], cars[0], 30.0f, 786468);
            for (int i = 0; i < 5; ++i) if (alive(peds[i])) g::TASK_SMART_FLEE_COORD(peds[i], spot.x, spot.y, spot.z, 80.0f, 15000, false, false);
            toast("The police are here."); stepAt = t + 12000;
        }
        if (step == 2 && t > stepAt) finish();
        break;
    case MUGGING:
        if (step == 0) {
            if (g::IS_PED_RAGDOLL(peds[0]) || !alive(peds[0]) || (foot && near < 2)) { step = 1; if (alive(peds[0])) g::TASK_HANDS_UP(peds[0], 5000, me(), -1, 0); toast("The thief dropped the bag."); }
        } else if (step == 1) {
            if (foot && near < 4 && ask(Key::E, "Take the bag")) { step = 2; walk(peds[0]); toast("Return it, or keep what's inside."); }
        } else if (alive(peds[1]) && distanceTo(peds[1]) < 6 && ask(Key::E, "Give it back")) { earn(300, 900, "A reward for your trouble:"); finish(); }
        else if (ask(Key::R, "Keep the bag")) { earn(400, 1200, "Inside the bag:"); crime(1, false); finish(); }
        break;
    case ARREST:
        if (close && !step && ask(Key::E, "Film it")) { step = 1; posing = foot; if (foot) task(me(), FILM); say(peds[1], "GENERIC_INSULT_MED"); }
        if (close && ask(Key::R, "Distract the police")) { g::TASK_SMART_FLEE_PED(peds[0], me(), 150.0f, -1, false, false); peds[0] = 0; crime(1, true); leave("The suspect slips away. The police saw you."); }
        if (now == ARREST && posing && ask(Key::G, "Stop filming")) unpose();
        break;
    case BENDER:
        if (t > stepAt) { stepAt = t + 2200; const int p = peds[(t / 2200) & 1]; if (alive(p)) { say(p, "GENERIC_INSULT_MED"); gesture(p, "gesture_damn"); } }
        if (close && !step && ask(Key::E, "Calm them down")) { earn(100, 250, "Both drivers thank you with"); finish(); }
        else if (close && !step && ask(Key::R, "Take a side")) { step = 1; if (alive(peds[0]) && alive(peds[1])) { g::TASK_COMBAT_PED(peds[0], peds[1], 0, 16); g::TASK_COMBAT_PED(peds[1], peds[0], 0, 16); } stepAt = t + 600000; toast("That made it worse."); }
        break;
    case RACE:
        if (!step && near < 100 && age < 8000 && ask(Key::E, "Bet $500 on a racer") && buy(500)) { step = 1; stepAt = t + 12000; bag = dice(3); }
        if (step == 1) hudLine("Waiting for the race result", GREY);
        if (step == 1 && t > stepAt) { step = 2; if (!bag) earn(1500, 1500, "Your racer won. You get"); else toast("Your racer lost."); }
        if (step != 1 && age > 20000) finish();
        break;
    case PARTY:
        if (close && foot && !posing && ask(Key::E, "Dance")) { posing = true; task(me(), DANCE); }
        else if (posing) { if (ask(Key::G, "Stop dancing") || !close) unpose(); }
        break;
    case BUSKER:
        if (close && step < 5 && ask(Key::E, "Tip $20") && buy(20)) { ++step; say(peds[0], "GENERIC_THANKS"); toast("The busker nods and keeps playing."); }
        break;
    case BROKEN:
        if (!step && close && foot && ask(Key::E, "Help fix the car")) { step = 1; stepAt = t + 6000; posing = true; task(me(), "WORLD_HUMAN_VEHICLE_MECHANIC"); }
        if (step == 1) {
            hudBar("Repair", 1.0f - (stepAt > t ? (stepAt - t) / 6000.0f : 0));
            if (!close || !foot) { step = 0; unpose(); }
            else if (t >= stepAt) {
                unpose();
                if (g::DOES_ENTITY_EXIST(cars[0])) { g::SET_VEHICLE_ENGINE_HEALTH(cars[0], 1000); g::SET_VEHICLE_DOOR_SHUT(cars[0], 4, false); if (alive(peds[0])) g::SET_PED_INTO_VEHICLE(peds[0], cars[0], -1); drive(0, 14); }
                earn(200, 600, "The engine runs. Your tip:"); finish();
            }
        }
        break;
    case FOOD:
        if (close && foot && !step && ask(Key::E, "Buy food for $10") && buy(10)) { step = 1; g::SET_ENTITY_HEALTH(me(), g::GET_ENTITY_MAX_HEALTH(me()), 0, 0); toast("Hot and good. You feel better."); }
        break;
    case FIGHT:
        if (close && foot && !step && ask(Key::E, "Break it up")) { walk(peds[0]); walk(peds[1]); earn(200, 400, "The doorman pays you"); finish(); }
        else if (close && foot && !step && ask(Key::R, "Film it too")) { step = 1; posing = true; task(me(), FILM); }
        if (now == FIGHT && posing && ask(Key::G, "Stop filming")) unpose();
        break;
    case STRANGER:
        if (!close || !foot) break;
        if (ask(Key::E, "Buy a surprise for $500") && buy(500)) {
            const int roll = dice(3);
            if (roll == 0) earn(900, 2000, "A roll of notes worth");
            else if (roll == 1) { g::SET_PED_ARMOUR(me(), 100); toast("An armor vest. Not bad."); }
            else toast("An empty box. The stranger shrugs.");
            finish();
        } else if (ask(Key::G, "No thanks")) finish();
        break;
    default: break;
    }
}

static void tick() {
    const unsigned long long t = nowMs();
    if (now < 0) {
        if (wanted < 0) {
            if (!on) { nextAt = 0; return; }
            if (!nextAt) wait_();
            if (t < nextAt) return;
        }
        const int asked = wanted; wanted = -1;
        if (!calm()) { if (asked >= 0) toast("Not here or not now."); nextAt = t + 10000; return; }
        start(asked >= 0 ? asked : dice(SCENES));
        if (now < 0) { nextAt = t + 10000; if (asked >= 0) toast("No room for it on this road."); }
        return;
    }
    if (t >= checkAt) { checkAt = t + 500; if (!calm()) return finish(); }
    // The thief is followed until he's caught, then the owner of the bag matters too.
    const int lead = now == MUGGING && step == 2 ? peds[1] : peds[0];
    const bool there = lead && g::DOES_ENTITY_EXIST(lead);
    const float near = there ? distanceTo(lead) : apart(myPlace(), spot);
    if (near > 220 || t - born > 150000 || (now != MUGGING && now != STRANGER && !there)) return finish();
    if (onMap && near < 70) { if (!blip && there) blip = stuff.blipOn(lead, 1, 8, TABLE[now].name); }
    else if (blip) { stuff.unblip(blip); blip = 0; }
    play_(near);
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Street life";
        remember("ModStreetlifeOn", &on, true); remember("ModStreetlifeMap", &onMap, true); rememberNumber("ModStreetlifeOften", &often, 3);
        std::vector<std::string> names;
        for (const Scene &s : TABLE) names.push_back(s.name);
        p.items = {
            toggle("Street life", "Scenes turn up on the road ahead by themselves.", &on, [] { nextAt = 0; if (!on && now >= 0) finish(); }),
            choice("How often", "How long between two scenes.", &often, {"Rarely", "Sometimes", "Often"}, [] { nextAt = 0; settingsSave(); }),
            toggle("Show on the map", "A pink dot when a scene is close.", &onMap),
            choice("Start one now", "Pick a scene and press Enter.", &choicePick, names, [] { if (!needSix()) return; if (now >= 0) finish(); wanted = choicePick; }, true),
            action("End this scene", "Everyone goes about their day.", [] { if (now >= 0) finish(); else toast("No scene is running."); }),
        };
    }
    return p;
}
}
const Mod streetlifeMod = {"Street life", "Fights, parties, muggings and street takeovers.", In::Six, page, tick, stop};
