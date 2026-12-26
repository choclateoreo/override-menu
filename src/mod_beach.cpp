// Beach life: the real beaches get sunbathers, joggers, jet skis and things to do.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {                                    // several of these files use the same names
struct Beach { float x, y, z, seaX, seaY; };
static constexpr Beach BEACHES[] = {{-1201, -1570, 4.6f, -1400, -1680}, {-1470, -1390, 2.5f, -1620, -1470}, {-1850, -1231, 13, -1930, -1320}, {-3255, 1100, 2, -3320, 1100}};
enum { NONE, RACE, SWIM, RESCUE, SUN, HUNT };
static constexpr const char *NAMES[] = {"", "Buoy race", "Swim challenge", "Lifeguard help", "Sunbathing", "Treasure hunt"};

static Stuff crowd, stuff, rental;             // the scenery, the thing you're doing, and what you rented
static bool scene = true, loading, calling;
static int here = -1, people, act, step, blip, thing, guard, ball, cart, hired, gen, crowdGen, callBlip;
static int rally, streak, spin;
static Vec3 target, home_;
static float lastHeading;
static unsigned long long nextLook, nextSpawn, began, rentEnds, healAt, nextVolley, lastHit, airAt, nextBeep;
struct Walker { int ped, car; Vec3 a, b; bool toB; };          // joggers and jet skiers go to and fro along the shore
static std::vector<Walker> walkers;
static int players[2], volley;

