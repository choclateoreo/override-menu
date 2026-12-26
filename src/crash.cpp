// Realistic crashes: feels how hard and where your car was hit, then wrecks that spot on both cars.
// While you drive it only compares speeds. A crash's dents are spread over the next frames so nothing stutters.
#include "features.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <deque>

static bool crashes;
static int strength;
static constexpr float FORCE[] = {1.0f, 1.6f, 2.5f};
struct Dent { int car; Vec3 at; float damage, radius; };
static std::deque<Dent> dents;

static float size(Vec3 v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }
static Vec3 less(Vec3 a, Vec3 b) { return vec(a.x - b.x, a.y - b.y, a.z - b.z); }

// The vehicle's middle and half its size, in its own directions: x right, y forward, z up.
static void box(int car, Vec3 &mid, Vec3 &half) {
    Vec3 low, high;
    g::GET_MODEL_DIMENSIONS(g::GET_ENTITY_MODEL(car), &low, &high);
    mid = vec((low.x + high.x) / 2, (low.y + high.y) / 2, (low.z + high.z) / 2);
    half = vec(std::max(0.4f, (high.x - low.x) / 2), std::max(0.4f, (high.y - low.y) / 2), std::max(0.3f, (high.z - low.z) / 2));
}
static void smash(int car, std::initializer_list<int> windows) { for (int w : windows) g::SMASH_VEHICLE_WINDOW(car, w); }
static void ripOff(int car, int door) { g::SET_VEHICLE_DOOR_BROKEN(car, door, false); }

// hit: speed lost in the crash, in metres per second, times the chosen strength.
static void wreck(int car, Vec3 world, float hit, bool mine) {
    Vec3 mid, half;
    box(car, mid, half);
    const Vec3 spot = less(g::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(car, world.x, world.y, world.z), mid);
    const float x = std::clamp(spot.x / half.x, -1.0f, 1.0f), y = std::clamp(spot.y / half.y, -1.0f, 1.0f);   // -1 to 1 across the car
    const bool lengthwise = std::abs(y) >= std::abs(x);
    const int count = std::min(6, 1 + static_cast<int>(hit / 7));
    for (int i = 0; i < count && dents.size() < 24; ++i) {
        const float slide = (dice(141) - 70) / 100.0f * (i ? 1 : 0);          // the first dent is right on the spot
        const float dx = lengthwise ? std::clamp(x + slide, -1.0f, 1.0f) : x, dy = lengthwise ? y : std::clamp(y + slide * 0.6f, -1.0f, 1.0f);
        dents.push_back({car, vec(mid.x + dx * half.x, mid.y + dy * half.y, mid.z + half.z * (dice(80) - 40) / 100.0f),
                         std::min(700.0f, 80 + hit * 14), std::min(900.0f, 80 + hit * 20)});
    }
    const bool front = lengthwise && y > 0, left = x < 0;
    if (front) {
        if (hit > 9) smash(car, {6});                                         // windshield
        if (hit > 13) ripOff(car, 4);                                         // hood
        if (hit > 24) { ripOff(car, left ? 0 : 1); smash(car, {0, 1}); }
    } else if (lengthwise) {
        if (hit > 9) smash(car, {7});
        if (hit > 13) ripOff(car, 5);                                         // trunk
    } else {
        if (hit > 7) smash(car, {left ? 0 : 1, left ? 2 : 3});
        if (hit > 13) ripOff(car, left ? 0 : 1);
        if (hit > 18) ripOff(car, left ? 2 : 3);
    }
    if (hit > 15) g::SET_VEHICLE_TYRE_BURST(car, (y > 0 ? 0 : 4) + (left ? 0 : 1), hit > 22, 1000.0f);   // the closest wheel
    if (mine && hit > 10 && std::abs(x) > 0.3f) g::SET_VEHICLE_STEER_BIAS(car, std::min(0.3f, hit * 0.008f) * (left ? 1 : -1));   // pulls to the bent side
    if (front) {
        // Never below 60: under zero the engine burns and the car blows up.
        g::SET_VEHICLE_ENGINE_HEALTH(car, std::max(60.0f, g::GET_VEHICLE_ENGINE_HEALTH(car) - hit * 20));
        if (hit > 18) g::SET_VEHICLE_ENGINE_ON(car, false, true, false);
        if (hit > 34 && !g::GET_MISSION_FLAG()) g::SET_VEHICLE_UNDRIVEABLE(car, true);
    }
}
static void throwOut(int car, Vec3 speed) {
    Vec3 mid, half;
    box(car, mid, half);
    const Vec3 at = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car, 0, half.y * 0.3f, mid.z + half.z + 0.6f);   // over the hood, clear of the wall
    g::CLEAR_PED_TASKS_IMMEDIATELY(me());
    g::SET_ENTITY_COORDS_NO_OFFSET(me(), at.x, at.y, at.z, false, false, false);
    g::SET_PED_TO_RAGDOLL(me(), 3500, 5000, 0, false, false, false);
    g::SET_ENTITY_VELOCITY(me(), speed.x * 0.55f, speed.y * 0.55f, std::max(0.0f, speed.z) + 3.5f);
}
void straighten(int car) { g::SET_VEHICLE_STEER_BIAS(car, 0); g::SET_VEHICLE_UNDRIVEABLE(car, false); }

