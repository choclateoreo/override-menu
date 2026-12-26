// GTA 6 driving: Heavier cars, signals, seat belts and near misses.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>

namespace {                                    // several of these files use the same names
constexpr float MPH = 2.23694f;
static int weight;                             // 0 off, 1 to 3
static bool signals = true, hazards, belts, flash, wet, closeCalls = true, wobble = true, warnings = true, timer;

struct Run {                                   // lasts while you drive one car
    Vec3 last{}; bool moved = false;
    float turning = 0, holdOff = 0;
    int left = 0, right = 0;                   // signal lamps as we last set them
    bool belted = false, steered = false, smoked = false, limping = false, ready = false, timing = false, slow = false, high = false;
    unsigned long long started = 0, look = 0, flashEnd = 0, callShown = 0;
    std::map<int, float> near;                 // cars beside us, and how far ahead they were
};
static Run r;
static int car;
static Stuff stuff;
static int cab, driver, asked;                  // asked: goes up whenever a ride is called off

// Drift mode belongs to Stunts and drifting. When it's on, theirs wins.
static bool drifting() {
    static const bool *on = nullptr;
    if (!on) for (const Item &i : stuntsMod.page().items) if (i.label == "Drift mode") on = i.on;
    return on && *on;
}
static void lamps(bool left, bool right) {
    if (left != (r.left != 0)) g::SET_VEHICLE_INDICATOR_LIGHTS(car, 1, left);
    if (right != (r.right != 0)) g::SET_VEHICLE_INDICATOR_LIGHTS(car, 0, right);
    r.left = left; r.right = right;
}
static void unbelt() {
    if (!r.belted) return;
    g::SET_PED_CONFIG_FLAG(me(), 32, true);            // 32: can fly through the windscreen
    g::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(me(), 0);
    r.belted = false;
}
static void steerBack() { if (r.steered) g::SET_VEHICLE_STEER_BIAS(car, 0); r.steered = false; }

// Undo everything on the car we were driving.
static void release() {
    unbelt();
    if (car && g::DOES_ENTITY_EXIST(car)) {
        lamps(false, false); steerBack();
        if (r.high) g::SET_VEHICLE_FULLBEAM(car, false);
        if (r.limping) g::SET_ENTITY_MAX_SPEED(car, 540);
    }
    car = 0; r = Run{};
}
static void endRide() {
    ++asked;
    if (!cab && !driver) return;
    if (cab && g::DOES_ENTITY_EXIST(cab) && g::GET_VEHICLE_PED_IS_IN(me(), false) == cab) g::TASK_LEAVE_VEHICLE(me(), cab, 16);
    stuff.clear();                             // a cab you're still in is let go
    cab = driver = 0;
}
static void leaveRide() { endRide(); activityEnd(); }
static void stop() { release(); endRide(); }

static void ride() {
    if (!needSix()) return;
    if (cab) { toast("You already have a ride."); return; }
    if (myCar()) { toast("Get out of your car first."); return; }
    if (!activityStart("Ride along", endRide)) return;
    Vec3 road; float heading = 0;
    const Vec3 mine = myPlace();
    if (!roadNear(mine, &road, &heading)) road = mine;
    const int mineNo = asked;
    const int c = stuff.car("taxi", road, heading);
    const int p = c ? stuff.ped("s_m_m_gentransport", road, heading) : 0;
    if (asked != mineNo) { stuff.clear(); return; }
    if (!c || !p || !g::DOES_ENTITY_EXIST(c)) { stuff.clear(); activityEnd(); toast("No ride is free right now."); return; }
    cab = c; driver = p;
    g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(driver, true);
    g::SET_PED_INTO_VEHICLE(driver, cab, -1);
    g::SET_PED_INTO_VEHICLE(me(), cab, 0);
    g::TASK_VEHICLE_DRIVE_WANDER(driver, cab, 14.0f, 786603);     // obeys lights and traffic
    toast("Sit back and enjoy the ride.");
}

static void roof() {
    const int c = myCar();
    if (!c) { toast("Get in a car first."); return; }
    if (!g::IS_VEHICLE_A_CONVERTIBLE(c, false)) { toast("This car has no folding roof."); return; }
    const int state = g::GET_CONVERTIBLE_ROOF_STATE(c);
    if (state == 0 || state == 3) g::LOWER_CONVERTIBLE_ROOF(c, false); else g::RAISE_CONVERTIBLE_ROOF(c, false);
}
static std::string seconds(int tenths) { return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10); }
static void showBest() {
    const int t = std::atoi(settingRead("ModDrivingSixty").c_str());
    toast(t ? "Your best 0 to 60 is " + seconds(t) + " seconds." : "No time yet. Turn on the 0 to 60 timer and drive.");
}
static void timerTick(float speed) {
    if (speed < 0.5f) { r.ready = true; r.timing = false; return; }
    if (r.ready) { r.ready = false; r.timing = true; r.started = playMs(); }
    if (!r.timing) return;
    const int t = static_cast<int>((playMs() - r.started) / 100);
    if (speed * MPH >= 60) {
        r.timing = false;
        const int old = std::atoi(settingRead("ModDrivingSixty").c_str());
        if (!old || t < old) settingWrite("ModDrivingSixty", std::to_string(t));
        toast("0 to 60 in " + seconds(t) + " seconds" + (!old || t < old ? ", a new best." : "."));
    } else if (t > 300) r.timing = false;
    else hudLine("Timer " + seconds(t), GREY);
}

