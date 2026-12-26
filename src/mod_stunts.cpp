// Stunts and drifting: car fun while you're the one driving.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {                                    // several of these files use the same names
static bool drift, driftScore, stuntScore, pays, nitro, walls, neon, hops, tank, brakes, bouncy, ghost;
static int strength = 1, neonColour, smoke;

struct Run {                                   // everything that only lasts while you drive one car
    Vec3 last{}, ground{}; bool moved = false, air = false;
    float driftPts = 0, chain = 0, calm = 0, tankFill = 0, burn = 0;
    float airTime = 0, flip = 0, roll = 0, wheelie = 0, fall = 0;
    int probe = 0;
    std::vector<int> around, passed;
    unsigned long long look = 0;
};
static Run r;
static int car, painted, oldSmoke[3];
static bool hadSmoke;
static float topSpeed;

static int best(const char *key) { return std::atoi(settingRead(key).c_str()); }
static bool beat(const char *key, int score) { if (score <= best(key)) return false; settingWrite(key, std::to_string(score)); return true; }
static void award(const std::string &what, const char *key, int score, int per) {
    const int cash = pays ? std::min(2000, score / per) : 0;
    std::string t = what + " " + std::to_string(score);
    if (beat(key, score)) t += ", a new best";
    if (cash > 0 && pay(cash)) t += ", paid " + money(cash);
    toast(t + ".");
}
static void bankDrift() {
    if (r.driftPts >= 100 && driftScore) award("Drift banked", "ModStuntsDrift", static_cast<int>(r.driftPts), 5);
    r.driftPts = r.chain = r.calm = 0;
}

static void unpaint() {
    if (painted && g::DOES_ENTITY_EXIST(painted)) {
        g::SET_VEHICLE_TYRE_SMOKE_COLOR(painted, oldSmoke[0], oldSmoke[1], oldSmoke[2]);
        if (!hadSmoke) g::TOGGLE_VEHICLE_MOD(painted, 20, false);
    }
    painted = 0;
}
static void paint() {
    static int shown;
    if (painted && (!smoke || painted != car)) unpaint();
    if (!smoke || (painted && shown == smoke)) return;
    if (!painted) {
        g::SET_VEHICLE_MOD_KIT(car, 0);
        hadSmoke = g::IS_TOGGLE_MOD_ON(car, 20);
        g::GET_VEHICLE_TYRE_SMOKE_COLOR(car, &oldSmoke[0], &oldSmoke[1], &oldSmoke[2]);
        painted = car;
    }
    const Tint c = smoke == 1 ? PINK : WHITE;
    g::TOGGLE_VEHICLE_MOD(car, 20, true);
    g::SET_VEHICLE_TYRE_SMOKE_COLOR(car, c.r, c.g, c.b);
    shown = smoke;
}

static void flamesOff() {
    if (r.burn > 0 && g::DOES_ENTITY_EXIST(car)) { g::SET_NITROUS_IS_ACTIVE(car, false); g::CLEAR_NITROUS(car); }
    r.burn = 0;
}
static void reset() {
    flamesOff(); unpaint();
    if (topSpeed > 0) beat("ModStuntsSpeed", static_cast<int>(topSpeed));
    topSpeed = 0; car = 0; r = Run{};
}
static void leave() { bankDrift(); reset(); }
static void stop() { reset(); }                // a mission or your death: no payout

static void push(int e, float x, float y, float z, bool local = false) { g::APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS(e, 1, x, y, z, false, local, true, false); }

