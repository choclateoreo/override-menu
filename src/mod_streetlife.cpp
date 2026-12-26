// Street life: small scenes that turn up on the road ahead, one at a time. One table places them, one switch plays them.
#include "mods.h"
#include "natives.h"
#include <cmath>
#include <cstring>

namespace {                                    // several of these files use the same names
// Spots are metres from the kerb (right, into the pavement is plus) and along the road. Cars always park along the road.
struct Spot { const char *model; float right, ahead; const char *doing = nullptr; };
enum { CITY = 1, BEACH = 2, WILD = 4, ANY = 7, DAY = 1, NIGHT = 2, BOTH = 3 };
struct Scene { const char *name; int where, when; bool dry; Spot cars[4], peds[8]; };
enum { MEET, TAKEOVER, MUGGING, ARREST, BENDER, RACE, PARTY, BUSKER, BROKEN, FOOD, FIGHT, STRANGER, PROTEST, RIDER, THANKS, REVENGE, SCENES };

static constexpr const char *STAND = "WORLD_HUMAN_STAND_MOBILE", *SMOKE = "WORLD_HUMAN_SMOKING", *DRINK = "WORLD_HUMAN_DRINKING",
    *CHEER = "WORLD_HUMAN_CHEERING", *FILM = "WORLD_HUMAN_MOBILE_FILM_SHOCKING", *DANCE = "WORLD_HUMAN_PARTYING",
    *HIM = "a_m_y_hipster_01", *HER = "a_f_y_hipster_02", *GUY = "a_m_y_downtown_01", *LADY = "a_f_y_business_01", *COP = "s_m_y_cop_01",
    *BOY = "a_m_y_beach_01", *GIRL = "a_f_y_beach_01";
static const Scene TABLE[SCENES] = {      // the first ped is the one you deal with. The last two only happen because of what you did
    {"Car meet", CITY | BEACH, NIGHT, true, {{"adder", -3, -6}, {"zentorno", -3, 0}, {"banshee", -3, 6}, {"dominator", -3, 12}},
        {{HIM, 0, 0, STAND}, {HER, 1, 2, DRINK}, {GUY, 0, -4, SMOKE}, {LADY, 0, 6, FILM}, {BOY, 1, 9, DRINK}}},
    {"Street takeover", CITY, NIGHT, true, {{"dominator", -7, 0}},
        {{HIM, 0, 0, CHEER}, {HER, 0, 3, FILM}, {GUY, -14, 0, CHEER}, {GIRL, -14, -3, FILM}, {BOY, 0, -5, CHEER}}},
    {"Bag snatcher", CITY | BEACH, BOTH, false, {}, {{"g_m_y_ballaeast_01", 0, 2}, {LADY, 0, 0}}},
    {"Roadside arrest", ANY, BOTH, false, {{"police", -3, -6}}, {{"a_m_y_skater_01", 0, 2}, {COP, 0, 0, "WORLD_HUMAN_COP_IDLES"}, {COP, 1, 3, "WORLD_HUMAN_COP_IDLES"}}},
    {"Fender bender", CITY | WILD, DAY, false, {{"blista", -3, 0}, {"emperor", -3, -4.6f}}, {{GUY, 0, -1.5f}, {LADY, 0, -3}}},
    {"Street race", CITY | WILD, NIGHT, true, {{"elegy2", -7, 0}, {"sultan", -3.5f, 0}, {"kuruma", -3.5f, -8}}, {{HIM, -7, 0}, {GUY, -3.5f, 0}, {HER, -3.5f, -8}}},
    {"Corner party", CITY | BEACH, NIGHT, true, {{"sultan", -3, -6}},
        {{GIRL, 0, 0, DANCE}, {BOY, 0, 2, DANCE}, {HER, 2, 1, DANCE}, {HIM, -1, 3, DRINK}, {LADY, 2, -2, DANCE}, {GUY, 2, 3, DRINK}}},
    {"Busker", CITY | BEACH, DAY, true, {}, {{"a_m_y_hippy_01", 1, 0, "WORLD_HUMAN_MUSICIAN"}, {LADY, -1, 1, STAND}, {GUY, -1, -1, SMOKE}, {GIRL, -1, 0, CHEER}}},
    {"Broken down car", ANY, BOTH, false, {{"emperor", -3, 0}}, {{GUY, 0, 3, STAND}}},
    {"Food stall", CITY | BEACH, DAY, false, {{"taco", -3, 0}}, {{HIM, 0, 0, STAND}, {LADY, 0, 2, STAND}, {BOY, 0, 3, SMOKE}, {GIRL, 0, 4, DRINK}}},
    {"Bar fight", CITY, NIGHT, false, {}, {{GUY, 0, 0}, {"a_m_y_musclbeac_01", 0, 1.5f}, {HER, 2, 0, FILM}, {BOY, 1, -3, FILM}, {GIRL, 1, 4, FILM}}},
    {"Stranger", ANY, NIGHT, false, {}, {{"a_m_m_tramp_01", 0, 0, SMOKE}}},
    {"Silly protest", CITY, DAY, true, {}, {{HIM, 0, 0, CHEER}, {HER, 0, 2, CHEER}, {GUY, 0, -2, CHEER}, {LADY, 1, 1, FILM}, {BOY, 1, -1, CHEER}, {GIRL, 0, 4, CHEER}}},
    {"Delivery rider", CITY | BEACH, BOTH, false, {{"faggio", -2, 0}}, {{BOY, 0, 1, STAND}}},
    {"Old friend", ANY, BOTH, false, {}, {{LADY, 0, 0, STAND}}},
    {"Payback", ANY, BOTH, false, {}, {{"g_m_y_ballaeast_01", 0, 0}, {"g_m_y_ballaeast_01", 0, 2}}},
};
static constexpr const char *CHANT[] = {"Signs say free the pigeons", "Signs say Mondays are illegal", "Signs say more cheese on everything"};

static bool on = true, onMap = true, posing;
static int owed, grudge, turned, heading, score, often = 1, choicePick, wanted = -1, now = -1, step, bag, blip;
static unsigned gen; static bool racing; static Vec3 goal; static float kerb;
static unsigned long long nextAt, stepAt, born, checkAt;
static Stuff stuff; static int cars[4], peds[8]; static Vec3 spot; static float road;

static void wait_() { static constexpr int GAP[] = {300000, 120000, 60000}; nextAt = playMs() + static_cast<int>((GAP[often % 3] + dice(GAP[often % 3] / 2)) * pace()); }
static void task(int ped, const char *doing) { if (alive(ped)) g::TASK_START_SCENARIO_IN_PLACE(ped, doing, 0, true); }
static void unpose() { if (posing) { posing = false; g::CLEAR_PED_TASKS(me()); } }
static void reset() {
    unpose();
    if (racing) { racing = false; activityEnd(); }
    turned = score = 0;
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
    const float a = road * 0.01745f; right += kerb;
    return vec(spot.x + std::cos(a) * right - std::sin(a) * ahead, spot.y + std::sin(a) * right + std::cos(a) * ahead, spot.z);
}

static float facing(Vec3 from, Vec3 to) { return std::atan2(from.x - to.x, to.y - from.y) * 57.2958f; }
// How far right of the road's middle the pavement is.
static void findKerb() {
    kerb = 0; const Vec3 at = place(8, 0); Vec3 safe; kerb = 7;
    if (!g::GET_SAFE_COORD_FOR_PED(at.x, at.y, at.z, true, &safe, 0)) return;
    const float a = road * 0.01745f, side = (safe.x - spot.x) * std::cos(a) + (safe.y - spot.y) * std::sin(a);
    if (side > 4.5f && side < 14) kerb = side;
}
// Right for the area, the hour and the weather.
static int pickScene() {
    if (owed && !dice(3)) return THANKS;
    if (grudge && !dice(3)) return REVENGE;
    const Vec3 at = myPlace(); const char *zone = g::GET_NAME_OF_ZONE(at.x, at.y, at.z);
    const auto in = [zone](std::initializer_list<const char *> list) { for (const char *z : list) if (zone && !strcmp(zone, z)) return true; return false; };
    const int where = in({"BEACH", "DELBE", "PBLUFF", "CHU", "OCEANA", "VCANA"}) ? BEACH
        : in({"ALAMO", "BANHAMC", "BRADP", "CANNY", "CCREAK", "CMSW", "CHIL", "DESRT", "GRAPES", "HARMO", "LAGO", "MTCHIL", "MTGORDO", "MTJOSE",
              "PALCOV", "PALETO", "PALFOR", "PALHIGH", "PALMPOW", "PROCOB", "RTRAK", "SANDY", "SANCHIA", "SLAB", "ZANCUDO", "TONGVAH", "TONGVAV", "GREATC"}) ? WILD : CITY;
    const int hour = g::GET_CLOCK_HOURS(), when = hour >= 20 || hour < 6 ? NIGHT : DAY;
    const bool wet = g::GET_RAIN_LEVEL() > 0.2f;
    std::vector<int> fit;
    for (int i = 0; i < THANKS; ++i) if (TABLE[i].where & where && TABLE[i].when & when && !(wet && TABLE[i].dry)) fit.push_back(i);
    return fit.empty() ? BROKEN : fit[dice(static_cast<int>(fit.size()))];
}

static bool calm() {
    return (!activityOn() || racing) && !g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) && !g::IS_ENTITY_IN_WATER(me()) && !g::GET_INTERIOR_FROM_ENTITY(me());
}

