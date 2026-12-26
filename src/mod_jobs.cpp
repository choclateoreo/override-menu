// Jobs: go somewhere, pick something up, take it somewhere, get paid. It repeats until you quit.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {                                    // several of these files use the same names
enum { TAXI, PIZZA, MEDIC, DELIVERY, COURIER, RUBBISH };
enum { FETCH, LOADING, TAKE };
static constexpr struct { const char *label, *hint, *car, *fetch, *take; int base; } KINDS[] = {      // fetch nullptr: no pickup leg
    {"Taxi", "Drive riders around. Smooth and fast earns more.", "taxi", "Pick up the rider", "Drive the rider there", 250},
    {"Pizza delivery", "Get pizzas to doors before they go cold.", "faggio", nullptr, "Deliver the pizza", 200},
    {"Paramedic", "Take hurt people to a hospital.", "ambulance", "Reach the patient", "Get them to the hospital", 450},
    {"Car delivery", "Fetch a car for a buyer. Damage lowers pay.", nullptr, "Get the buyer's car", "Take the car to the buyer", 900},
    {"Courier run", "Collect packages and drop them on time.", "boxville2", "Collect the package", "Drop off the package", 300},
    {"Trash route", "Empty trash cans around town against the clock.", "trash", nullptr, "Empty the next can", 220}};
static constexpr const char *RIDERS[] = {"a_m_y_business_01", "a_f_y_tourist_01", "a_m_m_skater_01", "a_f_m_bevhills_01"};
static constexpr const char *WANTED[] = {"sultan", "buffalo", "sentinel", "dominator"};
static constexpr float HOSPITALS[][3] = {{298.6f, -584.6f, 43.3f}, {338.5f, -1394, 32.5f}, {-449.7f, -340.7f, 34.5f}, {1839.5f, 3672.7f, 34.3f}, {-247.8f, 6331.5f, 32.4f}};

static Stuff stuff;
static int job = -1, phase, thing, blip, streak, earned, crashes, gen;
static Vec3 target; static float legLength;
static unsigned long long deadline, loadAt, crashAt, spawnAt;

static void stop() {
    ++gen;
    if (job >= 0) { job = -1; activityEnd(); }
    stuff.clear(); thing = blip = 0; streak = earned = 0;
}
static float flat(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
static bool rider() { return job == TAXI || job == MEDIC; }

static void head(int next, Vec3 to) {
    phase = next; target = to; legLength = flat(myPlace(), to); crashes = 0;
    stuff.unblip(blip);
    blip = stuff.blip(to, 1, 8, next == TAKE ? KINDS[job].take : KINDS[job].fetch, true);
    deadline = playMs() + 40000 + static_cast<int>(legLength) * 125;
}
static void newOrder() {
    stuff.drop(thing); thing = 0;
    const Vec3 at = spotAway(150, 450);
    head(KINDS[job].fetch ? FETCH : TAKE, at);
}
static void fail(const char *why) { streak = 0; newOrder(); toast(why); }

static void paid() {
    const int left = static_cast<int>((deadline - playMs()) / 1000);
    int cash = KINDS[job].base + static_cast<int>(legLength / 4) + streak * 100;
    if (job == DELIVERY) cash = static_cast<int>(cash * std::clamp(g::GET_VEHICLE_BODY_HEALTH(thing) / 1000.0f, 0.1f, 1.0f));
    else cash += left * 3 - crashes * 75;
    cash = std::clamp(cash, 50, 2000);
    if (!pay(cash)) cash = 0;
    earned += cash; ++streak;
    if (streak > std::atoi(settingRead("ModJobsBest").c_str())) settingWrite("ModJobsBest", std::to_string(streak));
    toast("Paid " + money(cash) + ". Streak " + std::to_string(streak) + ".");
    if (rider() && g::DOES_ENTITY_EXIST(thing)) { g::TASK_LEAVE_VEHICLE(thing, myCar(), 0); stuff.letGo(thing); thing = 0; }
    if (job == DELIVERY) { g::TASK_LEAVE_VEHICLE(me(), thing, 0); stuff.letGo(thing); thing = 0; }
    newOrder();
}

// People, bins and the buyer's car only appear once you're close, so they don't fall through an unloaded street.
static void appear() {
    if (thing || playMs() < spawnAt || flat(myPlace(), target) > 120 || !(phase == FETCH ? job != COURIER : job == RUBBISH)) return;
    spawnAt = playMs() + 1000;
    const int was = gen;
    int made = 0;
    if (rider()) {
        Vec3 at = target;
        if (Vec3 safe; g::GET_SAFE_COORD_FOR_PED(target.x, target.y, target.z, true, &safe, 0)) at = safe;
        made = stuff.ped(RIDERS[dice(4)], at);
        if (was == gen && made) {
            g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(made, true);
            if (job == MEDIC) g::SET_ENTITY_HEALTH(made, 130, 0, 0);
        }
    } else if (job == DELIVERY) made = stuff.car(WANTED[dice(4)], target);
    else {
        made = stuff.prop("prop_bin_01a", target, false);
        if (was == gen && made) g::PLACE_OBJECT_ON_GROUND_PROPERLY(made);
    }
    if (was == gen) thing = made;
    else stuff.drop(made);                     // quit while the model was loading
}

static void begin(int kind) {
    if (!activityStart(KINDS[kind].label, stop)) return;
    const int was = gen;
    int car = myCar();
    const bool seats = kind != TAXI && kind != MEDIC ? true : car && g::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(car) > 0;
    if (KINDS[kind].car && (!car || !seats)) {
        car = stuff.car(KINDS[kind].car, g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 3, 2, 0), g::GET_ENTITY_HEADING(me()));
        if (was != gen) return stuff.drop(car);
        if (car) g::SET_PED_INTO_VEHICLE(me(), car, -1);
        else toast("No work car showed up. Use any car.");
    }
    job = kind; newOrder();
}

