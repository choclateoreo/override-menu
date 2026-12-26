// Daily life: food, rest and fitness that change slowly, and gentle effects from each.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace {                                    // several of these files use the same names
enum class Act { None, Workout, Rest, Sleep };
static bool on, loaded;
static float food, energy, fit, snacksF;
static int pocket, speed;
static Act act;
static int reps, bench;                                // exercises done, the bench next to you
static float jogged, staminaWait, saveWait, blinkWait, blinkFor;
static unsigned long long last, showUntil, lookAt, started, locked;
static bool hurtSlow, strong, faded, woke;
static int baseHealth, stand;                          // stand: 0 nothing near, 1 food, 2 drinks

static constexpr struct { const char *name, *scenario, *ask; float x, y; } MOVE[] = {
    {"Push-ups", "WORLD_HUMAN_PUSH_UPS", "Do push-ups", -1203, -1570}, {"Sit-ups", "WORLD_HUMAN_SIT_UPS", "Do sit-ups", -1199, -1567},
    {"Weights", "WORLD_HUMAN_MUSCLE_FREE_WEIGHTS", "Lift weights", -1197, -1572}, {"Yoga", "WORLD_HUMAN_YOGA", "Do yoga", -1204, -1564}};
static constexpr float GYM_Z = 4.6f;
static constexpr struct { float x, y, z; } HOMES[] = {{-813.6f, 179.4f, 72.2f}, {-14.3f, -1438.6f, 31.1f}, {7.5f, 538.5f, 176.0f}, {1973.0f, 3818.6f, 33.4f}};
static constexpr struct { const char *model; int gives; } SELLERS[] = {
    {"prop_hotdogstand_01", 1}, {"prop_vend_snak_01", 1}, {"prop_vend_soda_01", 2}, {"prop_vend_soda_02", 2}, {"prop_vend_water_01", 2}};
static constexpr const char *BENCHES[] = {"prop_bench_01a", "prop_bench_01b", "prop_bench_02", "prop_bench_05"};

static void show() { showUntil = nowMs() + 5000; }
static void add(float &v, float by) { v = std::clamp(v + by, 0.0f, 100.0f); }
static int read(const char *key, int fallback) {
    const std::string s = settingRead(key);
    int v = 0;
    for (char c : s) if (c >= '0' && c <= '9') v = std::min(1000, v * 10 + c - '0');
    return s.empty() ? fallback : std::min(v, 100);
}
static void save() {
    const auto put = [](const char *k, float v) { settingWrite(k, std::to_string(std::lround(v))); };
    put("ModDailyFood", food); put("ModDailyEnergy", energy); put("ModDailyFit", fit); put("ModDailySnacks", snacksF);
}
static void load() {
    if (loaded) return;
    loaded = true;
    food = static_cast<float>(read("ModDailyFood", 100)); energy = static_cast<float>(read("ModDailyEnergy", 100));
    fit = static_cast<float>(read("ModDailyFit", 20)); pocket = std::min(5, read("ModDailySnacks", 0)); snacksF = static_cast<float>(pocket);
}
static void endAct() {
    if (act == Act::None) return;
    const Act was = act; act = Act::None; posed = false;
    if (was == Act::Workout || was == Act::Rest) g::CLEAR_PED_TASKS(me());
    if (faded) { faded = false; g::DO_SCREEN_FADE_IN(800); }
}
static void finish() { endAct(); activityEnd(); }
static void effects(bool slow, bool fitNow) {
    if (slow != hurtSlow) { hurtSlow = slow; g::SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER(g::PLAYER_ID(), slow ? 0.5f : 1.0f); }
    if (fitNow == strong) return;
    strong = fitNow;
    g::SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER(g::PLAYER_ID(), strong ? 1.3f : 1.0f, true);
    if (strong) { baseHealth = g::GET_ENTITY_MAX_HEALTH(me()); g::SET_PED_MAX_HEALTH(me(), baseHealth + 30); }
    else if (baseHealth) { g::SET_PED_MAX_HEALTH(me(), baseHealth); baseHealth = 0; }
}
static void unblink() { if (blinkFor > 0) { blinkFor = 0; g::TRIGGER_SCREENBLUR_FADE_OUT(400); } }
static void stop() {
    if (act != Act::None) finish();
    effects(false, false); unblink();
    if (loaded) save();
    loaded = posed = false; last = showUntil = 0; stand = bench = 0;
}