static float flat(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
static Vec3 sea(int b, float dx = 0, float dy = 0) { return vec(BEACHES[b].seaX + dx, BEACHES[b].seaY + dy, 0); }
static Vec3 toSea(int b) {                                     // one metre towards the water
    const Beach &s = BEACHES[b];
    const float dx = s.seaX - s.x, dy = s.seaY - s.y, n = std::hypot(dx, dy);
    return vec(dx / n, dy / n, 0);
}
static Vec3 off(Vec3 at, int b, float out, float along) {      // out: to the sea, along: down the shore
    const Vec3 d = toSea(b);
    return vec(at.x + d.x * out - d.y * along, at.y + d.y * out + d.x * along, at.z);
}
// Where the water gets deep enough, plus some metres out. Found in the game, so nobody has to swim 200 m.
static Vec3 shore(int b, float beyond) {
    const Vec3 from = vec(BEACHES[b].x, BEACHES[b].y, BEACHES[b].z);
    for (float out = 6; out <= 180; out += 6) {
        const Vec3 p = off(from, b, out, 0);
        float water = 0, ground = 0;
        if (!g::GET_WATER_HEIGHT(p.x, p.y, 10, &water)) continue;
        if (g::GET_GROUND_Z_FOR_3D_COORD(p.x, p.y, 10, &ground, false, false) && water - ground < 1.2f) continue;
        Vec3 found = off(from, b, out + beyond, 0);
        found.z = water;
        return found;
    }
    return sea(b);
}
// A spot on the beach: the real ground height, and pulled back towards the middle if it's in the water.
static Vec3 sand(float x, float y, float z) {
    float ground = z, water = 0;
    if (!g::GET_GROUND_Z_FOR_3D_COORD(x, y, z + 10, &ground, false, false)) ground = z;
    if (here >= 0 && g::GET_WATER_HEIGHT(x, y, z + 10, &water) && water > ground + 0.2f) {
        const Beach &b = BEACHES[here];
        if (std::hypot(x - b.x, y - b.y) > 2) return sand((x + b.x) / 2, (y + b.y) / 2, z);
    }
    return vec(x, y, ground);
}
static int nearest(float within) {
    const Vec3 mine = myPlace();
    int found = -1;
    for (int i = 0; i < 4; ++i)
        if (const float d = flat(mine, vec(BEACHES[i].x, BEACHES[i].y, 0)); d < within) { within = d; found = i; }
    return found;
}

static void clearScene() {
    ++crowdGen; crowd.clear(); walkers.clear(); if (callBlip) crowd.unblip(callBlip);
    here = -1; people = guard = ball = cart = callBlip = players[0] = players[1] = 0; calling = false;
}
static void endRally() {
    if (rally > 1) {
        const int best = std::atoi(settingRead("ModBeachRallyBest").c_str());
        if (rally > best) settingWrite("ModBeachRallyBest", std::to_string(rally));
        toast("Rally of " + std::to_string(rally) + ". Best " + std::to_string(std::max(rally, best)) + ".");
    }
    rally = 0;
}
static void endAct() {
    ++gen; loading = false;
    if (act == NONE) return;
    if (act == SUN) { g::CLEAR_PED_TASKS(me()); posed = false; }
    act = NONE; activityEnd();
    stuff.clear(); thing = blip = 0;
}
static void stop() {
    endAct(); clearScene();
    rental.clear(); hired = 0; rally = streak = spin = 0; airAt = 0;
}

static void walk(const Walker &w) {
    const Vec3 to = w.toB ? w.b : w.a;
    if (w.car) g::TASK_VEHICLE_DRIVE_TO_COORD(w.ped, w.car, to.x, to.y, to.z, 16, 0, g::GET_ENTITY_MODEL(w.car), 786603, 8, -1);
    else g::TASK_GO_STRAIGHT_TO_COORD(w.ped, to.x, to.y, to.z, 2.5f, -1, 0, 0.5f);
}

// One thing at a time, so loading models never stalls a frame for long. 14 things at most, plus yours and the rental.
static void populate() {
    enum { PED, PROP, LOOSE, JOG, SKI };
    struct Part { int kind; const char *model, *doing; float dx, dy; int when; };      // when 1: daytime, 2: from sunset
    static constexpr Part PARTS[] = {
        {PED, "a_m_y_beach_01", "WORLD_HUMAN_STAND_IMPATIENT", 14, 12, 0},         // the lifeguard, first, clear of the gym
        {PROP, "prop_beach_towel_01", nullptr, -8, 6, 1}, {PED, "a_f_y_beach_01", "WORLD_HUMAN_SUNBATHE", -8, 6, 1},
        {PROP, "prop_beach_parasol_01", nullptr, -9, 7, 1}, {PROP, "prop_beach_towel_02", nullptr, -10, 9, 1},
        {PED, "a_m_y_beach_01", "WORLD_HUMAN_SUNBATHE", -10, 9, 1}, {PROP, "prop_coolbox_01", nullptr, -9, 8, 0},
        {PROP, "prop_boombox_01", nullptr, -3, -14, 2}, {PED, "a_f_y_beach_01", "WORLD_HUMAN_PARTYING", -4, -13, 2},
        {PED, "a_m_y_beach_01", "WORLD_HUMAN_PARTYING", -2, -15, 2},
        {PED, "a_m_y_musclbeac_01", nullptr, 9, 3, 0}, {PED, "a_f_y_beach_01", nullptr, 9, 11, 0},      // volleyball
        {LOOSE, "prop_beach_volball01", nullptr, 9, 7, 0}, {PROP, "prop_hotdogstand_01", nullptr, 2, -7, 1},
        {JOG, "a_f_y_beach_01", nullptr, 0, 0, 0}, {SKI, "seashark", nullptr, 0, 0, 1}};
    const Beach &b = BEACHES[here];
    const int when = g::GET_CLOCK_HOURS() < 17 ? 1 : 2, was = crowdGen;
    const Part &f = PARTS[people++];
    if (f.when && f.when != when) return;
    if (f.kind == PROP || f.kind == LOOSE) {
        const int made = crowd.prop(f.model, sand(b.x + f.dx, b.y + f.dy, b.z), f.kind == PROP);
        if (was != crowdGen) return crowd.drop(made);
        if (f.kind == LOOSE) ball = made;
        else if (std::string(f.model) == "prop_hotdogstand_01") cart = made;
        return;
    }
    if (f.kind == JOG) {
        const Vec3 line = off(shore(here, 0), here, -8, 0);
        const Vec3 a = sand(off(line, here, 0, 35).x, off(line, here, 0, 35).y, b.z), c = sand(off(line, here, 0, -35).x, off(line, here, 0, -35).y, b.z);
        const int p = crowd.ped(f.model, a);
        if (was != crowdGen) return crowd.drop(p);
        if (p) { walkers.push_back({p, 0, a, c, true}); walk(walkers.back()); }
        return;
    }
    if (f.kind == SKI) {
        const Vec3 line = shore(here, 30), a = off(line, here, 0, 90), c = off(line, here, 0, -90);
        const int v = crowd.car(f.model, a);
        if (was != crowdGen) return crowd.drop(v);
        if (!v) return;
        const int p = crowd.ped("a_f_y_beach_01", a);
        if (was != crowdGen) return crowd.drop(p);
        if (!p) return;
        g::SET_PED_INTO_VEHICLE(p, v, -1);
        g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, true);
        walkers.push_back({p, v, a, c, true}); walk(walkers.back());
        return;
    }
    const int p = crowd.ped(f.model, sand(b.x + f.dx, b.y + f.dy, b.z), static_cast<float>(dice(360)));
    if (was != crowdGen) return crowd.drop(p);
    if (!p) return;
    if (people == 1) guard = p;
    if (f.doing) g::TASK_START_SCENARIO_IN_PLACE(p, f.doing, 0, true);
    else players[players[0] ? 1 : 0] = p;
}

