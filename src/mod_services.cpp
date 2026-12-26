// Services: phone someone. They drive over from out of sight, do the job, take the money and leave.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>

namespace {                                    // several of these files use the same names
enum { TAXI, MECHANIC, FOOD, DEALER, GUARD, GETAWAY, MEDIC, TOW, LIMO, LAWYER, CLEANER, COUNT };
enum { IDLE, COMING, WAITING, RIDING, FADING, LEAVING };
static constexpr struct { const char *label, *hint, *car, *ped; int price; } KINDS[COUNT] = {
    {"Taxi ride", "$150. Get in the back and ride to your map marker.", "taxi", "a_m_m_socenlat_01", 150},
    {"Mechanic", "$500. Fixes the car by you, or brings your last one.", "utillitruck", "s_m_m_autoshop_01", 500},
    {"Food delivery", "$60. A hot meal on a scooter. Heals you.", "faggio", "a_m_y_hipster_01", 60},
    {"Weapon dealer", "A van with ammo and armor for sale.", "burrito3", "g_m_m_chigoon_01", 0},
    {"Bodyguard", "$2,000. Hired muscle at your side for 5 minutes.", "baller", "s_m_m_bouncer_01", 2000},
    {"Getaway driver", "$1,500. Waits, then loses the police for you.", "kuruma", "g_m_y_mexgoon_01", 1500},
    {"Medic visit", "$300. Patches you up completely.", "ambulance", "s_m_m_paramedic_01", 300},
    {"Tow truck", "$200. Hauls off the empty car you stand next to.", "flatbed", "s_m_m_trucker_01", 200},
    {"Limo tour", "$1,000. A slow ride past five famous places.", "stretch", "s_m_m_highsec_01", 1000},
    {"Lawyer", "Drops your stars. $1,000 a star.", "schafter2", "a_m_m_business_01", 1000},
    {"Clean-up crew", "$400. Washes your car, clothes and cars nearby.", "rumpo", "s_m_y_dockwork_01", 400}};
static constexpr struct { float x, y, z; const char *line; } TOUR[] = {
    {295, 180, 104, "The boulevard. Every star on the pavement wanted a second one."},
    {-425, 1123, 326, "The observatory. Best view of the smog in town."},
    {-1604, -1048, 13, "The pier. The wheel turns, the prices only go up."},
    {-75, -818, 43, "The tallest tower. Somebody up there owns your bank."},
    {686, 578, 130, "The big outdoor stage. Bring a blanket and earplugs."}};

static Stuff stuff, muscle;                    // the call, and the hired guard who outlives it
static int phase, kind, driver, van, lastCar, wreck, paid, gen, stop_, strikes;
static bool loading, hurried, faded, wandering;
static Vec3 dest, stuckAt;
static unsigned long long since, check, guardEnd, lawyerAt, fadeAt;

static float flat(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
static Vec3 where(int e) { return g::GET_ENTITY_COORDS(e, true); }
static void heal() { g::SET_ENTITY_HEALTH(me(), g::GET_ENTITY_MAX_HEALTH(me()), 0, 0); }

static void endCall() {
    ++gen;
    if (faded) { faded = false; g::DO_SCREEN_FADE_IN(500); }
    if (wreck && phase != LEAVING && g::DOES_ENTITY_EXIST(wreck)) g::DETACH_ENTITY(wreck, true, true);
    const bool was = phase || loading;
    phase = IDLE; loading = false; wreck = driver = van = 0;
    stuff.clear();
    if (was) activityEnd();
}
static void stop() { endCall(); muscle.clear(); guardEnd = 0; }

static void drive(Vec3 to, float speed) {
    dest = to;
    g::TASK_VEHICLE_DRIVE_TO_COORD(driver, van, to.x, to.y, to.z, speed, 0, g::GET_ENTITY_MODEL(van), speed > 25 ? 786468 : 786603, 8, -1);
    stuckAt = where(van); check = playMs() + 5000;
}
static void refund(const char *why) {
    if (paid) pay(paid);
    paid = 0; toast(why); endCall();
}
static void leave(const char *said) {
    if (said) toast(said);
    phase = LEAVING; since = playMs(); paid = 0; wandering = false;
}

static void call(int k) {
    if (!needSix()) return;
    if (phase || loading) return toast("Someone is already on the way.");
    const int stars = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
    if (k == LAWYER && !stars) return toast("You have no stars to drop.");
    if (k == LAWYER && playMs() < lawyerAt) return toast("The lawyer is busy. Try again in " + clockOf(static_cast<int>((lawyerAt - playMs()) / 1000)) + ".");
    if (k == GUARD && guardEnd) return toast("You already have a bodyguard.");
    const int price = k == LAWYER ? KINDS[k].price * stars : KINDS[k].price;
    if (cashNow() < price) return toast("You can't afford it.");
    const int mine = g::GET_VEHICLE_PED_IS_IN(me(), true);
    int target = 0;
    if (k == TOW) {
        for (int c : nearbyCars(10)) if (g::IS_VEHICLE_SEAT_FREE(c, -1, false)) { target = c; break; }
        if (!target) return toast("Stand next to an empty car first.");
    }
    if (!activityStart(KINDS[k].label, endCall)) return;
    const int was = gen;
    loading = true;
    const Vec3 at = spotAway(90, 160);
    const int car = stuff.car(KINDS[k].car, at);
    if (was != gen) return stuff.drop(car);
    const int ped = car ? stuff.ped(KINDS[k].ped, at) : 0;
    if (was != gen) { stuff.drop(ped); return; }
    if (!ped || !pay(-price)) { toast("Nobody could make it. You were not charged."); return endCall(); }
    loading = false; phase = COMING; kind = k; paid = price; van = car; driver = ped; lastCar = mine; wreck = target;
    strikes = stop_ = 0; hurried = false; since = playMs();
    g::SET_PED_INTO_VEHICLE(driver, van, -1);
    g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(driver, true);
    g::SET_VEHICLE_ENGINE_ON(van, true, true, false);
    stuff.blipOn(van, 1, 3, KINDS[k].label);
    drive(myPlace(), 22);
    toast(std::string(KINDS[k].label) + " is on the way.");
}

static int carByMe() {                         // the car you stand by, else the one you last drove
    if (myCar()) return myCar();
    for (int c : closestCars(8)) if (c != van) return c;
    return g::DOES_ENTITY_EXIST(lastCar) ? lastCar : 0;
}
static void arrived() {
    phase = WAITING; since = playMs();
    g::TASK_VEHICLE_DRIVE_TO_COORD(driver, van, where(van).x, where(van).y, where(van).z, 0, 0, g::GET_ENTITY_MODEL(van), 786603, 100, -1);
    if (kind == MECHANIC) {
        const int car = carByMe();
        if (!car) return refund("The mechanic found no car. You got your money back.");
        if (distanceTo(car) > 15) {
            const Vec3 at = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 0, 5, 0);
            g::SET_ENTITY_COORDS(car, at.x, at.y, at.z, false, false, false, false);
            g::SET_VEHICLE_ON_GROUND_PROPERLY(car, 5);
        }
        g::SET_VEHICLE_FIXED(car); g::SET_VEHICLE_ENGINE_HEALTH(car, 1000);
        return leave("Your car is as good as new.");
    }
    if (kind == FOOD) { heal(); return leave("A hot meal. You feel much better."); }
    if (kind == MEDIC) { heal(); return leave("The medic patched you up."); }
    if (kind == LAWYER) {
        sixCalm(); lawyerAt = playMs() + 600000;
        return leave("The lawyer made your stars go away.");
    }
    if (kind == CLEANER) {
        if (const int car = carByMe()) g::SET_VEHICLE_DIRT_LEVEL(car, 0);
        for (int c : nearbyCars(20)) g::SET_VEHICLE_DIRT_LEVEL(c, 0);
        g::CLEAR_PED_BLOOD_DAMAGE(me());
        return leave("Everything is washed.");
    }
    if (kind == TOW) {
        if (!g::DOES_ENTITY_EXIST(wreck) || !g::IS_VEHICLE_SEAT_FREE(wreck, -1, false)) { wreck = 0; return refund("That car is gone. You got your money back."); }
        g::ATTACH_ENTITY_TO_ENTITY(wreck, van, 0, 0, -2.5f, 1.1f, 0, 0, 0, false, false, false, false, 2, true, 0);
        return leave("The wreck is on the truck.");
    }
    if (kind == GUARD) {
        const int was = gen;
        const int man = stuff.ped(KINDS[GUARD].ped, where(van));
        if (was != gen) return stuff.drop(man);
        if (!man) return refund("The bodyguard never showed. You got your money back.");
        stuff.things.erase(std::remove(stuff.things.begin(), stuff.things.end(), man), stuff.things.end());
        muscle.things.push_back(man);
        g::GIVE_WEAPON_TO_PED(man, joaat("weapon_smg"), 500, false, false);
        g::SET_PED_AS_GROUP_MEMBER(man, g::GET_PED_GROUP_INDEX(me()));
        muscle.blipOn(man, 1, 3, "Bodyguard");
        guardEnd = playMs() + 300000;
        return leave("Your bodyguard is here for 5 minutes.");
    }
    toast(kind == DEALER ? "The dealer is here." : "Your ride is here. Get in the back.");
}

static void skip() {                           // fade, move the car, fade back
    phase = FADING; faded = true; fadeAt = playMs() + 700;
    g::DO_SCREEN_FADE_OUT(500);
}
static void nextStop() {
    stop_++;
    if (stop_ >= 5) return leave("That was the tour. Get out when you like.");
    drive(vec(TOUR[stop_].x, TOUR[stop_].y, TOUR[stop_].z), 14);
}
static bool marker(Vec3 *to) {
    const int b = g::GET_FIRST_BLIP_INFO_ID(8);
    if (!g::DOES_BLIP_EXIST(b)) return false;
    *to = g::GET_BLIP_INFO_ID_COORD(b);
    return true;
}
static void stuck() {
    if (playMs() < check) return;
    check = playMs() + 5000;
    const Vec3 now = where(van);
    if (flat(now, stuckAt) > 4) { strikes = 0; stuckAt = now; return; }
    if (++strikes >= 3 && phase == COMING) {
        const Vec3 near = spotAway(35, 60);
        g::SET_ENTITY_COORDS(van, near.x, near.y, near.z, false, false, false, false);
        g::SET_VEHICLE_ON_GROUND_PROPERLY(van, 5);
        strikes = 0;
    }
    drive(dest, hurried ? 35.0f : kind == LIMO && phase == RIDING ? 14.0f : 22.0f);
}

static void ride() {
    const bool in = myCar() == van;
    if (phase == WAITING) {
        if (!in) {
            if (distanceTo(van) < 8 && ask(Key::E, "Get in the back")) g::TASK_ENTER_VEHICLE(me(), van, 10000, 2, 1.0f, 1, nullptr);
            else if (playMs() - since > 90000) leave("The driver got tired of waiting.");
            return;
        }
        if (kind == TAXI) {
            Vec3 to;
            if (!marker(&to)) return hudLine("Set a marker on your map.", PINK);
            drive(to, 20);
        } else if (kind == GETAWAY) drive(spotAway(600, 900), 38);
        else drive(vec(TOUR[0].x, TOUR[0].y, TOUR[0].z), 14);
        phase = RIDING;
        return;
    }
    if (!in) return leave("You got out. The driver heads off.");
    stuck();
    if (kind == TAXI) {
        hudLine("Taxi to your marker", PINK);
        if (Vec3 to; marker(&to) && flat(to, dest) > 30) drive(to, hurried ? 35.0f : 20.0f);
        if (!hurried && ask(Key::R, "Hurry up, $50 tip")) {
            if (pay(-50)) { hurried = true; drive(dest, 35); } else toast("You can't afford it.");
        }
        if (ask(Key::T, "Skip the ride")) return skip();
    } else if (kind == LIMO) {
        hudLine("Tour stop " + std::to_string(stop_ + 1) + " of 5", PINK);
        if (ask(Key::T, "Next stop")) return skip();
    } else hudLine("Getaway", PINK);
    if (flat(where(van), dest) < 30) {
        if (kind == LIMO) { toast(TOUR[stop_].line); return nextStop(); }
        if (kind == GETAWAY && g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID())) return drive(spotAway(600, 900), 38);
        g::TASK_LEAVE_VEHICLE(me(), van, 0);
        leave(kind == TAXI ? "You are there. Enjoy your day." : "You're clear. Nice doing business.");
    }
}