static bool begin(Act what, const char *name) {
    if (!needSix()) return false;
    if (!on) { toast("Turn on Daily life first."); return false; }
    load();
    if (!activityStart(name, endAct)) return false;
    act = what; started = nowMs(); reps = 0; locked = nowMs() + 500; woke = false; posed = true;
    return true;
}
static void workout(int which) {
    if (!needSix()) return;
    load();                                            // energy is unknown until then
    if (myCar()) return toast("Get out of the car first.");
    if (energy < 8) return toast("You're too tired. Get some sleep.");
    if (!begin(Act::Workout, MOVE[which].name)) return;
    g::TASK_START_SCENARIO_IN_PLACE(me(), MOVE[which].scenario, 0, true);
}
static bool atHome(Vec3 mine) {
    for (const auto &h : HOMES) if (apart(mine, vec(h.x, h.y, h.z)) < 6) return true;
    return false;
}
static bool parkedCar() { const int car = myCar(); return car && g::GET_ENTITY_SPEED(car) < 0.5f; }
static void nap() {
    if (g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID())) return toast("Lose the police first.");
    if (!parkedCar() && (myCar() || !atHome(myPlace()))) return toast("Sleep at a safe house or in a parked car.");
    if (!begin(Act::Sleep, "Sleep")) return;
    faded = true; g::DO_SCREEN_FADE_OUT(800);
}
static void eat(float meal, float drink) {
    add(food, meal); add(energy, drink); show(); save();
    if (!myCar()) play(me(), "mp_player_inteat@burger", "mp_player_int_eat_burger", 49, 1600);
}
static void eatPocket() {
    if (!needSix()) return;
    if (!on) return toast("Turn on Daily life first.");
    load();
    if (!pocket) return toast("Your pocket is empty. Buy snacks at a stand.");
    snacksF = static_cast<float>(--pocket); eat(25, 0); toast("Snack eaten.");
}
static void feelReset() {
    load();
    food = energy = 100; fit = 20; show(); save();
    toast("You feel like new.");
}

static void running(float dt) {
    if (act == Act::Sleep) {
        const auto t = nowMs() - started;
        if (!woke && t > 1500) {
            woke = true; g::ADD_TO_CLOCK_TIME(6, 0, 0); energy = 100; add(food, -10); save();
            faded = false; g::DO_SCREEN_FADE_IN(800);
        } else if (woke && t > 2500) { show(); toast("You slept six hours."); finish(); }
        return;
    }
    if (myCar() || g::IS_PED_RAGDOLL(me())) return finish();
    if (act == Act::Rest) {
        add(energy, dt); hudBar("Energy", energy / 100);
        if (ask(Key::G, "Get up")) finish();
        return;
    }
    const float t = std::fmod(static_cast<float>(nowMs() - started) / 900.0f, 2.0f), pos = t < 1 ? t : 2 - t;
    hudLine("Press as the bar fills. " + std::to_string(reps) + " of 10");
    hudBar("Timing", pos, pos > 0.7f ? PINK : WHITE);
    if (ask(Key::E, "Rep") && nowMs() >= locked) {
        locked = nowMs() + 600;                        // no mashing
        if (pos > 0.7f) { add(fit, 1); ++reps; click("SELECT"); }
    }
    if (reps >= 10) { add(energy, -8); add(food, -4); show(); save(); toast("Set done. You feel fitter."); finish(); }
    else if (ask(Key::G, "Stop")) { save(); finish(); }
}

static void look(Vec3 mine) {
    stand = bench = 0;
    for (const auto &s : SELLERS) if (!stand && g::GET_CLOSEST_OBJECT_OF_TYPE(mine.x, mine.y, mine.z, 2.0f, joaat(s.model), false, false, false)) stand = s.gives;
    if (stand) return;
    for (const char *m : BENCHES) if (!bench) bench = g::GET_CLOSEST_OBJECT_OF_TYPE(mine.x, mine.y, mine.z, 1.6f, joaat(m), false, false, false);
}
static void places(int car) {
    const Vec3 mine = myPlace();
    if (car) {
        if (energy < 50 && parkedCar() && !g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) && ask(Key::T, "Sleep")) nap();
        return;
    }
    if (nowMs() >= lookAt) { lookAt = nowMs() + 500; look(mine); }
    if (atHome(mine)) { if (!g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) && ask(Key::T, "Sleep")) nap(); }
    if (apart(mine, vec(-1201, -1570, GYM_Z)) < 40) {
        for (int i = 0; i < static_cast<int>(std::size(MOVE)); ++i) {
            g::DRAW_MARKER(1, MOVE[i].x, MOVE[i].y, GYM_Z - 1, 0, 0, 0, 0, 0, 0, 1.2f, 1.2f, 0.4f, PINK.r, PINK.g, PINK.b, 150, false, false, 2, false, nullptr, nullptr, false);
            if (apart(mine, vec(MOVE[i].x, MOVE[i].y, GYM_Z)) < 1.5f && ask(Key::E, MOVE[i].ask)) workout(i);
        }
    }
    if (act != Act::None) return;
    if (stand) {
        const bool drink = stand == 2;
        const bool now = ask(Key::E, drink ? "Buy a drink, $5" : "Buy a snack, $5");
        const bool keep = !drink && pocket < 5 && ask(Key::R, "Pocket a snack, $5");
        if (!now && !keep) return;
        if (!pay(-5)) return toast("You can't afford it.");
        if (keep) { snacksF = static_cast<float>(++pocket); save(); toast("Snack pocketed. " + std::to_string(pocket) + " of 5."); }
        else eat(drink ? 5.0f : 30.0f, drink ? 20.0f : 0.0f);
    } else if (bench && g::DOES_ENTITY_EXIST(bench) && ask(Key::E, "Sit and rest")) {
        const Vec3 at = g::GET_ENTITY_COORDS(bench, false);
        const float heading = g::GET_ENTITY_HEADING(bench) + 180;
        if (begin(Act::Rest, "Rest")) g::TASK_START_SCENARIO_AT_POSITION(me(), "PROP_HUMAN_SEAT_BENCH", at.x, at.y, at.z + 0.5f, heading, -1, true, true);
    }
}