static void scenery() {
    const unsigned long long now = playMs();
    if (now >= nextLook) {
        nextLook = now + 1000;
        const int hour = g::GET_CLOCK_HOURS();
        const bool rain = g::GET_RAIN_LEVEL() > 0.1f, open = scene && !rain && hour >= 7 && hour <= 21;
        if (here >= 0 && (!open || flat(myPlace(), vec(BEACHES[here].x, BEACHES[here].y, 0)) > 150)) {
            if (rain) {                                                    // everyone runs for cover
                for (const int p : std::vector<int>(crowd.things))
                    if (g::DOES_ENTITY_EXIST(p) && g::IS_ENTITY_A_PED(p) && !g::IS_PED_IN_ANY_VEHICLE(p, false)) { g::CLEAR_PED_TASKS(p); g::TASK_SMART_FLEE_PED(p, me(), 200, -1, false, false); crowd.letGo(p); }
                toast("Rain. The beach is clearing out.");
            }
            clearScene();
        } else if (here < 0 && open) here = nearest(90);
        for (Walker &w : walkers)
            if (g::DOES_ENTITY_EXIST(w.ped) && flat(g::GET_ENTITY_COORDS(w.ped, true), w.toB ? w.b : w.a) < (w.car ? 15.0f : 3.0f)) { w.toB = !w.toB; walk(w); }
        if (here >= 0 && guard && !calling && distanceTo(guard) < 60 && mayHappen(180)) {
            calling = true; callBlip = crowd.blipOn(guard, 1, 8, "Lifeguard");
            toast("The lifeguard is waving. Someone is in trouble.");
        }
    }
    if (here >= 0 && people < 16 && now >= nextSpawn) { nextSpawn = now + 400; populate(); }
}

static void hitTo(Vec3 to) {
    const Vec3 from = g::GET_ENTITY_COORDS(ball, true);
    g::SET_ENTITY_VELOCITY(ball, (to.x - from.x) / 1.3f, (to.y - from.y) / 1.3f, 6.5f);
    for (const int p : players) if (p && g::DOES_ENTITY_EXIST(p)) g::TASK_TURN_PED_TO_FACE_ENTITY(p, ball, 1000);
}
// The two of them keep the ball up. Join in and they pass to you.
static void volleyball() {
    const unsigned long long now = playMs();
    if (rally && now - lastHit > 4000) endRally();
    if (now < nextVolley || !ball || !players[0] || !players[1]) return;
    nextVolley = now + 1600;
    if (!g::DOES_ENTITY_EXIST(ball) || !g::DOES_ENTITY_EXIST(players[0]) || !g::DOES_ENTITY_EXIST(players[1])) return;
    const Vec3 court = sand(BEACHES[here].x + 9, BEACHES[here].y + 7, BEACHES[here].z);
    if (flat(g::GET_ENTITY_COORDS(ball, true), court) > 14) g::SET_ENTITY_COORDS(ball, court.x, court.y, court.z + 2, false, false, false, false);
    volley ^= 1;
    hitTo(rally && distanceTo(ball) < 12 ? myPlace() : g::GET_ENTITY_COORDS(players[volley], true));
}

