// CHAOS: something ridiculous every second or two, then everything goes back to how it was.
#include "features.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <deque>

static const int SECONDS[] = {45, 120, 300};
int chaosLength;
static constexpr size_t MAX_THINGS = 40;
static unsigned long long safeUntil, endsAt, nextAt, moonEnds, slowEnds, dizzyEnds, starsEnd, nameEnds;
static int wantedBefore, last = -1;
static std::string eventName;
static std::deque<int> things;                 // everything CHAOS spawned, oldest first
static const char *CARS_[] = {"bus", "taxi", "ambulance", "faggio", "tractor", "monster", "caddy"};
static const char *ANIMALS[] = {"a_c_cow", "a_c_pig", "a_c_deer", "a_c_chimp"};
static const char *CLOWN = "s_m_y_clown_01", *TANK = "rhino";

int chaosLeft() { const auto now = nowMs(); return endsAt > now ? static_cast<int>((endsAt - now + 999) / 1000) : 0; }

bool chaosProtects() { return endsAt || nowMs() < safeUntil; }

template <class F> static void eachModel(F f) {
    for (auto m : CARS_) f(joaat(m));
    for (auto m : ANIMALS) f(joaat(m));
    f(joaat(CLOWN)); f(joaat(TANK));
}
static void remove(int thing) { if (g::DOES_ENTITY_EXIST(thing)) g::DELETE_ENTITY(&thing); }
static int keep(int thing) {
    if (!thing) return 0;
    things.push_back(thing);
    if (things.size() > MAX_THINGS) {
        const int old = things.front();
        things.pop_front();
        if (old == myCar()) things.push_back(old); else remove(old);
    }
    return thing;
}
static Vec3 around(float nearest, float farthest, float height) {
    const float angle = dice(360) * 0.01745f, far_ = nearest + dice(100) / 100.0f * (farthest - nearest);
    Vec3 v = g::GET_ENTITY_COORDS(me(), false);
    v.x += std::cos(angle) * far_; v.y += std::sin(angle) * far_; v.z += height;
    return v;
}
static int dropCar(const char *model, float height) {
    const unsigned hash = joaat(model);
    if (!g::HAS_MODEL_LOADED(hash)) return 0;
    const Vec3 v = around(6, 28, height);
    return keep(g::CREATE_VEHICLE(hash, v.x, v.y, v.z, static_cast<float>(dice(360)), false, false, false));
}
static int dropPed(const char *model, int type, float height) {
    const unsigned hash = joaat(model);
    if (!g::HAS_MODEL_LOADED(hash)) return 0;
    const Vec3 v = around(3, 14, height);
    return keep(g::CREATE_PED(type, hash, v.x, v.y, v.z, static_cast<float>(dice(360)), false, false));
}
static void push(int entity, float up) { g::SET_ENTITY_VELOCITY(entity, dice(20) - 10.0f, dice(20) - 10.0f, up); }