static void driftTick(float dt, float speed, bool wheels, bool hit) {
    const Vec3 side = g::GET_ENTITY_SPEED_VECTOR(car, true);
    // The game's grip pulls your path to where the nose points. Holding on to some of the old path is the slide.
    if (drift && wheels && !hit && r.moved && speed > 8 && side.y > 0) {
        static constexpr float LAG[] = {0.2f, 0.4f, 0.7f};
        const Vec3 v = g::GET_ENTITY_VELOCITY(car);
        const float k = std::exp(-dt / LAG[strength]);
        const float x = v.x + (r.last.x - v.x) * k, y = v.y + (r.last.y - v.y) * k;
        const float len = std::hypot(x, y), keep = len > 0.1f ? std::hypot(v.x, v.y) / len : 0;
        r.last = vec(x * keep, y * keep, v.z);
        if (keep > 0) g::SET_ENTITY_VELOCITY(car, r.last.x, r.last.y, v.z);
    } else if (drift) r.last = g::GET_ENTITY_VELOCITY(car);
    r.moved = true;

    if (!driftScore && !nitro) return;
    if (hit && r.driftPts > 0) { toast("Crash. Drift score lost."); r.driftPts = r.chain = r.calm = 0; return; }
    const float angle = std::atan2(std::fabs(side.x), side.y) * 57.2958f;
    const int combo = 1 + std::min(4, static_cast<int>(r.chain / 2));
    if (!hit && wheels && speed > 8 && angle > 12 && angle < 100) {
        r.chain += dt; r.calm = 0;
        if (nitro) r.tankFill = std::min(1.0f, r.tankFill + dt * 0.12f);
        if (driftScore) r.driftPts += angle * speed * dt * combo * 0.1f;
    } else if (r.chain > 0 && (r.calm += dt) > 2) bankDrift();
    if (driftScore && r.driftPts >= 1) hudLine("Drift " + std::to_string(static_cast<int>(r.driftPts)) + ", x" + std::to_string(combo), PINK);
}

static void stuntTick(float dt, float speed, bool wheels, bool air, bool hit) {
    if (speed * 2.236936f > topSpeed) topSpeed = speed * 2.236936f;
    if (air) {
        const Vec3 spin = g::GET_ENTITY_ROTATION_VELOCITY(car);
        r.airTime += dt; r.flip += std::fabs(spin.x) * dt; r.roll += std::fabs(spin.y) * dt;
        if (r.airTime > 0.7f) hudLine("Air " + std::to_string(static_cast<int>(r.airTime * 10) / 10) + " s", PINK);
    } else if (r.airTime > 0) {
        // shortcut: a turn counts from 80 percent round, an exact count would need the angle tracked
        const int flips = static_cast<int>(r.flip / 6.283f + 0.2f), rolls = static_cast<int>(r.roll / 6.283f + 0.2f);
        if (r.airTime > 0.7f && speed > 10) {      // a hop on the spot is not a jump
            if (std::fabs(g::GET_ENTITY_ROLL(car)) > 70) toast("Bad landing. No points.");
            else award(flips ? "Flip landed" : rolls ? "Roll landed" : "Jump landed", "ModStuntsStunt", static_cast<int>(r.airTime * 150) + (flips + rolls) * 500, 2);
        }
        r.airTime = r.flip = r.roll = 0;
    }
    if (!air && !wheels && speed > 5 && g::GET_ENTITY_PITCH(car) > 8) {
        if ((r.wheelie += dt) > 1) hudLine("Wheelie " + std::to_string(static_cast<int>(r.wheelie)) + " s", PINK);
    } else {
        if (r.wheelie > 1) award("Wheelie", "ModStuntsStunt", static_cast<int>(r.wheelie * 200), 2);
        r.wheelie = 0;
    }
    if (hit) r.passed = r.around;              // whatever you touched is no near miss
}

static void nearTick(float speed, bool hit) {
    if (speed < 20 || hit || (!stuntScore && !nitro)) return;
    for (int other : r.around) {
        if (!g::DOES_ENTITY_EXIST(other) || std::count(r.passed.begin(), r.passed.end(), other) || distanceTo(other) > 4.5f) continue;
        r.passed.push_back(other);
        if (r.passed.size() > 20) r.passed.erase(r.passed.begin());
        if (nitro) r.tankFill = std::min(1.0f, r.tankFill + 0.15f);
        if (stuntScore) award("Near miss", "ModStuntsStunt", static_cast<int>(speed * 5), 2);
    }
}