// A car that was ahead of you and is now behind, close by, at speed.
static void nearTick(float speed, bool hit) {
    if (hit || speed < 27) { r.near.clear(); return; }
    std::map<int, float> now;
    for (int other : closestCars(7)) {
        if (other == car) continue;
        const Vec3 at = g::GET_ENTITY_COORDS(other, false);
        const Vec3 rel = g::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(car, at.x, at.y, at.z);
        const float ahead = rel.y;
        const auto before = r.near.find(other);
        if (before != r.near.end() && before->second > 0 && ahead <= 0 && std::fabs(rel.x) < 2.7f) {
            r.callShown = playMs() + 2000;
            g::SHAKE_GAMEPLAY_CAM("SMALL_EXPLOSION_SHAKE", 0.05f);
        }
        now[other] = ahead;
    }
    r.near = std::move(now);
}

static void tick() {
    if (cab) {
        if (!g::DOES_ENTITY_EXIST(cab) || !alive(driver) || g::GET_VEHICLE_PED_IS_IN(me(), false) != cab) leaveRide();
        else if (ask(Key::G, "Leave the ride")) leaveRide();
        return;
    }
    if (!weight && !signals && !hazards && !belts && !flash && !wet && !closeCalls && !wobble && !warnings && !timer) {
        if (car) release();
        return;
    }
    int now = myCar();
    if (now && g::GET_PED_IN_VEHICLE_SEAT(now, -1, false) != me()) now = 0;
    if (now != car) { release(); car = now; }
    if (!car) return;

    const float dt = std::min(0.05f, g::GET_FRAME_TIME()), speed = g::GET_ENTITY_SPEED(car), steer = g::GET_CONTROL_NORMAL(0, 59);
    const bool wheels = g::IS_VEHICLE_ON_ALL_WHEELS(car);
    const unsigned long long t = playMs();

    if (!belts) unbelt();
    else if (!r.belted && speed < 1 && ask(Key::E, "Buckle up")) {
        g::SET_PED_CONFIG_FLAG(me(), 32, false);
        g::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(me(), 1);
        g::PLAY_SOUND_FRONTEND(-1, "SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET", true);
        r.belted = true;
        toast("Seat belt on.");
    }

    // A long turn starts the signal. It stays on a moment after you straighten.
    r.turning = std::fabs(steer) > 0.5f ? r.turning + dt : 0;
    if (r.turning > 0.6f) r.holdOff = 0.8f; else r.holdOff = std::max(0.0f, r.holdOff - dt);
    static float side;
    if (r.turning > 0.6f) side = steer;
    if (hazards || !blinking) lamps(hazards || (signals && r.holdOff > 0 && side < 0), hazards || (signals && r.holdOff > 0 && side > 0));

    // Weight: a little of your old path is kept in corners, the launch is softer, the brakes bite harder.
    const float lag = weight * 0.04f + (wet && g::GET_RAIN_LEVEL() > 0.2f ? 0.12f : 0.0f);
    float along = 0;
    if (weight && wheels) {
        const float forward = g::GET_ENTITY_SPEED_VECTOR(car, true).y;
        if (holding(71) && speed < 12 && forward > -0.5f) along -= weight * 0.8f;
        if (holding(72) && forward > 1) along -= weight * 2.0f;
        const float roll = speed > 8 ? steer * std::min(speed, 40.0f) * weight * 0.02f * dt : 0;
        if (along != 0 || roll != 0) g::APPLY_FORCE_TO_ENTITY(car, 1, roll, along * dt, 0, 0, 0, 0.4f, 0, true, true, true, false, true);   // pushed high up, so the body leans
    }
    if (lag > 0 && !drifting() && wheels && speed > 6 && !g::HAS_ENTITY_COLLIDED_WITH_ANYTHING(car)) {
        const Vec3 v = g::GET_ENTITY_VELOCITY(car);
        if (r.moved) {
            const float k = std::exp(-dt / lag);
            const float x = v.x + (r.last.x - v.x) * k, y = v.y + (r.last.y - v.y) * k;
            const float len = std::hypot(x, y), keep = len > 0.1f ? std::hypot(v.x, v.y) / len : 0;
            r.last = vec(x * keep, y * keep, v.z);
            if (keep > 0) g::SET_ENTITY_VELOCITY(car, r.last.x, r.last.y, v.z);
        } else r.last = v;
        r.moved = true;
    } else r.moved = false;

    if (flash) {
        if (holding(86) && !r.flashEnd) r.flashEnd = t + 900;
        const bool high = r.flashEnd > t && (r.flashEnd - t) % 300 > 150;
        if (high != r.high) g::SET_VEHICLE_FULLBEAM(car, r.high = high);
        if (r.flashEnd <= t && !holding(86)) r.flashEnd = 0;
    } else if (r.high) g::SET_VEHICLE_FULLBEAM(car, r.high = false);

    if (closeCalls && r.callShown > t) hudLine("Close call", PINK);
    if (r.limping) hudLine("Damaged engine", GREY);
    if (timer) timerTick(speed); else r.ready = r.timing = false;

    if (t < r.look) {
        if (r.steered) g::SET_VEHICLE_STEER_BIAS(car, 0.06f * std::sin(t % 600 * 0.01047f));
        return;
    }
    r.look = t + 250;
    if (closeCalls) nearTick(speed, g::HAS_ENTITY_COLLIDED_WITH_ANYTHING(car));

    bool burst = false;
    if (wobble && speed > 5) for (int w : {0, 1, 4, 5}) burst = burst || g::IS_VEHICLE_TYRE_BURST(car, w, false);
    if (burst) { g::SET_VEHICLE_STEER_BIAS(car, 0.06f); r.steered = true; } else steerBack();


    const float health = warnings ? g::GET_VEHICLE_ENGINE_HEALTH(car) : 1000.0f;
    if (health < 500 && !r.smoked) { r.smoked = true; toast("The engine is smoking. Get it repaired soon."); }
    else if (health > 800) r.smoked = false;
    const bool limp = health < 300 && g::IS_THIS_MODEL_A_CAR(g::GET_ENTITY_MODEL(car));      // never a plane
    if (limp != r.limping) {
        g::SET_ENTITY_MAX_SPEED(car, limp ? 18.0f : 540.0f);
        if (limp) toast("The car can only limp along now.");
        r.limping = limp;
    }
}

Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "GTA 6 driving";
        rememberNumber("ModDrivingWeight", &weight, 4);
        remember("ModDrivingSignals", &signals, true); remember("ModDrivingClose", &closeCalls, true);
        remember("ModDrivingWobble", &wobble, true); remember("ModDrivingDamage", &warnings, true);
        remember("ModDrivingBelt", &belts); remember("ModDrivingFlash", &flash);
        remember("ModDrivingWet", &wet); remember("ModDrivingTimer", &timer);
        session(&hazards);
        whenOff([] { weight = 0; stop(); activityEnd(); });
        p.items = {
            choice("Heavier cars", "More weight, softer launch, stronger brakes.", &weight, {"Off", "Light", "Medium", "Heavy"}, [] {}),
            toggle("Wet roads", "Cars slide a little in the rain.", &wet),
            toggle("Turn signals", "They come on in a long turn.", &signals),
            toggle("Hazard lights", "Blink both sides.", &hazards),
            toggle("High beam flash", "The horn flashes your headlights.", &flash),
            toggle("Seat belt", "Buckle up when stopped. No flying out.", &belts),
            toggle("Close calls", "Passing cars fast and close shakes a bit.", &closeCalls),
            toggle("Flat tire wobble", "A burst tire pulls at the wheel.", &wobble),
            toggle("Damage matters", "A broken engine can only limp along.", &warnings),
            toggle("0 to 60 timer", "Times every start from a stop.", &timer),
            action("Best time", "Your fastest 0 to 60.", showBest),
            action("Convertible roof", "Fold the roof down or put it up.", roof),
            action("Ride along", "A cab picks you up and drives around.", ride),
        };
    }
    return p;
}
}
const Mod drivingMod = {"GTA 6 driving", "Heavier cars, signals, seat belts and near misses.", In::Six, page, tick, stop};
