// Beach life: the real beaches get sunbathers, joggers, jet skis and things to do.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {                                    // several of these files use the same names
struct Beach { float x, y, z, seaX, seaY; };
static constexpr Beach BEACHES[] = {{-1201, -1570, 4.6f, -1400, -1680}, {-1470, -1390, 2.5f, -1620, -1470}, {-1850, -1231, 13, -1930, -1320}, {-3192, 1100, 3, -3280, 1100}};
enum { NONE, RACE, SWIM, RESCUE, SUN, HUNT };
static constexpr const char *NAMES[] = {"", "Buoy race", "Swim challenge", "Lifeguard help", "Sunbathing", "Treasure hunt"};

static Stuff crowd, stuff, rental;             // the scenery, the thing you're doing, and what you rented
static bool scene = true, loading;
static int here = -1, people, rides, act, step, blip, thing, guard, ball, hired, gen, crowdGen;
static Vec3 target, home_;
static unsigned long long nextLook, nextSpawn, began, rentEnds, healAt;

static float flat(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
static Vec3 sand(float x, float y, float z) {
    float ground;
    return vec(x, y, g::GET_GROUND_Z_FOR_3D_COORD(x, y, z + 10, &ground, false, false) ? ground : z);
}
static Vec3 sea(int b, float dx = 0, float dy = 0) { return vec(BEACHES[b].seaX + dx, BEACHES[b].seaY + dy, 0); }
static int nearest(float within) {
    const Vec3 mine = myPlace();
    int found = -1;
    for (int i = 0; i < 4; ++i)
        if (const float d = flat(mine, vec(BEACHES[i].x, BEACHES[i].y, 0)); d < within) { within = d; found = i; }
    return found;
}

static void clearScene() { ++crowdGen; crowd.clear(); here = -1; people = rides = guard = ball = 0; }
static void endAct() {
    ++gen; loading = false;
    if (act == NONE) return;
    if (act == SUN) { g::CLEAR_PED_TASKS(me()); posed = false; }
    act = NONE; activityEnd();
    stuff.clear(); thing = blip = 0;
}
static void stop() {
    endAct(); clearScene();
    rental.clear(); hired = 0;
}

// One thing at a time, so loading models never stalls a frame for long.
static void populate() {
    static constexpr struct { const char *model, *doing; float dx, dy; } FOLK[] = {
        {"a_m_y_beach_01", "WORLD_HUMAN_STAND_IMPATIENT", 4, 0},           // the lifeguard
        {"a_f_y_beach_01", "WORLD_HUMAN_SUNBATHE", -8, 6}, {"a_m_y_beach_01", "WORLD_HUMAN_SUNBATHE", -10, 8},
        {"a_m_y_musclbeac_01", "WORLD_HUMAN_MUSCLE_FLEX", 12, -6}, {"a_f_y_beach_01", "WORLD_HUMAN_JOG_STANDING", 8, 14},
        {"a_m_y_beach_01", nullptr, -14, -10}, {"a_f_y_beach_01", "WORLD_HUMAN_PARTYING", -4, -14}, {"a_m_y_beach_01", "WORLD_HUMAN_PARTYING", -2, -15}};
    const Beach &b = BEACHES[here];
    const int hour = g::GET_CLOCK_HOURS(), was = crowdGen;
    if (people < 8) {
        const auto &f = FOLK[people++];
        if (people > 6 && (hour < 17 || hour > 21)) return;      // the music party is for sunset
        const int p = crowd.ped(f.model, sand(b.x + f.dx, b.y + f.dy, b.z), static_cast<float>(dice(360)));
        if (was != crowdGen) return crowd.drop(p);
        if (!p) return;
        if (people == 1) guard = p;
        if (f.doing) g::TASK_START_SCENARIO_IN_PLACE(p, f.doing, 0, true);
        else g::TASK_WANDER_STANDARD(p, 10, 10);
    } else if (rides < 3) {
        const int n = rides++;
        const int v = n == 2 ? crowd.car("blazer", sand(b.x + 18, b.y + 10, b.z)) : crowd.car(n ? "dinghy" : "seashark", sea(here, n * 25.0f, n * 30.0f));
        if (was != crowdGen) return crowd.drop(v);
        if (!v || n == 2) return;
        const int driver = crowd.ped(n ? "a_m_y_beach_01" : "a_f_y_beach_01", sea(here, n * 25.0f, n * 30.0f + 3));
        if (was != crowdGen) return crowd.drop(driver);
        if (!driver) return;
        g::SET_PED_INTO_VEHICLE(driver, v, -1);
        g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(driver, true);
        g::TASK_VEHICLE_DRIVE_WANDER(driver, v, 14, 786603);
    } else if (!ball) {
        const int made = crowd.prop("prop_beach_volball01", sand(b.x + 3, b.y + 5, b.z), false);
        if (was != crowdGen) return crowd.drop(made);
        ball = made ? made : -1;
    }
}

static void scenery() {
    const unsigned long long now = playMs();
    if (now >= nextLook) {
        nextLook = now + 1000;
        const int hour = g::GET_CLOCK_HOURS();
        if (here >= 0 && (!scene || hour < 7 || hour > 19 || flat(myPlace(), vec(BEACHES[here].x, BEACHES[here].y, 0)) > 150)) clearScene();
        else if (here < 0 && scene && hour >= 7 && hour <= 19) here = nearest(90);
    }
    if (here >= 0 && now >= nextSpawn) { nextSpawn = now + 400; populate(); }
}

static void rent(const char *model, const char *name) {
    if (!needSix()) return;
    const int b = nearest(150), was = gen;
    if (b < 0) return toast("Go to a beach first.");
    if (hired) return toast("You already have a rental.");
    if (cashNow() < 200) return toast("You can't afford it.");
    const int made = rental.car(model, sea(b, -10, -10));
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
    } else if (kind == SWIM) mark(sea(b, -30, -20));
    else if (kind == RESCUE) {
        loading = true;
        const Vec3 at = sea(b, static_cast<float>(dice(40) - 20), static_cast<float>(dice(40) - 20));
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
    } else target = vec(home_.x + dice(50) - 25, home_.y + dice(50) - 25, home_.z);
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
    if (act == HUNT) {
        const float away = flat(mine, target);
        hudBar("Metal detector", std::clamp(1 - away / 35, 0.0f, 1.0f));
        if (away < 3 && !myCar() && ask(Key::E, "Dig")) {
            const int cash = 100 + dice(15) * 50;
            toast(pay(cash) ? "You dug up " + money(cash) + "." : std::string("You found an old bottle cap."));
            endAct();
        }
        return;
    }
    if (seconds > 180) { toast("Time is up."); return endAct(); }
    g::DRAW_MARKER(1, target.x, target.y, target.z - 1, 0, 0, 0, 0, 0, 0, 5, 5, 3, PINK.r, PINK.g, PINK.b, 140, false, false, 2, false, nullptr, nullptr, false);
    hudLine("Time " + clockOf(seconds));
    if (act == RESCUE) {
        if (!g::DOES_ENTITY_EXIST(thing) || !alive(thing)) { toast("The rescue is over."); return endAct(); }
        hudLine(step ? "Bring them to the beach." : "Reach the swimmer.", PINK);
        if (!step) {
            if (flat(mine, target) < 4) { step = 1; mark(vec(BEACHES[here].x, BEACHES[here].y, BEACHES[here].z)); }
            return;
        }
        g::SET_ENTITY_COORDS(thing, mine.x + 1, mine.y, mine.z, false, false, false, false);   // they hang on to you
        if (flat(mine, target) < 15) {
            const int cash = std::max(400, 1500 - seconds * 8);
            toast(pay(cash) ? "Swimmer safe. Paid " + money(cash) + "." : std::string("Swimmer safe."));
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
    if (act != NONE) return doing();
    scenery();
    if (here < 0 || myCar()) return;
    if (ball > 0 && distanceTo(ball) < 2 && ask(Key::E, "Kick the ball")) {
        const Vec3 way = g::GET_ENTITY_FORWARD_VECTOR(me());
        g::SET_ENTITY_VELOCITY(ball, way.x * 9, way.y * 9, 5);
    } else if (guard && g::DOES_ENTITY_EXIST(guard) && distanceTo(guard) < 3) {
        if (ask(Key::E, "Help the lifeguard")) begin(RESCUE);
        else if (!hired && ask(Key::R, "Rent a jet ski $200")) rent("seashark", "Rented jet ski");
    }
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        remember("ModBeachScene", &scene, true);
        p.title = "Beach life";
        p.items = {
            toggle("Busy beaches", "Sunbathers, joggers and jet skis by day.", &scene),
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