static void nitroTick(float dt) {
    if (r.burn > 0) {
        push(car, 0, 0.4f, 0, true);
        r.burn -= dt;
        if (r.burn <= 0) { r.burn = 0; g::SET_NITROUS_IS_ACTIVE(car, false); g::CLEAR_NITROUS(car); }
    } else if (r.tankFill >= 0.25f && ask(Key::R, "Nitro")) {
        r.tankFill = std::max(0.0f, r.tankFill - 0.34f); r.burn = 2;
        g::FULLY_CHARGE_NITROUS(car); g::SET_NITROUS_IS_VISIBLE(car, true); g::SET_NITROUS_IS_ACTIVE(car, true);
    }
    hudBar("Nitro", r.tankFill);
}

static void wallTick(float dt, float speed) {
    if (r.probe) {
        int hit = 0, what = 0; Vec3 at{}, normal{};
        const int state = g::GET_SHAPE_TEST_RESULT(r.probe, &hit, &at, &normal, &what);
        if (state != 1) { r.probe = 0; r.ground = state == 2 && hit ? normal : vec(0, 0, 0); }
    }
    if (!r.probe) {
        const Vec3 a = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car, 0, 0, 0.3f), b = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car, 0, 1.5f, -2.5f);
        r.probe = g::START_SHAPE_TEST_LOS_PROBE(a.x, a.y, a.z, b.x, b.y, b.z, 17, car, 4);
    }
    // Pull into whatever is under the wheels and cancel the ordinary fall. On flat road this is just downforce.
    const Vec3 n = r.ground;
    if (speed > 3 && (n.x || n.y || n.z)) push(car, -n.x * 15 * dt, -n.y * 15 * dt, (9.8f - n.z * 15) * dt);
}

static void neonLights() {
    const Vec3 at = g::GET_ENTITY_COORDS(car, false);
    Tint c = neonColour == 1 ? WHITE : PINK;
    if (neonColour == 2) {
        const float t = 0.5f + 0.5f * std::sin(static_cast<float>(nowMs() % 6000) * 0.001047f);
        c = {PINK.r + static_cast<int>((WHITE.r - PINK.r) * t), PINK.g + static_cast<int>((WHITE.g - PINK.g) * t), PINK.b + static_cast<int>((WHITE.b - PINK.b) * t)};
    }
    g::DRAW_LIGHT_WITH_RANGE(at.x, at.y, at.z - 0.45f, c.r, c.g, c.b, 3.5f, 4.0f);
}

static void tick() {
    const bool any = drift || driftScore || stuntScore || nitro || walls || neon || hops || tank || brakes || bouncy || ghost || smoke;
    if (!any && !car) return;
    int now = any ? myCar() : 0;
    if (now && g::GET_PED_IN_VEHICLE_SEAT(now, -1, false) != me()) now = 0;
    if (now != car) { if (car) leave(); car = now; }
    if (!car) return;

    const float dt = std::min(0.05f, g::GET_FRAME_TIME()), speed = g::GET_ENTITY_SPEED(car);
    const bool wheels = g::IS_VEHICLE_ON_ALL_WHEELS(car), air = g::IS_ENTITY_IN_AIR(car), hit = g::HAS_ENTITY_COLLIDED_WITH_ANYTHING(car);
    const bool free = !carIsFlying();

    if ((ghost || tank || stuntScore || nitro) && nowMs() >= r.look) {
        r.look = nowMs() + 250;
        r.around = nearbyCars(tank && !ghost ? 12.0f : 30.0f);
        if (r.around.size() > 10) r.around.resize(10);
        if (tank && !ghost && speed > 4) {
            const Vec3 mine = g::GET_ENTITY_COORDS(car, false);
            for (int other : r.around) {
                const Vec3 at = g::GET_ENTITY_COORDS(other, false);
                const float x = at.x - mine.x, y = at.y - mine.y, d = std::hypot(x, y);
                if (d > 0.1f && d < 7) push(other, x / d * 12, y / d * 12, 4);
            }
        }
    }
    if (ghost)
        for (int other : r.around)
            if (g::DOES_ENTITY_EXIST(other)) { g::SET_ENTITY_NO_COLLISION_ENTITY(car, other, true); g::SET_ENTITY_NO_COLLISION_ENTITY(other, car, true); }

    if (drift || driftScore || nitro) driftTick(dt, speed, wheels, hit);
    if (stuntScore) stuntTick(dt, speed, wheels, air, hit);
    nearTick(speed, hit);
    if (nitro) nitroTick(dt); else flamesOff();
    if (walls && free) wallTick(dt, speed);
    if (neon) neonLights();
    paint();
    if (tank && free && !air) push(car, 0, 0, -6 * dt);
    if (brakes && free && wheels && held(72)) {
        const float ahead = g::GET_ENTITY_SPEED_VECTOR(car, true).y;
        if (ahead > 2) g::SET_VEHICLE_FORWARD_SPEED(car, std::max(0.0f, ahead - 35 * dt));
    }
    if (bouncy && free) {
        if (air) r.fall = g::GET_ENTITY_VELOCITY(car).z;
        else if (r.air && r.fall < -3) { const Vec3 v = g::GET_ENTITY_VELOCITY(car); g::SET_ENTITY_VELOCITY(car, v.x, v.y, std::min(12.0f, -r.fall * 0.65f)); r.fall = 0; }
        r.air = air;
    }
    if (hops && free && wheels && speed < 8 && ask(Key::T, "Hop")) push(car, 0, 0, 4.5f);
}