// Jumps and spins off the waves, on a jet ski you rented or race.
static void tricks() {
    const int car = hired || act == RACE ? myCar() : 0;
    if (!car || (car != hired && car != thing)) { airAt = 0; return; }
    const unsigned long long now = playMs();
    if (g::IS_ENTITY_IN_AIR(car) && !g::IS_ENTITY_IN_WATER(car)) {
        const float heading = g::GET_ENTITY_HEADING(car);
        if (!airAt) { airAt = now; spin = 0; }
        else spin += static_cast<int>(std::abs(std::remainder(heading - lastHeading, 360.0f)));
        lastHeading = heading;
        return;
    }
    if (!airAt) return;
    const int air = static_cast<int>(now - airAt), turns = (spin + 45) / 180;
    airAt = 0;
    if (air < 600) return;
    if (std::abs(g::GET_ENTITY_ROTATION(car, 2).y) > 60) return toast("Bad landing. No points.");
    const int score = air / 10 + turns * 150, best = std::atoi(settingRead("ModBeachTrickBest").c_str());
    if (score > best) settingWrite("ModBeachTrickBest", std::to_string(score));
    bigText(turns ? std::to_string(turns * 180) + " spin" : std::string("Big air"), std::to_string(score) + (score > best ? " points, new best" : " points"), 2000);
    pay(std::min(300, score));
}

static void rent(const char *model, const char *name) {
    if (!needSix()) return;
    const int b = nearest(150), was = gen;
    if (b < 0) return toast("Go to a beach first.");
    if (hired) return toast("You already have a rental.");
    if (cashNow() < 200) return toast("You can't afford it.");
    const int made = rental.car(model, shore(b, 4));
    if (was != gen || hired) return rental.drop(made);
    if (!made || !pay(-200)) { rental.drop(made); return toast("Nothing to rent right now."); }
    hired = made; rentEnds = playMs() + 600000;
    rental.blipOn(made, 1, 3, name);
    toast("Yours for 10 minutes. Follow the blue blip.");
}

static void mark(Vec3 at) { stuff.unblip(blip); target = at; blip = stuff.blip(at, 1, 8, NAMES[act]); }
static void racePoint() {
    static constexpr float BUOYS[][2] = {{-40, -30}, {-110, -60}, {-160, 10}, {-120, 90}, {-50, 80}, {0, 0}};
    mark(sea(here < 0 ? 0 : here, BUOYS[step][0], BUOYS[step][1]));
}

static void begin(int kind) {
    if (loading || !needSix()) return;
    const int b = nearest(150);
    if (b < 0) return toast("Go to a beach first.");
    if (kind != RACE && myCar()) return toast("Get out of your vehicle first.");
    endAct();
    if (!activityStart(NAMES[kind], endAct)) return;
    if (kind == RACE || (here >= 0 && here != b)) clearScene();      // the race keeps the water clear, and under 4 vehicles
    if (kind == RESCUE) { calling = false; if (callBlip) crowd.unblip(callBlip); callBlip = 0; }
    endRally();
    here = b; act = kind; step = 0; began = playMs(); home_ = myPlace();
    const int was = gen;
    if (kind == RACE) {
        loading = true;
        const int ski = stuff.car("seashark", sea(b));
        if (was != gen) return stuff.drop(ski);
        loading = false;
        if (!ski) { toast("No jet ski showed up."); return endAct(); }
        thing = ski; g::SET_PED_INTO_VEHICLE(me(), ski, -1);
        began = playMs(); racePoint();
    } else if (kind == SWIM) mark(shore(b, 50));
    else if (kind == RESCUE) {
        loading = true;
        const Vec3 at = off(shore(b, 30), b, static_cast<float>(dice(30) - 15), static_cast<float>(dice(40) - 20));
        const int swimmer = stuff.ped("a_m_y_beach_01", at);
        if (was != gen) return stuff.drop(swimmer);
        loading = false;
        if (!swimmer) { toast("False alarm."); return endAct(); }
        thing = swimmer; g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(swimmer, true);
        mark(at); toast("A swimmer needs help. Reach them.");
    } else if (kind == SUN) {
        const int towel = stuff.prop("prop_beach_towel_01", sand(home_.x, home_.y, home_.z - 1));
        if (was != gen) return stuff.drop(towel);
        g::TASK_START_SCENARIO_IN_PLACE(me(), "WORLD_HUMAN_SUNBATHE_BACK", 0, true);
        posed = true; healAt = playMs();
    } else target = off(home_, b, -static_cast<float>(dice(15)), static_cast<float>(dice(60) - 30));     // never out to sea
}

