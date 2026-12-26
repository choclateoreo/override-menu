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
static bool signals = true, hazards, belts, flash, wet, closeCalls = true, reacts = true, wobble = true, warnings = true, timer;

struct Run {                                   // lasts while you drive one car
    Vec3 last{}; bool moved = false;
    float turning = 0, holdOff = 0;
    int left = 0, right = 0;                   // signal lamps as we last set them
    bool belted = false, steered = false, smoked = false, limping = false, ready = false, timing = false, slow = false, high = false;
    int kind = -1, calls = 0;                    // the car's class, and close calls in a row
    bool raining = false;
    unsigned long long since = 0, quiet = 0, started = 0, look = 0, flashEnd = 0, callShown = 0;
    std::map<int, float> near;                 // cars beside us, and how far ahead they were
};
static Run r;
static int car;
static int broke;                              // a car with a sick engine that you can fix at the hood
static unsigned long long fixFrom, hoodLook;
static bool atHood;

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
static void endFix() {
    if (!fixFrom) return;
    fixFrom = 0; posed = false;
    g::CLEAR_PED_TASKS(me());
    if (broke && g::DOES_ENTITY_EXIST(broke)) g::SET_VEHICLE_DOOR_SHUT(broke, 4, false);
}
static void stop() {
    release(); endFix();
    broke = 0; atHood = false; hoodLook = 0;
}

// Walk up to the front of a car you broke and fix enough to drive on.
static void hoodTick() {
    const unsigned long long t = playMs();
    if (fixFrom) {
        const float done = (t - fixFrom) / 6000.0f;
        if (!g::DOES_ENTITY_EXIST(broke) || myCar()) { endFix(); return; }
        hudBar("Fixing the engine", done);
        if (ask(Key::G, "Stop fixing")) endFix();
        else if (done >= 1) {
            g::SET_VEHICLE_ENGINE_HEALTH(broke, 750);
            endFix(); broke = 0; atHood = false;
            click("SELECT");
            toast("The engine runs again. It still wants a proper repair.");
        }
        return;
    }
    if (t >= hoodLook) {
        hoodLook = t + 250;
        if (!g::DOES_ENTITY_EXIST(broke) || distanceTo(broke) > 150) { broke = 0; atHood = false; return; }
        atHood = !myCar() && apart(myPlace(), g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(broke, 0, 2.6f, 0)) < 1.8f && g::GET_ENTITY_SPEED(broke) < 1;
    }
    if (!atHood || !ask(Key::E, "Fix the engine")) return;
    const int mine = broke;
    const bool anim = loadAnim("mini@repair");
    if (broke != mine || !g::DOES_ENTITY_EXIST(broke)) return;
    fixFrom = playMs(); posed = true;
    g::SET_VEHICLE_DOOR_OPEN(broke, 4, false, false);
    if (anim) play(me(), "mini@repair", "fixing_a_ped", 1);
}

// Your front passenger has opinions.
static void passenger(const char *line) {
    if (!reacts || playMs() < r.quiet) return;
    const int who = g::GET_PED_IN_VEHICLE_SEAT(car, 0, false);
    if (!who || who == me() || !alive(who)) return;
    r.quiet = playMs() + 6000;
    say(who, line, "GENERIC_CURSE_MED");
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
        toast("0 to 60 in " + seconds(t) + " seconds" + (!old || t < old ? ", a new best." : ". Best is " + seconds(old) + "."));
    } else if (t > 300) r.timing = false;
    else hudLine("Timer " + seconds(t), GREY);
}

// A car that was ahead of you and is now behind, close by, at speed.
static void nearTick(float speed, bool hit) {
    if (hit || speed < 22) { r.near.clear(); return; }
    std::map<int, float> now;
    for (int other : closestCars(7)) {
        if (other == car) continue;
        const Vec3 at = g::GET_ENTITY_COORDS(other, false);
        const Vec3 rel = g::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(car, at.x, at.y, at.z);
        const float ahead = rel.y;
        const auto before = r.near.find(other);
        if (before != r.near.end() && before->second > 0 && ahead <= 0 && std::fabs(rel.x) < 2.7f) {
            r.calls = playMs() < r.callShown + 6000 ? r.calls + 1 : 1;
            r.callShown = playMs() + 2000;
            passenger("GENERIC_FRIGHTENED_MED");
            const int them = reacts ? g::GET_PED_IN_VEHICLE_SEAT(other, -1, false) : 0;
            if (them && them != me() && alive(them)) {          // the car you cut past leans on the horn
                g::START_VEHICLE_HORN(other, 1500, static_cast<int>(joaat("HELDDOWN")), false);
                say(them, "GENERIC_INSULT_HIGH", "GENERIC_CURSE_MED");
            }
            g::SHAKE_GAMEPLAY_CAM("SMALL_EXPLOSION_SHAKE", 0.05f);
        }
        now[other] = ahead;
    }
    r.near = std::move(now);
}