static void deal() {
    hudLine("Weapon dealer", PINK);
    if (distanceTo(van) > 10) hudLine("Walk up to the van.");
    else {
        const bool ammo = ask(Key::E, "Ammo, $300"), armor = ask(Key::R, "Armor, $500");
        if (ammo || armor) {
            if (!pay(ammo ? -300 : -500)) toast("You can't afford it.");
            else if (armor) { g::SET_PED_ARMOUR(me(), 100); toast("Armor on."); }
            else { for (unsigned gun : gunsOwned()) g::ADD_AMMO_TO_PED(me(), gun, 120); toast("Your guns are stocked up."); }
        }
    }
    if (playMs() - since > 90000) leave("The dealer drives off.");
}

static void quit() {
    if (!phase && !loading) {
        if (!guardEnd) return toast("Nobody is on a call.");
        muscle.clear(); guardEnd = 0; return toast("Your bodyguard went home.");
    }
    if (phase == COMING && paid) return refund("Call canceled. You got your money back.");
    toast("Call ended."); endCall();
}

static void tick() {
    if (guardEnd && (playMs() >= guardEnd || !alive(muscle.things.empty() ? 0 : muscle.things[0]))) {
        for (int m : std::vector<int>(muscle.things)) { g::REMOVE_PED_FROM_GROUP(m); muscle.letGo(m); }
        muscle.clear(); guardEnd = 0; toast("Your bodyguard's shift is over.");
    }
    if (!phase) return;
    if (phase == LEAVING) {
        if (!wandering && myCar() != van && g::DOES_ENTITY_EXIST(driver) && g::DOES_ENTITY_EXIST(van)) { wandering = true; g::TASK_VEHICLE_DRIVE_WANDER(driver, van, 18, 786603); }   // not while you climb out
        if (playMs() - since > 15000 || !g::DOES_ENTITY_EXIST(van) || (myCar() != van && distanceTo(van) > 90)) {
            for (int e : std::vector<int>(stuff.things)) if (e != myCar()) stuff.letGo(e);
            endCall();
        }
        return;
    }
    if (!alive(driver) || !g::DOES_ENTITY_EXIST(van)) return refund("Your call fell through. You got your money back.");
    if (ask(Key::G, "Quit the call")) return quit();
    if (phase == COMING) {
        hudLine(std::string(KINDS[kind].label) + " on the way", PINK);
        const float far = distanceTo(van);
        if (far < 12 || (far < 25 && g::GET_ENTITY_SPEED(van) < 1)) return arrived();
        if (playMs() - since > 90000) return refund("They couldn't reach you. You got your money back.");
        if (flat(myPlace(), dest) > 25) drive(myPlace(), 22);
        return stuck();
    }
    if (phase == FADING) {
        if (playMs() < fadeAt) return;
        Vec3 to = dest; float heading = 0;
        if (Vec3 road; roadNear(dest, &road, &heading)) to = road;
        g::SET_ENTITY_COORDS(van, to.x, to.y, to.z, false, false, false, false);
        g::SET_VEHICLE_ON_GROUND_PROPERLY(van, 5);
        faded = false; g::DO_SCREEN_FADE_IN(500);
        phase = RIDING;
        return;
    }
    if (kind == DEALER) return deal();
    ride();
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Services";
        for (int i = 0; i < COUNT; ++i) p.items.push_back(action(KINDS[i].label, KINDS[i].hint, [i] { call(i); }));
        p.items.push_back(action("Quit the call", "Send them away. Full refund before they arrive.", quit));
    }
    return p;
}
}
const Mod servicesMod = {"Services", "Call a taxi, a mechanic, food or backup.", In::Six, page, tick, stop};