static void done(const char *key, int seconds, int cash) {
    const int old = std::atoi(settingRead(key).c_str());
    const bool record = !old || seconds < old;
    if (record) settingWrite(key, std::to_string(seconds));
    if (!pay(cash)) cash = 0;
    bigText(NAMES[act], record ? "New best" : "Finished");
    toast("Done in " + clockOf(seconds) + ". Paid " + money(cash) + ".");
    endAct();
}

static void doing() {
    const Vec3 mine = myPlace();
    const unsigned long long now = playMs();
    const int seconds = std::max(1, static_cast<int>((now - began) / 1000));
    if (ask(Key::G, act == SUN ? "Get up" : "Quit the activity")) return endAct();
    if (act == SUN) {
        hudLine("Relaxing in the sun", PINK);
        if (now >= healAt) {
            healAt = now + 1000;
            const int health = g::GET_ENTITY_HEALTH(me()), full = g::GET_ENTITY_MAX_HEALTH(me());
            if (health > 0 && health < full) g::SET_ENTITY_HEALTH(me(), std::min(full, health + 3), 0, 0);
        }
        return;
    }
    if (act == HUNT) {                                          // three finds, the last one is the good one
        const float away = flat(mine, target);
        hudLine("Find " + std::to_string(step + 1) + " of 3");
        hudLine(away < 3 ? "Right here" : away < 9 ? "Hot" : away < 18 ? "Warm" : away < 30 ? "Cool" : "Cold", away < 9 ? PINK : away < 18 ? WHITE : GREY);
        hudBar("Metal detector", std::clamp(1 - away / 40, 0.0f, 1.0f));
        if (!myCar() && now >= nextBeep) { nextBeep = now + 150 + static_cast<int>(std::min(away, 40.0f) * 35); click("NAV_UP_DOWN"); }
        if (away < 3 && !myCar() && ask(Key::E, "Dig")) {
            const int cash = step == 2 ? 500 + dice(16) * 100 : 50 + dice(6) * 50;
            toast(pay(cash) ? "You dug up " + money(cash) + "." : std::string("You found an old bottle cap."));
            if (++step >= 3) return endAct();
            target = off(home_, here, -static_cast<float>(dice(15)), static_cast<float>(dice(60) - 30));
        }
        return;
    }
    if (seconds > 180) { toast("Time is up."); return endAct(); }
    g::DRAW_MARKER(1, target.x, target.y, target.z - 1, 0, 0, 0, 0, 0, 0, 5, 5, 3, PINK.r, PINK.g, PINK.b, 140, false, false, 2, false, nullptr, nullptr, false);
    hudLine("Time " + clockOf(seconds));
    if (act == RESCUE) {
        if (!g::DOES_ENTITY_EXIST(thing) || !alive(thing)) { toast("The rescue is over."); return endAct(); }
        hudLine(step ? "Bring them to the beach" : "Reach the swimmer", PINK);
        if (!step) {
            if (seconds > 75) { streak = 0; toast("Too slow. Another lifeguard got them."); return endAct(); }
            hudBar("Swimmer", 1 - seconds / 75.0f);
            if (flat(mine, target) < 4) { step = 1; mark(vec(BEACHES[here].x, BEACHES[here].y, BEACHES[here].z)); }
            return;
        }
        g::SET_ENTITY_COORDS(thing, mine.x + 1, mine.y, mine.z, false, false, false, false);   // they hang on to you
        if (flat(mine, target) < 15) {
            const int cash = std::max(400, 1500 - seconds * 8) + std::min(streak, 6) * 250;
            ++streak;
            toast(pay(cash) ? "Swimmer safe. Paid " + money(cash) + ". In a row " + std::to_string(streak) + "." : std::string("Swimmer safe."));
            const int saved = thing;
            g::CLEAR_PED_TASKS(saved);
            stuff.letGo(saved); thing = 0; endAct();
        }
        return;
    }
    const int count = act == RACE ? 6 : 2;
    hudLine((act == RACE ? "Buoy " : "Swim leg ") + std::to_string(step + 1) + " of " + std::to_string(count), PINK);
    if (flat(mine, target) > (act == RACE ? 12 : 4) || (act == RACE ? myCar() != thing : myCar() != 0)) return;
    if (++step >= count) return done(act == RACE ? "ModBeachRaceBest" : "ModBeachSwimBest", seconds, act == RACE ? std::max(300, 2000 - seconds * 10) : std::max(200, 1000 - seconds * 5));
    if (act == RACE) racePoint();
    else mark(home_);
}