static void arrive(int car, float speed) {
    const bool stopped = speed < 2;
    if (phase == LOADING) {
        if (!car) { phase = FETCH; return; }
        if (g::IS_PED_IN_VEHICLE(thing, car, false)) {
            Vec3 to = spotAway(350, 900);
            if (job == MEDIC) {
                float best = 1e9f;
                for (const auto &h : HOSPITALS) if (const Vec3 at = vec(h[0], h[1], h[2]); flat(myPlace(), at) < best) { best = flat(myPlace(), at); to = at; }
            }
            head(TAKE, to);
        } else if (playMs() > loadAt) { g::SET_PED_INTO_VEHICLE(thing, car, g::IS_VEHICLE_SEAT_FREE(car, 2, false) ? 2 : 0); loadAt = playMs() + 3000; }
        return;
    }
    if (phase == FETCH) {
        if (job == DELIVERY) { if (thing && car == thing) head(TAKE, spotAway(350, 900)); }
        else if (job == COURIER) { if (stopped && flat(myPlace(), target) < 8) head(TAKE, spotAway(250, 700)); }
        else if (car && stopped && thing && distanceTo(thing) < 15) {
            phase = LOADING; loadAt = playMs() + 15000;
            g::TASK_ENTER_VEHICLE(thing, car, 15000, g::IS_VEHICLE_SEAT_FREE(car, 2, false) ? 2 : 0, 1.0f, 1, nullptr);
        }
        return;
    }
    if (!stopped || flat(myPlace(), target) > (job == MEDIC ? 20 : 8)) return;
    if (rider() && !(car && g::IS_PED_IN_VEHICLE(thing, car, false))) return;
    if (job == DELIVERY && car != thing) return;
    paid();
}

static void tick() {
    if (job < 0) return;
    if (thing && (rider() ? !alive(thing) : !g::DOES_ENTITY_EXIST(thing))) {
        if (rider()) { stuff.letGo(thing); thing = 0; }      // a dead rider stays in the street
        return fail("The job fell through. The streak is gone.");
    }
    if (job == DELIVERY && thing && g::GET_ENTITY_HEALTH(thing) <= 0) return fail("That car is wrecked. The streak is gone.");
    if (playMs() >= deadline) return fail("Too slow. The streak is gone.");
    const int was = gen;
    appear();
    if (was != gen || job < 0) return;
    const int car = myCar();
    const float speed = g::GET_ENTITY_SPEED(car ? car : me());
    if (car && speed > 6 && playMs() > crashAt && g::HAS_ENTITY_COLLIDED_WITH_ANYTHING(car)) { ++crashes; crashAt = playMs() + 2000; }
    if (flat(myPlace(), target) < 80) g::DRAW_MARKER(1, target.x, target.y, target.z - 1, 0, 0, 0, 0, 0, 0, 4, 4, 1, PINK.r, PINK.g, PINK.b, 140, false, false, 2, false, nullptr, nullptr, false);
    const auto &k = KINDS[job];
    hudLine(phase == TAKE ? k.take : k.fetch, PINK);
    if (rider() && !car) hudLine("Get back in a car.");
    hudLine("Time " + clockOf(static_cast<int>((deadline - playMs()) / 1000)));
    hudLine("Earned " + money(earned) + ", streak " + std::to_string(streak), GREY);
    if (speed < 1 && ask(Key::G, "Quit the job")) { toast("Shift over. You made " + money(earned) + "."); return stop(); }
    arrive(car, speed);
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Jobs";
        for (int i = 0; i < 6; ++i) p.items.push_back(action(KINDS[i].label, KINDS[i].hint, [i] { begin(i); }));
        p.items.push_back(action("Quit the job", "Stop working and keep what you made.", [] {
            if (job < 0) return toast("No job is running.");
            toast("Shift over. You made " + money(earned) + ".");
            stop();
        }));
        p.items.push_back(action("Best streak", "Your longest run of paid orders.", [] {
            toast("Best streak: " + std::to_string(std::atoi(settingRead("ModJobsBest").c_str())) + ".");
        }));
    }
    return p;
}
}
const Mod jobsMod = {"Jobs", "Taxi, pizza, paramedic and more, for real money.", In::Fun, page, tick, stop};