static const struct Event { const char *name; void (*run)(); } EVENTS[] = {
    {"It's raining cars", [] { for (int i = 0; i < 6; ++i) dropCar(CARS_[dice(std::size(CARS_))], 25.0f + i * 6); }},
    {"It's raining cows", [] { for (int i = 0; i < 6; ++i) if (int p = dropPed(ANIMALS[dice(std::size(ANIMALS))], 28, 14.0f + i * 2)) g::SET_PED_TO_RAGDOLL(p, 4000, 4000, 0, false, false, false); }},
    {"Free tank", [] { dropCar(TANK, 12); }},
    {"Clown attack", [] { for (int i = 0; i < 4; ++i) if (int p = dropPed(CLOWN, 26, 1)) {
        g::GIVE_WEAPON_TO_PED(p, joaat("weapon_bat"), 1, false, true); g::SET_PED_COMBAT_ATTRIBUTES(p, 46, true); g::TASK_COMBAT_PED(p, me(), 0, 16); } }},
    {"Cars go up", [] { for (int c : nearbyCars(70)) push(c, 18.0f + dice(15)); }},
    {"You go up", [] { const int c = myCar(); if (!c) g::SET_PED_TO_RAGDOLL(me(), 2500, 2500, 0, false, false, false); push(c ? c : me(), 26); }},
    {"Everyone speeds", [] { for (int c : nearbyCars(90)) g::SET_VEHICLE_FORWARD_SPEED(c, 45); }},
    {"Kaboom", [] { for (int i = 0; i < 5; ++i) { const Vec3 v = around(14, 32, 0); g::ADD_EXPLOSION(v.x, v.y, v.z, 4, 1, true, false, 0.6f, false); } }},
    {"Paint job", [] { auto cars = nearbyCars(90); if (myCar()) cars.push_back(myCar()); for (int c : cars) g::SET_VEHICLE_CUSTOM_PRIMARY_COLOUR(c, dice(256), dice(256), dice(256)); }},
    {"Everybody trips", [] { for (int p : nearbyPeds(60)) g::SET_PED_TO_RAGDOLL(p, 4000, 4000, 0, false, false, false); }},
    {"Street fight", [] { brawl(9000); }},
    {"Alarm!", [] { for (int c : nearbyCars(70)) g::START_VEHICLE_ALARM(c); }},
    {"Cars on fire", [] { int n = 0; for (int c : nearbyCars(50)) if (n++ < 4) g::EXPLODE_VEHICLE(c, true, false); }},
    {"Moon gravity", [] { chaosMoon = true; moonEnds = nowMs() + 6000; applyGravity(); for (int c : nearbyCars(70)) push(c, 5); }},
    {"Slow motion", [] { chaosSlow = true; slowEnds = nowMs() + 3000; applySlowMotion(); }},
    {"Weird weather", [] { static const char *W[] = {"THUNDER", "BLIZZARD", "FOGGY", "HALLOWEEN", "XMAS", "EXTRASUNNY"}; setWeather(W[dice(std::size(W))]); }},
    {"Dizzy", [] { dizzyEnds = nowMs() + 6000; g::SHAKE_GAMEPLAY_CAM("DRUNK_SHAKE", 2.5f); g::ANIMPOSTFX_PLAY("DrugsMichaelAliensFight", 0, true); }},
    {"Wanted!", [] { starsEnd = nowMs() + 9000; g::SET_PLAYER_WANTED_LEVEL(g::PLAYER_ID(), 1 + dice(5), false); g::SET_PLAYER_WANTED_LEVEL_NOW(g::PLAYER_ID(), false); }},
    {"Surprise gun", [] { static const char *G[] = {"weapon_firework", "weapon_raypistol", "weapon_rpg", "weapon_minigun", "weapon_snowball"}; g::GIVE_WEAPON_TO_PED(me(), joaat(G[dice(std::size(G))]), 100, false, true); }},
    {"Meteors", [] { for (int i = 0; i < 5; ++i) meteor(); }},
    {"Bouncy cars", [] { for (int c : nearbyCars(80)) push(c, 9); }},
    {"Rush hour", [] { for (int i = 0; i < 5; ++i) if (int c = dropCar(CARS_[dice(std::size(CARS_))], 1.5f)) g::SET_VEHICLE_FORWARD_SPEED(c, 40); }},
    {"Everybody flies", [] { for (int p : nearbyPeds(60)) { g::SET_PED_TO_RAGDOLL(p, 5000, 5000, 0, false, false, false); push(p, 22); } }},
    {"Time warp", [] { g::SET_CLOCK_TIME(dice(24), 0, 0); }},
    {"Hands up!", [] { for (int p : nearbyPeds(50)) g::TASK_HANDS_UP(p, 6000, me(), -1, false); }},
    {"Pop the tires", [] { for (int c : nearbyCars(60)) for (int t : {0, 1, 4, 5}) g::SET_VEHICLE_TYRE_BURST(c, t, true, 1000.0f); }},
};

static void endMoon() { moonEnds = 0; chaosMoon = false; applyGravity(); }
static void endSlow() { slowEnds = 0; chaosSlow = false; applySlowMotion(); }
static void endDizzy() { dizzyEnds = 0; g::STOP_GAMEPLAY_CAM_SHAKING(true); g::ANIMPOSTFX_STOP("DrugsMichaelAliensFight"); }
static void endStars() { starsEnd = 0; if (!wantedBefore) g::CLEAR_PLAYER_WANTED_LEVEL(g::PLAYER_ID()); }

void chaosStop() {
    if (!endsAt) return;
    endsAt = 0;
    safeUntil = nowMs() + 8000;
    endMoon(); endSlow(); endDizzy(); endStars(); setWeather(nullptr); brawl(0);
    const int car = myCar();
    for (int thing : things) if (thing == car) g::SET_ENTITY_AS_NO_LONGER_NEEDED(&thing); else remove(thing);
    things.clear();
    eachModel([](unsigned m) { g::SET_MODEL_AS_NO_LONGER_NEEDED(m); });
    toast("Chaos over. Back to normal.");
}
void chaosToggle() {
    if (endsAt) return chaosStop();
    if (g::GET_MISSION_FLAG()) return toast("Finish the mission first. Chaos would ruin it.");
    wantedBefore = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
    eachModel([](unsigned m) { if (g::IS_MODEL_IN_CDIMAGE(m)) g::REQUEST_MODEL(m); });
    endsAt = nowMs() + SECONDS[chaosLength] * 1000;
    nextAt = nowMs() + 600;
}
void chaosTick() {
    if (!endsAt) return;
    const auto now = nowMs();
    if (now >= endsAt || g::GET_MISSION_FLAG() || g::IS_CUTSCENE_PLAYING() || !g::IS_PLAYER_PLAYING(g::PLAYER_ID())) return chaosStop();
    if (moonEnds && now > moonEnds) endMoon();
    if (slowEnds && now > slowEnds) endSlow();
    if (dizzyEnds && now > dizzyEnds) endDizzy();
    if (starsEnd && now > starsEnd) endStars();
    if (now >= nextAt) {
        int pick = dice(std::size(EVENTS));
        if (pick == last) pick = (pick + 1) % static_cast<int>(std::size(EVENTS));
        last = pick;
        eventName = EVENTS[pick].name;
        nameEnds = now + 1400;
        nextAt = now + 1200 + dice(1200);
        EVENTS[pick].run();
    }
    if (now < nameEnds) drawText(eventName, 0.5f, 0.12f, 1.0f, 4, 255, 76, 76, 255, 1);
}