static void tick() {
    if (loading) return;
    if (hired && (playMs() >= rentEnds || !g::DOES_ENTITY_EXIST(hired))) {
        toast("Your rental time is over.");
        if (myCar() == hired) rental.letGo(hired);
        rental.clear(); hired = 0;
    }
    if (hired || act == RACE) tricks();
    if (act != NONE) return doing();
    scenery();
    if (here < 0 || myCar()) return;
    volleyball();
    if (rally) hudLine("Rally " + std::to_string(rally), PINK);
    if (ball && distanceTo(ball) < 3) {
        if (ask(Key::E, "Hit the ball") && g::DOES_ENTITY_EXIST(players[volley])) {
            ++rally; lastHit = playMs(); nextVolley = lastHit + 1600;
            hitTo(g::GET_ENTITY_COORDS(players[volley], true));
        }
    } else if (guard && g::DOES_ENTITY_EXIST(guard) && distanceTo(guard) < 3) {
        if (ask(Key::E, "Help the lifeguard")) begin(RESCUE);
        else if (!hired && ask(Key::R, "Rent a jet ski $200")) rent("seashark", "Rented jet ski");
    } else if (cart && distanceTo(cart) < 2 && ask(Key::E, "Buy a hot dog $5")) {
        if (cashNow() < 5 || !pay(-5)) return toast("You can't afford it.");
        g::SET_ENTITY_HEALTH(me(), std::min(g::GET_ENTITY_MAX_HEALTH(me()), g::GET_ENTITY_HEALTH(me()) + 25), 0, 0);
        toast("Hot and good. You feel better.");
    }
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        remember("ModBeachScene", &scene, true);
        p.title = "Beach life";
        p.items = {
            toggle("Busy beaches", "Sunbathers, volleyball and jet skis. Not in rain.", &scene),
            action("Rent a jet ski", "Pay $200 and it is yours for 10 minutes.", [] { rent("seashark", "Rented jet ski"); }),
            action("Rent a boat", "Pay $200 and it is yours for 10 minutes.", [] { rent("dinghy", "Rented boat"); }),
            action("Buoy race", "Race a jet ski round six buoys.", [] { begin(RACE); }),
            action("Swim challenge", "Swim out to the marker and back.", [] { begin(SWIM); }),
            action("Help the lifeguard", "Reach a swimmer and bring them in.", [] { begin(RESCUE); }),
            action("Sunbathe", "Lie on a towel and slowly heal.", [] { begin(SUN); }),
            action("Treasure hunt", "Search the sand with a metal detector.", [] { begin(HUNT); }),
            action("Quit the activity", "End what you are doing at the beach.", [] { if (act == NONE) return toast("Nothing is running."); endAct(); }),
        };
    }
    return p;
}
}
const Mod beachMod = {"Beach life", "Sunbathers, volleyball, boats and jet skis.", In::Six, page, tick, stop};