static void start(int which) {
    const float face = g::GET_ENTITY_HEADING(me()) * 0.01745f, far = 50.0f + dice(31);
    const Vec3 mine = myPlace();
    if (!roadNear(vec(mine.x - std::sin(face) * far, mine.y + std::cos(face) * far, mine.z), &spot, &road)) return;
    if (const float d = apart(mine, spot); d < 35 || d > 110) return;
    findKerb();
    const Scene &s = TABLE[which];
    const unsigned mineGen = ++gen;
    now = which; step = 0; born = stepAt = playMs();
    for (int i = 0; i < 4 && s.cars[i].model; ++i) {
        const Spot &c = s.cars[i];
        const int made = stuff.car(c.model, place(c.right, c.ahead), road);
        if (gen != mineGen) return stuff.clear();
        cars[i] = made;
    }
    for (int i = 0; i < 8 && s.peds[i].model; ++i) {
        const Spot &p = s.peds[i];
        // Everyone looks at the one in the middle of it, and they look back at the second, or at the road.
        const Vec3 at = place(p.right, p.ahead), look = i ? place(s.peds[0].right, s.peds[0].ahead) : s.peds[1].model ? place(s.peds[1].right, s.peds[1].ahead) : place(p.right - 4, p.ahead);
        const int made = stuff.ped(p.model, at, facing(at, look));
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
    case RACE: for (int i = 0; i < 3; ++i) seat(i); break;
    case PROTEST: score = dice(3); break;
    case THANKS: gesture(peds[0], "gesture_hello"); say(peds[0], "GENERIC_HI"); toast("Someone you helped is waving at you."); break;
    case REVENGE: grudge = 0; settingsSave(); for (int i = 0; i < 2; ++i) if (alive(peds[i])) g::TASK_COMBAT_PED(peds[i], me(), 0, 16); toast("The bag snatcher brought a friend."); break;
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
static void helped() { if (owed < 4) ++owed; settingsSave(); }
static bool begin(const char *name) { return racing = activityStart(name, stop); }
// A road spot ahead, for a race or a delivery.
static bool farAhead(float far) {
    const float a = road * 0.01745f; float h;
    return roadNear(vec(spot.x - std::sin(a) * far, spot.y + std::cos(a) * far, spot.z), &goal, &h) && apart(spot, goal) > 100;
}
// The judges look at what you brought.
static void rate(int car) {
    const int kind = g::GET_VEHICLE_CLASS_FROM_NAME(g::GET_ENTITY_MODEL(car));
    int marks = 4 + (kind == 7 || kind == 6 ? 3 : kind == 4 || kind == 5 ? 2 : 0) + (g::GET_VEHICLE_MOD(car, 11) >= 0)
        + (g::GET_VEHICLE_BODY_HEALTH(car) > 950) + (g::GET_VEHICLE_DIRT_LEVEL(car) < 3) - (g::GET_VEHICLE_DIRT_LEVEL(car) > 8);
    marks = marks > 10 ? 10 : marks;
    for (int p : peds) if (p) task(p, marks >= 7 ? CHEER : SMOKE);
    bigText(std::to_string(marks) + " out of 10", marks >= 7 ? "The crowd loves it." : "Wash it, fix it or bring something faster.");
    if (marks >= 7) earn(marks * 80, marks * 120, "The meet passes the hat:");
}

// Each scene starts, turns on what you do, and ends. step counts how far it has got.
static void play_(float near) {
    const int car = myCar();
    const bool foot = !car, still = g::GET_ENTITY_SPEED(me()) < 3, close = near < 12 && still;
    const unsigned long long t = playMs(), age = t - born;
    switch (now) {
    case MEET:
        if (alive(peds[4]) && t > stepAt) { stepAt = t + 2500; if (cars[2] && g::DOES_ENTITY_EXIST(cars[2])) g::START_VEHICLE_HORN(cars[2], 300, 0, false); }
        if (step) break;
        if (near < 20 && !foot && still && ask(Key::E, "Show your car")) { step = 1; rate(car); }
        else if (near < 20 && foot) hudLine("Bring a car to get it rated", GREY);
        break;
    case TAKEOVER:
        if (step < 2 && t > stepAt && alive(peds[5]) && g::DOES_ENTITY_EXIST(cars[0])) { stepAt = t + 1000; g::TASK_VEHICLE_TEMP_ACTION(peds[5], cars[0], 7, 1100); }
        if (step == 0 && near < 30 && !foot && still && ask(Key::E, "Enter the donut contest") && begin("Donut contest")) {
            step = 1; born = t; score = 0; heading = static_cast<int>(g::GET_ENTITY_HEADING(car)); toast("Spin your car in the circle. You have 20 seconds.");
        } else if (step == 0 && close && foot && ask(Key::E, "Cheer them on")) { step = 3; say(peds[0], "GENERIC_HI"); toast("The crowd cheers with you."); }
        if (step == 1) {                                    // degrees turned, only while moving inside the circle
            const int h = car ? static_cast<int>(g::GET_ENTITY_HEADING(car)) : heading;
            const int moved = std::abs((h - heading + 540) % 360 - 180); heading = h;
            if (car && apart(myPlace(), spot) < 35 && g::GET_ENTITY_SPEED(car) > 3) score += moved;
            hudBar("Donuts", score / 1800.0f);
            hudLine("Time " + clockOf(static_cast<int>(age < 20000 ? (20999 - age) / 1000 : 0)));
            if (score >= 1800 || age >= 20000) {
                if (score >= 1800) { for (int p : peds) if (p != peds[5]) task(p, CHEER); bigText("You win", "The whole street is filming you."); earn(1500, 2500, "Prize money:"); }
                else toast("The other driver keeps the crown.");
                step = 3; born = t - 22000; racing = false; activityEnd();
            }
        }
        if ((step == 0 || step == 3) && t - born > 30000) {
            step = 2;
            const unsigned mineGen = gen;
            const int police = stuff.car("police", place(-7, -35), road);
            if (gen != mineGen) return stuff.clear();
            const int cop = stuff.ped(COP, place(0, -35));
            if (gen != mineGen) return stuff.clear();
            cars[1] = police; peds[6] = cop;
            if (police && cop) { g::SET_PED_INTO_VEHICLE(cop, police, -1); g::SET_VEHICLE_SIREN(police, true); g::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(cop, police, spot.x, spot.y, spot.z, 12.0f, 786603, 8.0f); }
            drive(0, 0); if (alive(peds[5]) && g::DOES_ENTITY_EXIST(cars[0])) g::TASK_VEHICLE_DRIVE_WANDER(peds[5], cars[0], 30.0f, 786468);
            for (int i = 0; i < 5; ++i) if (alive(peds[i])) g::TASK_SMART_FLEE_COORD(peds[i], spot.x, spot.y, spot.z, 80.0f, 15000, false, false);
            toast("The police are here."); stepAt = t + 12000;
        }
        if (step == 2 && t > stepAt) finish();
        break;
    case PROTEST:
        if (near < 40) hudLine(CHANT[score % 3]);
        if (!step && close && foot && ask(Key::E, "March with them")) { step = 1; stepAt = t + 8000; posing = true; task(me(), CHEER); }
        else if (!step && close && foot && ask(Key::R, "Boo them")) { step = 2; if (alive(peds[0])) g::TASK_COMBAT_PED(peds[0], me(), 0, 16); toast("They did not like that."); }
        if (step == 1 && posing && ask(Key::G, "Leave")) { unpose(); step = 0; }
        else if (step == 1 && t > stepAt) {
            unpose(); step = 2;
            for (int p : peds) if (alive(p)) g::TASK_SMART_FLEE_COORD(p, spot.x, spot.y, spot.z, 80.0f, 15000, false, false);
            earn(200, 500, "The crowd moves on. A sponsor pays you"); finish();
        }
        break;
    case RIDER:
        if (!step && close && ask(Key::E, "Take the delivery") && farAhead(350) && begin("Hot delivery")) {
            step = 1; stepAt = t + 60000; stuff.blip(goal, 1, 8, "Delivery", true); toast("My bike died. Get this food there for me.");
        }
        if (step == 1) {
            hudLine("Delivery " + clockOf(static_cast<int>(stepAt > t ? (stepAt - t) / 1000 : 0)), PINK);
            if (apart(myPlace(), goal) < 8) { earn(600, 900, "Still hot. The rider sends you"); helped(); finish(); }
            else if (t >= stepAt) leave("The food went cold. No pay.");
        }
        break;
    case RACE:
        if (step == 0) {                                   // they wait on the line so you can pull up
            hudLine("They start in " + std::to_string(age < 15000 ? (15999 - age) / 1000 : 0), GREY);
            if (near < 25 && !foot && still && ask(Key::E, "Race them for $500") && buy(500)) {
                if (farAhead(450) && begin("Street race")) { step = 3; stepAt = t + 90000; stuff.blip(goal, 38, 8, "Finish line", true); }
                else pay(500);                             // no road long enough, so the buy-in comes back
            } else if (close && foot && ask(Key::E, "Bet $500 on a racer") && buy(500)) { step = 1; bag = dice(3); }
            if (step == 3 || age >= 15000) {
                const int was = step; if (!step) step = 2;
                for (int i = 0; i < 3; ++i) if (was == 3 && alive(peds[i]) && g::DOES_ENTITY_EXIST(cars[i])) g::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(peds[i], cars[i], goal.x, goal.y, goal.z, 28.0f, 786468, 5.0f); else drive(i, 40);
                if (was == 1) stepAt = t + 12000;
            }
        } else if (step == 1) {
            if (age < 15000) { hudLine("Your bet is in", GREY); stepAt = t + 12000; if (age + 100 > 15000) for (int i = 0; i < 3; ++i) drive(i, 40); }
            else { hudLine("Waiting for the race result", GREY); if (t > stepAt) { step = 2; if (!bag) earn(1500, 1500, "Your racer won. You get"); else toast("Your racer lost."); } }
        } else if (step == 3) {
            hudLine("First to the finish", PINK);
            const bool won = apart(myPlace(), goal) < 12;
            bool lost = t > stepAt;
            for (int i = 0; i < 3; ++i) if (!won && cars[i] && g::DOES_ENTITY_EXIST(cars[i]) && apart(g::GET_ENTITY_COORDS(cars[i], false), goal) < 12) lost = true;
            if (won) { bigText("You win", "They want a rematch another night."); earn(2000, 3500, "The pot:"); finish(); }
            else if (lost) leave("Too slow. The pot goes to someone else.");
        } else if (age > 40000) finish();
        break;
    case THANKS:
        if (near < 8 && still && foot && ask(Key::E, "Say hello")) {
            say(peds[0], "GENERIC_THANKS"); earn(owed * 300, owed * 600, "I never paid you back. Here:"); owed = 0; settingsSave(); finish();
        }
        break;
    case REVENGE:
        if (!alive(peds[0]) && !alive(peds[1])) leave("They will think twice next time.");
        break;
    case MUGGING:
        if (step == 0) {
            if (g::IS_PED_RAGDOLL(peds[0]) || !alive(peds[0]) || (foot && near < 2)) { step = 1; if (alive(peds[0])) g::TASK_HANDS_UP(peds[0], 5000, me(), -1, 0); toast("The thief dropped the bag."); }
        } else if (step == 1) {
            if (foot && near < 4 && ask(Key::E, "Take the bag")) { step = 2; walk(peds[0]); toast("Return it, or keep what's inside."); }
        } else if (alive(peds[1]) && distanceTo(peds[1]) < 6 && ask(Key::E, "Give it back")) { earn(300, 900, "A reward for your trouble:"); helped(); finish(); }
        else if (ask(Key::R, "Keep the bag")) { earn(400, 1200, "Inside the bag:"); grudge = 1; settingsSave(); crime(1, false); finish(); }
        break;
    case ARREST:
        if (close && !step && ask(Key::E, "Film it")) { step = 1; posing = foot; if (foot) task(me(), FILM); say(peds[1], "GENERIC_INSULT_MED"); }
        if (close && ask(Key::R, "Distract the police")) { g::TASK_SMART_FLEE_PED(peds[0], me(), 150.0f, -1, false, false); peds[0] = 0; crime(1, true); leave("The suspect slips away. The police saw you."); }
        if (now == ARREST && posing && ask(Key::G, "Stop filming")) unpose();
        break;
    case BENDER:
        if (t > stepAt) { stepAt = t + 2200; const int p = peds[(t / 2200) & 1]; if (alive(p)) { say(p, "GENERIC_INSULT_MED"); gesture(p, "gesture_damn"); } }
        if (close && !step && ask(Key::E, "Calm them down")) { earn(100, 250, "Both drivers thank you with"); helped(); finish(); }
        else if (close && !step && ask(Key::R, "Take a side")) { step = 1; if (alive(peds[0]) && alive(peds[1])) { g::TASK_COMBAT_PED(peds[0], peds[1], 0, 16); g::TASK_COMBAT_PED(peds[1], peds[0], 0, 16); } stepAt = t + 600000; toast("That made it worse."); }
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
                earn(200, 600, "The engine runs. Your tip:"); helped(); finish();
            }
        }
        break;
    case FOOD:
        if (close && foot && !step && ask(Key::E, "Buy food for $10") && buy(10)) { step = 1; g::SET_ENTITY_HEALTH(me(), g::GET_ENTITY_MAX_HEALTH(me()), 0, 0); toast("Hot and good. You feel better."); }
        break;
    case FIGHT:
        if (close && foot && !step && ask(Key::E, "Break it up")) { walk(peds[0]); walk(peds[1]); earn(200, 400, "The doorman pays you"); helped(); finish(); }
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
    const unsigned long long t = playMs();
    if (now < 0) {
        if (wanted < 0) {
            if (!on) { nextAt = 0; return; }
            if (!nextAt) wait_();
            if (t < nextAt) return;
        }
        const int asked = wanted; wanted = -1;
        if (!calm()) { if (asked >= 0) toast("Get outside, on dry land, with no police."); nextAt = t + 10000; return; }
        if (asked < 0 && !mayHappen(60)) { nextAt = t + 10000; return; }
        start(asked >= 0 ? asked : pickScene());
        if (now < 0) { nextAt = t + 10000; if (asked >= 0) toast("No room for it on this road."); }
        return;
    }
    if (t >= checkAt) { checkAt = t + 500; if (now != REVENGE && !calm()) return finish(); }
    // The thief is followed until he's caught, then the owner of the bag matters too.
    const int lead = now == MUGGING && step == 2 ? peds[1] : peds[0];
    const bool there = lead && g::DOES_ENTITY_EXIST(lead);
    const float near = there ? distanceTo(lead) : apart(myPlace(), spot);
    const bool away = racing;                                 // a race or a delivery takes you far from the scene
    if ((!away && (near > 220 || (t - born > 150000 && !step))) || t - born > 300000 || (now != MUGGING && now != STRANGER && now != REVENGE && !away && !there)) return finish();
    if (onMap && near < 70) { if (!blip && there) blip = stuff.blipOn(lead, 1, 8, TABLE[now].name); }
    else if (blip) { stuff.unblip(blip); blip = 0; }
    play_(near);
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Street life";
        remember("ModStreetlifeOn", &on, true); remember("ModStreetlifeMap", &onMap, true); rememberNumber("ModStreetlifeOften", &often, 3);
        rememberNumber("ModStreetlifeOwed", &owed, 5); rememberNumber("ModStreetlifeGrudge", &grudge, 2);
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