void crashTick() {
    if (!dents.empty()) {
        const Dent d = dents.front();
        dents.pop_front();
        if (g::DOES_ENTITY_EXIST(d.car)) g::SET_VEHICLE_DAMAGE(d.car, d.at.x, d.at.y, d.at.z, d.damage, d.radius, true);
    }
    static int last = 0;
    static Vec3 before, start, was;                                                // speed one frame ago, and just before the crash
    static unsigned long long began = 0, rest = 0;
    static bool touched = false;
    const int car = crashes || peopleAreReal() ? myCar() : 0;
    if (!car) { last = 0; return; }
    const Vec3 speed = g::GET_ENTITY_VELOCITY(car);
    const Vec3 at = g::GET_ENTITY_COORDS(car, false);
    const bool jumped = size(less(at, was)) > 6 + size(before) * 0.2f;         // teleported, which isn't a crash
    was = at;
    if (car != last || jumped || carIsFlying()) { last = car; before = speed; began = 0; return; }
    const auto now = nowMs();
    const bool touching = g::HAS_ENTITY_COLLIDED_WITH_ANYTHING(car);
    if (!began && now >= rest && size(less(speed, before)) > 1.8f) { began = now; start = before; touched = false; }
    before = speed;
    if (!began) return;
    touched |= touching;
    if (now - began < 90) return;                                             // a crash takes a few frames, so wait for all of it
    began = 0; rest = now + 200;
    const Vec3 push = less(speed, start);
    const float lost = size(push);
    if (lost < 4 || !(touched || size(start) - size(speed) > 3)) return;      // under 15 km/h is only a bump; the rest is our own boost
    Vec3 mid, half;
    box(car, mid, half);
    // The push came from the side we hit, so go the other way until we reach the car's edge.
    Vec3 way = g::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(car, at.x - push.x / lost, at.y - push.y / lost, at.z - push.z / lost);
    const bool ours = crashes && !carIsProtected() && !chaosProtects() && g::IS_THIS_MODEL_A_CAR(g::GET_ENTITY_MODEL(car));
    const float hit = lost * FORCE[strength];
    if (std::abs(way.z) > 0.75f) {                                            // a hard landing
        if (ours && hit > 14) for (int wheel : {0, 1, 4, 5}) if (dice(2)) g::SET_VEHICLE_TYRE_BURST(car, wheel, hit > 24, 1000.0f);
        return;
    }
    const float reach = 1 / std::max({std::abs(way.x) / half.x, std::abs(way.y) / half.y, 0.01f});
    way = vec(mid.x + way.x * reach, mid.y + way.y * reach, mid.z);
    const bool front = way.y - mid.y > half.y * 0.9f;
    const Vec3 world = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car, way.x, way.y, way.z);
    if (ours) { wreck(car, world, hit, true); g::SHAKE_GAMEPLAY_CAM("SMALL_EXPLOSION_SHAKE", std::min(0.35f, hit * 0.01f)); }
    int others = 0;
    for (int other : nearbyCars(12)) {
        Vec3 m, h;
        box(other, m, h);
        const Vec3 in = less(g::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(other, world.x, world.y, world.z), m);
        if (std::abs(in.x) > h.x + 0.9f || std::abs(in.y) > h.y + 0.9f || std::abs(in.z) > h.z + 1.5f) continue;
        if (crashes && !chaosProtects() && g::IS_THIS_MODEL_A_CAR(g::GET_ENTITY_MODEL(other))) wreck(other, world, hit * 0.8f, false);
        driverCrashed(other);
        if (++others == 2) break;
    }
    if (ours && front && hit > 25 && !g::GET_MISSION_FLAG()) throwOut(car, start);
}
void crashItems(Page &cars) {
    remember("RealCrashes", &crashes); rememberNumber("CrashStrength", &strength, 3);
    const Item rows[] = {
        toggle("Realistic crashes", "Deep dents, parts rip off, and you can fly out.", &crashes, [] { if (crashes) dropProtection(); }),
        choice("Crash strength", "How badly cars get wrecked.", &strength, {"Realistic", "Heavy", "Extreme"}, settingsSave)};
    cars.items.insert(cars.items.begin() + 4, std::begin(rows), std::end(rows));
}