static void tick() {
    if (!on) { if (loaded) stop(); return; }
    load();
    const unsigned long long now = nowMs();
    const float dt = last ? std::min(0.1f, static_cast<float>(now - last) / 1000.0f) : 0;
    last = now;
    static constexpr float RATE[] = {1, 0.5f, 2};
    const float drop = dt * RATE[speed] * 100 / 2400;  // full to empty in 40 minutes
    add(food, -drop); add(energy, -drop); add(fit, -drop / 5);
    if ((saveWait += dt) > 15) { saveWait = 0; save(); }

    const int ped = me(), car = myCar();
    const bool swim = !car && g::IS_PED_SWIMMING(ped), sprint = !car && g::IS_PED_SPRINTING(ped);
    const bool pedal = car && g::IS_THIS_MODEL_A_BICYCLE(g::GET_ENTITY_MODEL(car));
    if (swim || pedal || sprint || (!car && g::IS_PED_RUNNING(ped))) {
        const float metres = g::GET_ENTITY_SPEED(pedal ? car : ped) * dt;
        jogged += swim ? metres * 3 : pedal ? metres / 2 : metres;
        if (jogged >= 400) { jogged = 0; add(fit, 4); show(); save(); toast("Lap done. You feel fitter."); }
    }
    if (sprint && energy < 25) g::SET_PED_MOVE_RATE_OVERRIDE(ped, 0.9f);       // lasts one frame, nothing to undo
    if (sprint && fit >= 60 && (staminaWait += dt) > 15) { staminaWait = 0; g::RESET_PLAYER_STAMINA(g::PLAYER_ID()); }
    effects(food < 25, fit >= 60);

    if (blinkFor > 0) { if ((blinkFor -= dt) <= 0) g::TRIGGER_SCREENBLUR_FADE_OUT(400); }
    else if (energy < 25 && !car && act == Act::None && (blinkWait += dt) > 25) { blinkWait = 0; blinkFor = 0.8f; g::TRIGGER_SCREENBLUR_FADE_IN(400); }

    const bool fresh = now < showUntil;
    if (fresh || food < 25) hudBar("Food", food / 100, food < 25 ? PINK : WHITE);
    if (act != Act::Rest && (fresh || energy < 25)) hudBar("Energy", energy / 100, energy < 25 ? PINK : WHITE);
    if (fresh) hudBar("Fitness", fit / 100, WHITE);

    if (act != Act::None) running(dt);
    else if (!activityOn()) places(car);
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Daily life";
        remember("ModDailyOn", &on);
        rememberNumber("ModDailySpeed", &speed, 3);
        p.items = {
            toggle("Daily life", "Food, energy and fitness to look after.", &on, [] { if (on) { load(); show(); } else stop(); }),
            choice("Needs drop", "How fast you get hungry and tired.", &speed, {"Normal", "Slow", "Fast"}, [] {}),
            action("Eat a snack", "From your pocket. Buy more at stands.", eatPocket),
            action("Take a nap", "At a safe house or in a parked car.", nap),
            action("Work out here", "Push-ups wherever you are.", [] { workout(0); }),
            action("Food", "Stands and vending machines sell it.", [] { load(); show(); }),
            action("Energy", "Sleep, sit on a bench, or have a drink.", [] { load(); show(); }),
            action("Fitness", "Jog, swim, cycle or visit Muscle Sands.", [] { load(); show(); }),
            action("Reset how I feel", "Fed, rested and an ordinary fitness.", feelReset),
        };
        p.open = [](Page &q) {
            const bool was = loaded;
            load();
            q.items[2].tag = std::to_string(pocket) + " of 5";
            q.items[5].tag = std::to_string(std::lround(food)) + "%";
            q.items[6].tag = std::to_string(std::lround(energy)) + "%";
            q.items[7].tag = std::to_string(std::lround(fit)) + "%";
            loaded = was;                              // only reading: don't keep it while off
        };
    }
    return p;
}
}
const Mod dailyMod = {"Daily life", "Food, sleep, gym, and what it does to you.", In::Six, page, tick, stop};