static void showBest() {
    toast("Best drift " + std::to_string(best("ModStuntsDrift")) + ", stunt " + std::to_string(best("ModStuntsStunt")) + ", speed " + std::to_string(best("ModStuntsSpeed")) + " mph.");
}
static Page &scores() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Stunts and drifting / Scores";
        remember("ModStuntsDriftScore", &driftScore); remember("ModStuntsStuntScore", &stuntScore); remember("ModStuntsPay", &pays);
        p.items = {
            toggle("Drift score", "Angle and speed add up. A crash loses it.", &driftScore),
            toggle("Stunt score", "Air, flips, rolls, near misses and wheelies.", &stuntScore),
            toggle("Stunts pay", "Scores also earn you money.", &pays),
            action("Best scores", "Your best drift, stunt and top speed.", showBest),
            action("Clear best scores", "Start the records again.", [] {
                for (const char *k : {"ModStuntsDrift", "ModStuntsStunt", "ModStuntsSpeed"}) settingWrite(k, "0");
                toast("Best scores cleared.");
            }),
        };
    }
    return p;
}
static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Stunts and drifting";
        session(&drift); session(&walls); session(&tank); session(&brakes); session(&bouncy); session(&ghost); session(&hops); session(&nitro);
        rememberNumber("ModStuntsStrength", &strength, 3); remember("ModStuntsNeon", &neon); rememberNumber("ModStuntsNeonColour", &neonColour, 3);
        rememberNumber("ModStuntsSmoke", &smoke, 3); whenOff([] { smoke = 0; });
        p.items = {
            toggle("Drift mode", "Your car slides through corners.", &drift),
            choice("Drift strength", "How long the slide lasts.", &strength, {"Gentle", "Medium", "Wild"}, [] {}),
            link("Scores", "Drift and stunt scores, and your bests.", &scores()),
            toggle("Nitro", "Drift and near misses fill the tank.", &nitro),
            toggle("Drive on walls", "Your car sticks to what's under it.", &walls),
            toggle("Neon lights", "A glow under your car.", &neon),
            choice("Neon color", "The color of the glow.", &neonColour, {"Pink", "White", "Fade"}, [] {}),
            choice("Tire smoke", "Color your drift smoke.", &smoke, {"Normal", "Pink", "White"}, [] {}),
            toggle("Hydraulic hops", "Make your car hop on the spot.", &hops),
            toggle("Tank car", "Heavy, and shoves other cars aside.", &tank),
            toggle("Super brakes", "Stop in a few metres.", &brakes),
            toggle("Bouncy car", "Bounce when you land.", &bouncy),
            toggle("Ghost traffic", "Drive straight through other cars.", &ghost),
        };
    }
    return p;
}
}
const Mod stuntsMod = {"Stunts and drifting", "Nitro, drift scores, drive on walls.", In::Cars, page, tick, stop};
