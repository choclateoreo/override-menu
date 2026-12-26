// Superpowers: one active power at a time, plus Hulk mode, Speedster and Safe landings. All of them run on an energy bar.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>

namespace {                                    // several of these files use the same names
enum { NONE, LASER, TELE, PUSH, SHOCK, FREEZE, BOLT, LEAP, HEAL, MIND };
static int power, was, held_, mind, slam; static unsigned mindTeam;
static bool hulk, speed, safe, endless;
static float energy = 1;
static int proofed, toughened, quick; static bool slowed, falling, punched, clicked;
static unsigned long long nextLook, nextHit, slamAt, leapUntil, ringUntil, nextOrder;
static std::vector<int> peds, cars, burning;
static std::vector<std::pair<int, Vec3>> frozen;        // and how fast it was going
static Stuff stuff;

static Vec3 add(Vec3 a, Vec3 d, float k) { return vec(a.x + d.x * k, a.y + d.y * k, a.z + d.z * k); }
static Vec3 at(int e) { return g::GET_ENTITY_COORDS(e, false); }
static bool person(int e) { return g::IS_ENTITY_A_PED(e); }
static void fling(int e, float x, float y, float z) {
    if (!g::DOES_ENTITY_EXIST(e)) return;
    if (person(e)) g::SET_PED_TO_RAGDOLL(e, 2000, 2000, 0, false, false, false);
    g::SET_ENTITY_VELOCITY(e, x, y, z);
}
static void marker(int type, Vec3 p, float size, int alpha = 200) {
    g::DRAW_MARKER(type, p.x, p.y, p.z, 0, 0, 0, 0, 0, 0, size, size, size, PINK.r, PINK.g, PINK.b, alpha, false, false, 2, false, nullptr, nullptr, false);
}
static void beam(Vec3 from, Vec3 to, int dots, float jag) {
    for (int i = 1; i <= dots; ++i) {
        const float k = static_cast<float>(i) / dots, j = i < dots ? jag : 0;
        marker(28, vec(from.x + (to.x - from.x) * k + j * (dice(3) - 1), from.y + (to.y - from.y) * k + j * (dice(3) - 1), from.z + (to.z - from.z) * k + j * (dice(3) - 1)), 0.07f);
    }
}
static void look() {                                    // who is around, at most 4 times a second
    if (nowMs() < nextLook) return;
    nextLook = nowMs() + 250;
    peds = closestPeds(50); cars = closestCars(50);
}
// Everyone and every car within range and inside the cone you're looking down. cone -1: all around.
static std::vector<int> around(float range, float cone) {
    look();
    std::vector<int> out;
    const Vec3 mine = myPlace(), dir = lookDirection();
    for (const auto *list : {&peds, &cars})
        for (int e : *list) {
            if (e == mind || !g::DOES_ENTITY_EXIST(e)) continue;
            const Vec3 p = at(e); const float d = apart(mine, p);
            if (d > range || (cone > -1 && (d < 0.5f || ((p.x - mine.x) * dir.x + (p.y - mine.y) * dir.y + (p.z - mine.z) * dir.z) / d < cone))) continue;
            out.push_back(e);
        }
    return out;
}
static int lookedAt(float range) {                      // the nearest one you're looking right at
    int best = 0; float near = range;
    const Vec3 mine = myPlace();
    for (int e : around(range, 0.95f)) if (const float d = apart(mine, at(e)); d < near) { near = d; best = e; }
    return best;
}

static void drop() { held_ = 0; }
static void thaw() {
    for (const auto &[e, v] : frozen)
        if (g::DOES_ENTITY_EXIST(e)) { g::FREEZE_ENTITY_POSITION(e, false); g::SET_ENTITY_VELOCITY(e, v.x, v.y, v.z); }
    frozen.clear();
}
static void release() {                                 // the mind you're holding
    if (mind && g::DOES_ENTITY_EXIST(mind)) {
        g::SET_PED_RELATIONSHIP_GROUP_HASH(mind, mindTeam);
        g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(mind, false);
        g::CLEAR_PED_TASKS(mind);
    }
    mind = 0; stuff.clear();
}
static void endPower() {
    drop(); thaw(); release();
    for (int e : burning) if (g::DOES_ENTITY_EXIST(e)) g::STOP_ENTITY_FIRE(e);
    burning.clear();
    slam = 0; ringUntil = 0; clicked = false;
}
static void proof(int ped) {                            // no damage from hitting the ground
    if (!ped && !proofed) return;                        // on: set every frame, the Shield bubble clears proofs when it ends
    if (proofed && proofed != ped && g::DOES_ENTITY_EXIST(proofed)) g::SET_ENTITY_PROOFS(proofed, false, false, false, false, false, false, false, false);
    proofed = ped;
    if (ped) g::SET_ENTITY_PROOFS(ped, false, false, false, true, false, false, false, false);
}
static void tough(bool on) {
    if (on == (toughened != 0)) return;
    toughened = on;
    g::SET_PLAYER_WEAPON_DEFENSE_MODIFIER(g::PLAYER_ID(), on ? 0.3f : 1.0f);
    g::SET_PLAYER_MELEE_WEAPON_DEFENSE_MODIFIER(g::PLAYER_ID(), on ? 0.3f : 1.0f);
}
static void sprint(int ped) {                           // 0: back to normal
    if (quick && quick != ped && g::DOES_ENTITY_EXIST(quick)) g::SET_PED_MOVE_RATE_OVERRIDE(quick, 1.0f);
    quick = ped;
    if (ped) g::SET_PED_MOVE_RATE_OVERRIDE(ped, 3.0f);
    if (slowed != (ped != 0)) { slowed = ped != 0; modTime = slowed; if (slowed) g::SET_TIME_SCALE(0.45f); else applySlowMotion(); }
}
static void stop() {
    endPower(); proof(0); tough(false); sprint(0);
    energy = 1; leapUntil = 0; falling = punched = false; was = NONE;
}

static bool spend(float amount) {
    if (endless) return true;
    if (energy < amount) return false;
    energy -= amount; return true;
}
static void quake(float range, float force) {
    const Vec3 mine = myPlace();
    for (int e : around(range, -1)) {
        const Vec3 p = at(e); const float d = std::max(1.0f, apart(mine, p));
        fling(e, (p.x - mine.x) / d * force, (p.y - mine.y) / d * force, force * 0.6f);
    }
    g::SHAKE_GAMEPLAY_CAM("LARGE_EXPLOSION_SHAKE", 0.4f);
}
static void shoot(int ped, float dt) {                  // aim and attack with empty hands
    const bool aiming = held(25);
    if (aiming) block({24, 140, 141, 142, 257});        // no punching while a power is aimed
    const bool fire = aiming && held(24), first = fire && !clicked;
    clicked = fire;
    const Vec3 dir = lookDirection(), mine = myPlace();
    if (power == PUSH) {
        if (first && spend(0.3f)) {
            for (int e : around(18, 0.6f)) fling(e, dir.x * 25, dir.y * 25, dir.z * 25 + 7);
            ringUntil = nowMs() + 300;
        }
        if (nowMs() < ringUntil) { const float k = 1 - static_cast<float>(ringUntil - nowMs()) / 300; marker(28, add(mine, dir, 2 + 10 * k), 0.5f + 3 * k, 60); }
        return;
    }
    if (!aiming) return;
    if (power == HEAL) {
        if (!fire || !spend(0.2f * dt)) return;
        marker(25, vec(mine.x, mine.y, mine.z - 0.9f), 6);
        if (nowMs() < nextHit) return;
        nextHit = nowMs() + 500;
        auto hurt = around(8, -1); hurt.push_back(ped);
        for (int e : hurt) if (g::DOES_ENTITY_EXIST(e) && person(e)) g::SET_ENTITY_HEALTH(e, std::min(g::GET_ENTITY_MAX_HEALTH(e), g::GET_ENTITY_HEALTH(e) + 15), 0, 0);
        return;
    }
    const int t = lookedAt(40);
    if (!fire) { if (t) { const Vec3 p = at(t); marker(0, vec(p.x, p.y, p.z + 1.3f), 0.25f); } return; }
    if (!spend((power == LASER ? 0.18f : 0.22f) * dt)) return;
    const Vec3 end = t ? at(t) : add(mine, dir, 30);
    if (power == LASER) beam(g::GET_PED_BONE_COORDS(ped, 31086, 0, 0, 0), end, 14, 0);
    else for (int bone : {18905, 57005}) beam(g::GET_PED_BONE_COORDS(ped, bone, 0, 0, 0), end, 8, 0.2f);
    g::DRAW_LIGHT_WITH_RANGE(end.x, end.y, end.z, PINK.r, PINK.g, PINK.b, 5, 3);
    if (nowMs() < nextHit) return;
    nextHit = nowMs() + 250;
    if (power == LASER) {
        if (!t) return;
        if (person(t)) g::APPLY_DAMAGE_TO_PED(t, 20, true, 0, 0);
        else g::SET_VEHICLE_ENGINE_HEALTH(t, g::GET_VEHICLE_ENGINE_HEALTH(t) - 80);
        g::SET_ENTITY_VELOCITY(t, dir.x * 6, dir.y * 6, 1);
        if (burning.size() < 16 && std::find(burning.begin(), burning.end(), t) == burning.end()) { g::START_ENTITY_FIRE(t); burning.push_back(t); }
    } else {
        int hit = 0;
        for (int e : around(20, 0.9f)) {
            if (person(e)) { g::SET_PED_TO_RAGDOLL(e, 2000, 2000, 0, false, false, false); g::APPLY_DAMAGE_TO_PED(e, 8, true, 0, 0); }
            else g::SET_VEHICLE_ENGINE_ON(e, false, true, false);
            if (e != t) beam(end, at(e), 5, 0.2f);
            if (++hit == 3) break;
        }
    }
}
static void telekinesis(float dt) {
    if (held_ && (!g::DOES_ENTITY_EXIST(held_) || !spend(0.06f * dt))) drop();
    if (!held_) {
        const int t = lookedAt(30);
        if (!t) return;
        const Vec3 p = at(t);
        marker(0, vec(p.x, p.y, p.z + 1.5f), 0.3f);
        if (energy > 0.1f && ask(Key::E, "Pick up")) held_ = t;
        return;
    }
    const Vec3 dir = lookDirection(), goal = add(add(myPlace(), dir, 6), vec(0, 0, 1), 1.5f), p = at(held_);
    marker(28, p, 0.4f, 90);
    if (person(held_) && nowMs() >= nextHit) { nextHit = nowMs() + 500; g::SET_PED_TO_RAGDOLL(held_, 1500, 1500, 0, false, false, false); }
    g::SET_ENTITY_VELOCITY(held_, (goal.x - p.x) * 5, (goal.y - p.y) * 5, (goal.z - p.z) * 5);
    if (ask(Key::E, "Throw")) { fling(held_, dir.x * 50, dir.y * 50, dir.z * 50 + 8); drop(); }
    else if (ask(Key::G, "Put down")) { g::SET_ENTITY_VELOCITY(held_, 0, 0, 0); drop(); }
}
static void freezeTime(float dt) {
    if (frozen.empty()) {
        if (energy > 0.1f && ask(Key::T, "Freeze time")) {
            nextLook = 0; look();
            for (const auto *list : {&peds, &cars})
                for (int e : *list) if (g::DOES_ENTITY_EXIST(e)) { frozen.push_back({e, g::GET_ENTITY_VELOCITY(e)}); g::FREEZE_ENTITY_POSITION(e, true); }
        }
        return;
    }
    hudLine("Time is frozen", PINK);
    if (ask(Key::T, "Let time go") || !spend(0.07f * dt)) return thaw();
    if (nowMs() < nextLook) return;
    look();                                             // catch whoever walked into range
    for (const auto *list : {&peds, &cars})
        for (int e : *list) {
            if (frozen.size() >= 64 || !g::DOES_ENTITY_EXIST(e) || std::any_of(frozen.begin(), frozen.end(), [e](const auto &f) { return f.first == e; })) continue;
            frozen.push_back({e, g::GET_ENTITY_VELOCITY(e)}); g::FREEZE_ENTITY_POSITION(e, true);
        }
}
static void shockwave(int ped) {
    if (!slam) {
        if (ask(Key::T, "Shockwave") && spend(0.4f)) { slam = 1; slamAt = nowMs(); g::SET_ENTITY_VELOCITY(ped, 0, 0, 22); }
        return;
    }
    if (slam == 1 && nowMs() - slamAt > 800) { slam = 2; g::SET_ENTITY_VELOCITY(ped, 0, 0, -35); }
    else if (slam == 2 && (nowMs() - slamAt > 4000 || (nowMs() - slamAt > 1000 && !g::IS_ENTITY_IN_AIR(ped)))) {
        slam = 0; leapUntil = nowMs() + 1500; quake(16, 18);
        const Vec3 mine = myPlace(); marker(25, vec(mine.x, mine.y, mine.z - 0.9f), 14);
    }
}
static void mindControl(float dt) {
    if (mind && (!alive(mind) || distanceTo(mind) > 80 || !spend(0.03f * dt))) release();
    if (!mind) {
        const int t = lookedAt(25);
        if (!t || !person(t) || energy < 0.2f) return;
        const Vec3 p = at(t);
        marker(0, vec(p.x, p.y, p.z + 1.3f), 0.25f);
        if (!ask(Key::E, "Take control")) return;
        mind = t; mindTeam = g::GET_PED_RELATIONSHIP_GROUP_HASH(t); nextOrder = 0;
        g::SET_PED_RELATIONSHIP_GROUP_HASH(t, g::GET_PED_RELATIONSHIP_GROUP_HASH(me()));
        g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(t, true);
        stuff.blipOn(t, 1, 3, "Friend");
        toast("They fight for you now.");
        return;
    }
    if (ask(Key::G, "Let them go")) return release();
    if (nowMs() < nextOrder) return;
    nextOrder = nowMs() + 2000;
    look();
    int foe = 0;
    for (int e : peds) {
        if (e == mind || !alive(e)) continue;
        if (g::IS_PED_IN_COMBAT(e, me())) { foe = e; break; }      // whoever is after you comes first
        if (!foe) foe = e;
    }
    if (foe && !g::IS_PED_IN_COMBAT(mind, foe)) g::TASK_COMBAT_PED(mind, foe, 0, 16);
}

static void tick() {
    if (!power && !was && !hulk && !speed && !safe && !proofed && !toughened && !quick) return;
    if (power != was) { endPower(); was = power; }
    const int ped = me();
    const bool foot = !myCar();
    const float dt = g::GET_FRAME_TIME();
    energy = endless ? 1 : std::min(1.0f, energy + 0.08f * dt);
    tough(hulk);
    const bool unarmed = g::GET_SELECTED_PED_WEAPON(ped) == joaat("weapon_unarmed");
    if (!foot) { drop(); slam = 0; }
    else switch (power) {
        case LASER: case PUSH: case BOLT: case HEAL: if (unarmed) shoot(ped, dt); break;
        case TELE: telekinesis(dt); break;
        case SHOCK: shockwave(ped); break;
        case LEAP:
            if (ask(Key::T, "Leap") && spend(0.25f)) {
                const Vec3 d = lookDirection();
                g::SET_ENTITY_VELOCITY(ped, d.x * 35, d.y * 35, std::max(12.0f, d.z * 35 + 8));
                leapUntil = nowMs() + 6000;
            }
            break;
        case MIND: mindControl(dt); break;
    }
    if (power == FREEZE) freezeTime(dt);                // works from a car too
    proof(safe || hulk || slam || nowMs() < leapUntil ? ped : 0);

    sprint(speed && foot && held(21) && !g::IS_PED_RAGDOLL(ped) && spend(0.1f * dt) ? ped : 0);

    if (hulk && foot) {
        const bool punch = unarmed && !(power && held(25)) && g::IS_PED_PERFORMING_MELEE_ACTION(ped);
        if (punch && !punched) {
            const Vec3 d = lookDirection();
            for (int e : around(4, 0.3f)) fling(e, d.x * 25, d.y * 25, 10);
        }
        punched = punch;
        const bool air = g::IS_PED_FALLING(ped);
        if (falling && !air && !slam) quake(8, 9);
        falling = air;
    }
    if (power || energy < 1) hudBar("Power", energy);
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Superpowers";
        session(&hulk); session(&speed); session(&safe); session(&endless);
        whenOff([] { power = NONE; });
        p.items = {
            choice("Power", "Empty hands: aim and attack. Others show a button.", &power,
                {"None", "Laser eyes", "Telekinesis", "Force push", "Shockwave", "Freeze time", "Lightning hands", "Grapple jump", "Heal aura", "Mind control"}, [] {}),
            toggle("Hulk mode", "Huge punches, hard landings, less damage.", &hulk),
            toggle("Speedster", "Sprint very fast while the world slows down.", &speed),
            toggle("Safe landings", "Falls don't hurt you.", &safe),
            toggle("Endless power", "The power bar never runs out.", &endless),
        };
    }
    return p;
}
}
const Mod powersMod = {"Superpowers", "Laser eyes, telekinesis, freeze time.", In::Player, page, tick, stop};