static void tick() {
    if (broke) hoodTick();
    if (!weight && !reacts && !signals && !hazards && !belts && !flash && !wet && !closeCalls && !wobble && !warnings && !timer) {
        if (car) release();
        return;
    }
    int now = myCar();
    if (now && g::GET_PED_IN_VEHICLE_SEAT(now, -1, false) != me()) now = 0;
    if (now != car) { release(); car = now; r.since = playMs(); }
    if (!car) return;

    const float dt = std::min(0.05f, g::GET_FRAME_TIME()), speed = g::GET_ENTITY_SPEED(car), steer = g::GET_CONTROL_NORMAL(0, 59);
    const bool wheels = g::IS_VEHICLE_ON_ALL_WHEELS(car);
    const unsigned long long t = playMs();

    if (!belts) unbelt();
    else if (!r.belted && speed < 1 && t - r.since < 10000 && ask(Key::E, "Buckle up")) {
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

    // Weight by the kind of car and the speed: old path kept in corners, softer launch, brakes that bite. Rain stretches both.
    if (weight && r.kind < 0) r.kind = g::GET_VEHICLE_CLASS_FROM_NAME(g::GET_ENTITY_MODEL(car));
    const bool light = r.kind == 8 || r.kind == 13 || (r.kind >= 14 && r.kind <= 16) || r.kind == 21;     // bikes, boats, aircraft, trains
    const float heft = light ? 0.0f : r.kind == 6 || r.kind == 7 ? 0.7f : r.kind == 2 || r.kind == 9 || (r.kind >= 10 && r.kind <= 12) || r.kind == 20 ? 1.3f : 1.0f;
    const float mass = weight * heft;
    const float lag = mass * 0.04f * std::clamp(speed / 30.0f, 0.4f, 1.0f) + (r.raining && !light ? 0.12f : 0.0f);
    float along = 0;
    if (mass > 0 && wheels) {
        const float forward = g::GET_ENTITY_SPEED_VECTOR(car, true).y;
        if (holding(71) && speed < 12 && forward > -0.5f) along -= mass * (r.raining ? 1.4f : 0.8f);
        if (holding(72) && forward > 1) along -= mass * (r.raining ? 0.6f : 2.0f);
        float roll = speed > 8 ? steer * std::min(speed, 40.0f) * mass * 0.02f * dt : 0;
        if (roll != 0 && std::fabs(g::GET_ENTITY_ROLL(car)) > 12) roll = 0;            // lean, never tip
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

    if (closeCalls && r.callShown > t) hudLine(r.calls > 1 ? "Close call x" + std::to_string(r.calls) : "Close call", PINK);
    if (r.limping) hudLine("Damaged engine", GREY);
    if (timer) timerTick(speed); else r.ready = r.timing = false;

    if (t < r.look) {
        if (r.steered) g::SET_VEHICLE_STEER_BIAS(car, 0.06f * std::sin(t % 600 * 0.01047f));
        return;
    }
    r.look = t + 250;
    r.raining = wet && g::GET_RAIN_LEVEL() > 0.2f;
    const bool hit = (closeCalls || reacts) && speed > 8 && g::HAS_ENTITY_COLLIDED_WITH_ANYTHING(car);
    if (hit) { r.calls = 0; r.callShown = 0; passenger("GENERIC_SHOCKED_HIGH"); }
    if (closeCalls) nearTick(speed, hit);

    bool burst = false;
    if (wobble && speed > 5) for (int w : {0, 1, 4, 5}) burst = burst || g::IS_VEHICLE_TYRE_BURST(car, w, false);
    if (burst) { g::SET_VEHICLE_STEER_BIAS(car, 0.06f); r.steered = true; } else steerBack();


    const float health = warnings ? g::GET_VEHICLE_ENGINE_HEALTH(car) : 1000.0f;
    if (health < 500 && g::IS_THIS_MODEL_A_CAR(g::GET_ENTITY_MODEL(car))) broke = car;
    else if (broke == car) broke = 0;
    if (health < 500 && !r.smoked) { r.smoked = true; toast("The engine is smoking. Stop, get out and fix it at the hood."); }
    else if (health > 800) r.smoked = false;
    const bool limp = health < 150 && g::IS_THIS_MODEL_A_CAR(g::GET_ENTITY_MODEL(car));      // never a plane
    if (limp != r.limping) {
        g::SET_ENTITY_MAX_SPEED(car, limp ? 18.0f : 540.0f);
        if (limp) toast("The car can only limp. Fix the engine at the hood.");
        r.limping = limp;
    }
}

Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "GTA 6 driving";
        rememberNumber("ModDrivingWeight", &weight, 4);
        remember("ModDrivingSignals", &signals, true); remember("ModDrivingClose", &closeCalls, true); remember("ModDrivingReact", &reacts, true);
        remember("ModDrivingWobble", &wobble, true); remember("ModDrivingDamage", &warnings, true);
        remember("ModDrivingBelt", &belts); remember("ModDrivingFlash", &flash);
        remember("ModDrivingWet", &wet); remember("ModDrivingTimer", &timer);
        session(&hazards);
        whenOff([] { weight = 0; stop(); });
        p.items = {
            choice("Heavier cars", "Weight that fits the car. Bikes stay quick.", &weight, {"Off", "Light", "Medium", "Heavy"}, [] {}),
            toggle("Wet roads", "Rain means slides and longer stops.", &wet),
            toggle("Turn signals", "They come on in a long turn.", &signals),
            toggle("Hazard lights", "Blink both sides.", &hazards),
            toggle("High beam flash", "The horn flashes your headlights.", &flash),
            toggle("Seat belt", "Buckle up when stopped. No flying out.", &belts),
            toggle("Close calls", "Pass cars close and fast to build a streak.", &closeCalls),
            toggle("People react", "Passengers and drivers answer your driving.", &reacts),
            toggle("Flat tire wobble", "A burst tire pulls at the wheel.", &wobble),
            toggle("Damage matters", "A broken engine limps. Fix it at the hood.", &warnings),
            toggle("0 to 60 timer", "Times every start from a stop.", &timer),
            action("Best time", "Your fastest 0 to 60.", showBest),
            action("Convertible roof", "Fold the roof down or put it up.", roof),
        };
    }
    return p;
}
}
const Mod drivingMod = {"GTA 6 driving", "Heavier cars, signals, seat belts and near misses.", In::Six, page, tick, stop};
