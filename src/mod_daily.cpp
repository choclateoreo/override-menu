// Daily life: stands, coffee, the gym, jogging, home cooking and sleep. Needs (hunger, tiredness) are a switch of their own.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <iterator>

namespace {                                    // several of these files use the same names
enum class Act { None, Workout, Rest, Sleep };
static bool on = true, needs, loaded;
static float food, energy, fit, snacksF;
static int pocket, speed, best;                        // best: clean reps in a row
static Act act;
static int reps, sets, streak, doing;                  // doing: which exercise
static int bench, spot = -1, dayMask, day, plan[3];    // spot: the SELLERS row near you. plan: workouts, nights, jogs
static bool home, gym, stopped, sprinting, slowRun;
static float jogged, jogFor, staminaWait, blinkWait, blinkFor, mph;
static unsigned long long last, showUntil, lookAt, moveAt, started, locked, rest, missUntil, eatUntil, morningUntil, saveAt;
static bool hurtSlow, strong, faded, woke;
static int baseHealth, meal = -1, held_, gen;          // meal: what is being eaten
static Stuff stuff;

enum { HOTDOG, BURGER, SNACK, SODA, WATER, COFFEE };
static constexpr struct { const char *prop, *ask, *done; int price; float feeds, wakes; bool drink; } MEALS[] = {
    {"prop_cs_hotdog_01", "Buy a hot dog, $5", "A hot dog. That helps.", 5, 30, 0, false},
    {"prop_cs_burger_01", "Buy a burger, $12", "A good burger. You feel full.", 12, 50, 0, false},
    {"prop_cs_burger_01", "Buy a snack, $5", "Snack eaten.", 5, 25, 0, false},
    {"prop_ecola_can", "Buy a soda, $3", "Cold soda. Your legs feel fresh.", 3, 5, 15, true},
    {"prop_ld_flow_bottle", "Buy a water, $3", "Cool water. Your legs feel fresh.", 3, 0, 15, true},
    {"p_amb_coffeecup_01", "Buy a coffee, $5", "Hot coffee. You're awake now.", 5, 0, 35, true}};
static constexpr struct { const char *name, *scenario, *ask; float x, y; } MOVE[] = {
    {"Push-ups", "WORLD_HUMAN_PUSH_UPS", "Do push-ups", -1203, -1570}, {"Sit-ups", "WORLD_HUMAN_SIT_UPS", "Do sit-ups", -1199, -1567},
    {"Weights", "WORLD_HUMAN_MUSCLE_FREE_WEIGHTS", "Lift weights", -1197, -1572}, {"Yoga", "WORLD_HUMAN_YOGA", "Do yoga", -1204, -1564}};
static constexpr float GYM_Z = 4.6f;
static constexpr struct { float x, y, z; } HOMES[] = {{-813.6f, 179.4f, 72.2f}, {-14.3f, -1438.6f, 31.1f}, {7.5f, 538.5f, 176.0f}, {1973.0f, 3818.6f, 33.4f}};
static constexpr struct { const char *model; int gives; float reach; } SELLERS[] = {
    {"prop_hotdogstand_01", HOTDOG, 2.5f}, {"prop_burgerstand_01", BURGER, 2.5f}, {"prop_food_van_01", BURGER, 4}, {"prop_food_van_02", HOTDOG, 4},
    {"prop_vend_snak_01", SNACK, 1.8f}, {"prop_vend_soda_01", SODA, 1.8f}, {"prop_vend_soda_02", SODA, 1.8f}, {"prop_vend_water_01", WATER, 1.8f},
    {"prop_vend_coffe_01", COFFEE, 1.8f}, {"prop_coffee_cup_trailer", COFFEE, 3}};
static constexpr struct { float x, y, z; } COUNTERS[] = {      // where the store clerks stand, as in stores.cpp
    {-705.8f, -913, 19.2f}, {-46.1f, -1757.7f, 29.4f}, {1164.9f, -322.1f, 69.2f}, {1698.4f, 4922.3f, 42.1f}, {-1820.3f, 794.9f, 138.1f}, {1165.3f, 2711.1f, 38.2f},
    {-2966.1f, 391.5f, 15}, {-1221.3f, -908.2f, 12.3f}, {1134, -983.1f, 46.4f}, {-1486.5f, -377.4f, 40.2f}, {-3244, 999.8f, 12.9f}, {-3040.5f, 583.7f, 7.9f},
    {549.7f, 2669.7f, 42.2f}, {2555.5f, 380.5f, 108.6f}, {2676.4f, 3279.9f, 55.3f}, {1728.3f, 6416.9f, 35.1f}, {1958.9f, 3741.3f, 32.4f}, {24.1f, -1345.6f, 29.5f}, {372.6f, 328.2f, 103.6f}};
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
    put("ModDailyBest", static_cast<float>(best)); put("ModDailyGym", static_cast<float>(plan[0]));
    put("ModDailyNights", static_cast<float>(plan[1])); put("ModDailyJogs", static_cast<float>(plan[2]));
}
static void load() {
    if (loaded) return;
    loaded = true;
    food = static_cast<float>(read("ModDailyFood", 100)); energy = static_cast<float>(read("ModDailyEnergy", 100));
    fit = static_cast<float>(read("ModDailyFit", 20)); pocket = std::min(5, read("ModDailySnacks", 0)); snacksF = static_cast<float>(pocket);
    best = read("ModDailyBest", 0); plan[0] = std::min(3, read("ModDailyGym", 0));
    plan[1] = std::min(2, read("ModDailyNights", 0)); plan[2] = std::min(2, read("ModDailyJogs", 0));
}
static void planDone(int which) {
    static constexpr int NEED[] = {3, 2, 2};
    if (plan[which] >= NEED[which]) return save();
    ++plan[which];
    if (plan[0] < 3 || plan[1] < 2 || plan[2] < 2) return save();
    plan[0] = plan[1] = plan[2] = 0; save();
    if (pay(1500)) bigText("Weekly plan done", "You earned $1,500.");
}
static void morning() {                                // the first meal or workout after a night's sleep
    if (playMs() >= morningUntil) return;
    morningUntil = 0; add(fit, 3);
    g::SET_ENTITY_HEALTH(me(), g::GET_ENTITY_MAX_HEALTH(me()), 0, 0);
    toast("A good start to the day. Health full, fitness up.");
}
static void endEating(bool finished) {
    if (meal < 0) return;
    const auto &m = MEALS[meal];
    meal = -1; ++gen;
    if (held_) {
        g::STOP_ANIM_TASK(me(), m.drink ? "mp_player_intdrink" : "mp_player_inteat@burger", m.drink ? "loop_bottle" : "mp_player_int_eat_burger", 2.0f);
        stuff.drop(held_); held_ = 0;
    }
    if (!finished) return;
    add(food, m.feeds); add(energy, m.wakes); show(); save(); toast(m.done);
    const int now = g::GET_ENTITY_HEALTH(me());
    g::SET_ENTITY_HEALTH(me(), std::min(g::GET_ENTITY_MAX_HEALTH(me()), now + 40), 0, 0);
    if (m.drink) g::RESET_PLAYER_STAMINA(g::PLAYER_ID());
    morning();
}
// The thing goes in your hand, you eat or drink it, then it does its work. In a car there is no show.
static void consume(int which) {
    endEating(false);
    meal = which; eatUntil = playMs() + 60000;
    if (myCar()) return endEating(true);
    const auto &m = MEALS[which];
    const char *dict = m.drink ? "mp_player_intdrink" : "mp_player_inteat@burger";
    const int mine = gen;
    const bool ready = loadAnim(dict);
    const int item = ready && mine == gen ? stuff.prop(m.prop, myPlace(), false) : 0;
    if (mine != gen) return stuff.drop(item);          // switched off while loading
    if (!item) return endEating(true);
    held_ = item;
    g::ATTACH_ENTITY_TO_ENTITY(item, me(), g::GET_PED_BONE_INDEX(me(), 28422), 0, 0, 0, 0, 0, 0, true, true, false, false, 2, true, 0);
    play(me(), dict, m.drink ? "loop_bottle" : "mp_player_int_eat_burger", 49, 3000);
    eatUntil = playMs() + 3000;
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
    endEating(false); ++gen; stuff.clear();
    effects(false, false); unblink();
    if (loaded) save();
    loaded = home = gym = sprinting = slowRun = false; last = showUntil = lookAt = moveAt = morningUntil = 0; bench = 0; spot = -1; jogFor = 0;
}

static bool begin(Act what, const char *name) {
    if (!needSix()) return false;
    if (!on) { toast("Turn on Daily life first."); return false; }
    load();
    if (!activityStart(name, endAct)) return false;
    act = what; started = nowMs(); reps = sets = streak = 0; locked = nowMs() + 500; rest = missUntil = 0; woke = false; posed = true;
    return true;
}
static void workout(int which) {
    if (!needSix()) return;
    load();                                            // energy is unknown until then
    if (myCar()) return toast("Get out of the car first.");
    if (needs && energy < 8) return toast("You're too tired. Get some sleep.");
    if (!begin(Act::Workout, MOVE[which].name)) return;
    doing = which;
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
static void eatPocket() {
    if (!needSix()) return;
    if (!on) return toast("Turn on Daily life first.");
    load();
    if (!pocket) return toast("Your pocket is empty. Buy snacks at a stand.");
    if (meal >= 0) return;
    snacksF = static_cast<float>(--pocket); consume(SNACK);
}
static void feelReset() {
    load();
    food = energy = 100; fit = 20; show(); save();
    toast("You feel like new.");
}
static void planCard() {
    load();
    toast("This week. Workouts " + std::to_string(plan[0]) + " of 3, nights " + std::to_string(plan[1]) + " of 2, jogs " + std::to_string(plan[2]) + " of 2.");
}
static void feelCard() {
    load(); show();
    toast("Fitness " + std::to_string(std::lround(fit)) + "%. Gym record " + std::to_string(best) + " clean reps in a row.");
}

static void workoutDone() {
    const bool dawn = doing == 3 && g::GET_CLOCK_HOURS() >= 5 && g::GET_CLOCK_HOURS() < 9;
    if (dawn) add(fit, 8);
    if (g::GET_CLOCK_DAY_OF_WEEK() != day) { day = g::GET_CLOCK_DAY_OF_WEEK(); dayMask = 0; }
    const int before = dayMask; dayMask |= 1 << doing;
    const bool full = std::popcount(static_cast<unsigned>(before)) == 2 && std::popcount(static_cast<unsigned>(dayMask)) == 3;
    if (full) add(fit, 6);
    if (needs) { add(energy, -8); add(food, -4); }
    show();
    toast(full ? "Three kinds of training today. A full workout." : dawn ? "Yoga at sunrise. You feel calm and strong."
        : fit >= 60 ? "Workout done. Your punches hit harder now." : "Workout done. You feel fitter.");
    finish(); planDone(0); morning();
}
static void running(float dt) {
    if (act == Act::Sleep) {
        const auto t = nowMs() - started;
        if (!woke && t > 1500) {
            woke = true;
            int hours = (31 - g::GET_CLOCK_HOURS()) % 24;          // up at seven
            if (hours < 4) hours += 6;
            g::ADD_TO_CLOCK_TIME(hours, 0, 0); energy = 100; if (needs) add(food, -10);
            if (dayMask) { add(fit, 3); dayMask = 0; }             // muscles grow while you rest
            g::SET_ENTITY_HEALTH(me(), g::GET_ENTITY_MAX_HEALTH(me()), 0, 0);
            faded = false; g::DO_SCREEN_FADE_IN(800);
        } else if (woke && t > 2500) {
            static constexpr const char *DREAMS[] = {"You dreamed of an endless green light.", "You dreamed your car could talk. It complained.",
                "You dreamed you owned the whole pier.", "You dreamed a seagull owed you money.", "You slept without a single dream."};
            show(); bigText("Morning", DREAMS[dice(5)]); toast("You slept well. Eat or train for a bonus.");
            finish(); morningUntil = playMs() + 600000; planDone(1);
        }
        return;
    }
    if (myCar() || g::IS_PED_RAGDOLL(me())) return finish();
    if (act == Act::Rest) {
        add(energy, dt); hudBar("Energy", energy / 100);
        if (ask(Key::G, "Get up")) finish();
        return;
    }
    const std::string where = "Set " + std::to_string(sets + 1) + " of 3, rep " + std::to_string(reps) + " of 5";
    if (nowMs() < rest) {
        hudLine("Catch your breath. Set " + std::to_string(sets + 1) + " is next", GREY);
        if (ask(Key::G, "Stop")) { save(); finish(); }
        return;
    }
    const float t = std::fmod(static_cast<float>(nowMs() - started) / (900.0f - sets * 150), 2.0f), pos = t < 1 ? t : 2 - t;   // each set is quicker
    hudLine(where);
    hudLine(nowMs() < missUntil ? "Too early. Wait for pink" : "Press when the bar is pink", nowMs() < missUntil ? PINK : GREY);
    hudBar("Timing", pos, pos > 0.7f ? PINK : WHITE);
    hudLine("Clean reps " + std::to_string(streak) + ", best " + std::to_string(best), streak && streak >= best ? PINK : WHITE);
    if (ask(Key::E, "Rep") && nowMs() >= locked) {
        locked = nowMs() + 600;                        // no mashing
        if (pos > 0.7f) {
            add(fit, 1); ++reps; click("SELECT");
            if (++streak > best) best = streak;
        } else { streak = 0; missUntil = nowMs() + 900; click("ERROR"); }
    }
    if (reps >= 5) {
        reps = 0;
        if (++sets >= 3) return workoutDone();
        rest = nowMs() + 3000;
        toast(sets == 1 ? "The trainer nods. Good set, two to go." : "The trainer claps. Last set, make it count.");
    } else if (ask(Key::G, "Stop")) { save(); finish(); }
}

static void look(Vec3 mine, int car) {
    spot = -1; bench = 0; home = gym = false;
    stopped = g::GET_ENTITY_SPEED(car ? car : me()) < 0.6f;
    if (car) return;
    home = atHome(mine);
    gym = apart(mine, vec(-1201, -1570, GYM_Z)) < 40;
    if (!stopped || gym || home) return;
    for (const auto &c : COUNTERS) if (apart(mine, vec(c.x, c.y, c.z)) < 2.5f) { spot = SNACK; return; }
    for (const auto &s : SELLERS) if (g::GET_CLOSEST_OBJECT_OF_TYPE(mine.x, mine.y, mine.z, s.reach, joaat(s.model), false, false, false)) { spot = s.gives; return; }
    if (needs && energy < 80) for (const char *m : BENCHES) if (!bench) bench = g::GET_CLOSEST_OBJECT_OF_TYPE(mine.x, mine.y, mine.z, 1.6f, joaat(m), false, false, false);
}
static void places(int car) {
    if (car) {
        if (needs && energy < 50 && stopped && parkedCar() && !g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) && ask(Key::T, "Sleep")) nap();
        return;
    }
    if (gym) {
        const Vec3 mine = myPlace();
        for (int i = 0; i < static_cast<int>(std::size(MOVE)); ++i) {
            g::DRAW_MARKER(1, MOVE[i].x, MOVE[i].y, GYM_Z - 1, 0, 0, 0, 0, 0, 0, 1.2f, 1.2f, 0.4f, PINK.r, PINK.g, PINK.b, 150, false, false, 2, false, nullptr, nullptr, false);
            if (apart(mine, vec(MOVE[i].x, MOVE[i].y, GYM_Z)) < 1.5f && ask(Key::E, MOVE[i].ask)) workout(i);
        }
        return;
    }
    if (!stopped) return;
    if (home) {
        if (ask(Key::E, "Cook a meal")) consume(BURGER);
        else if (!g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) && ask(Key::T, "Sleep")) nap();
    } else if (spot >= 0) {
        if (g::IS_PED_ARMED(me(), 4)) return;          // a gun at the counter is a robbery, not shopping
        const auto &m = MEALS[spot];
        const bool now = ask(Key::E, m.ask);
        const bool keep = !m.drink && pocket < 5 && ask(Key::R, "Pocket a snack, $5");
        if (!now && !keep) return;
        if (!pay(keep ? -5 : -m.price)) return toast("You can't afford it.");
        if (keep) { snacksF = static_cast<float>(++pocket); save(); toast("Snack pocketed. " + std::to_string(pocket) + " of 5."); }
        else consume(spot);
    } else if (bench && g::DOES_ENTITY_EXIST(bench) && ask(Key::E, "Sit and rest")) {
        const Vec3 at = g::GET_ENTITY_COORDS(bench, false);
        const float heading = g::GET_ENTITY_HEADING(bench) + 180;
        if (begin(Act::Rest, "Rest")) g::TASK_START_SCENARIO_AT_POSITION(me(), "PROP_HUMAN_SEAT_BENCH", at.x, at.y, at.z + 0.5f, heading, -1, true, true);
    }
}
// Four times a second: what you're doing with your legs.
static void move(int car) {
    const float step = 0.25f;
    const int ped = me();
    const bool swim = !car && g::IS_PED_SWIMMING(ped);
    sprinting = !car && g::IS_PED_SPRINTING(ped);
    const bool pedal = car && g::IS_THIS_MODEL_A_BICYCLE(g::GET_ENTITY_MODEL(car));
    if (swim || pedal || sprinting || (!car && g::IS_PED_RUNNING(ped))) {
        const float pace_ = g::GET_ENTITY_SPEED(pedal ? car : ped), metres = pace_ * step;
        mph = pace_ * 2.237f; jogFor = 3;
        jogged += swim ? metres * 3 : pedal ? metres / 2 : metres;
        if (jogged >= 400) { jogged = 0; add(fit, 4); show(); toast("Lap done. You feel fitter."); planDone(2); }
    } else jogFor = std::max(0.0f, jogFor - step);
    slowRun = needs && sprinting && energy < 25;
    if (sprinting && fit >= 60 && (staminaWait += step) > 15) { staminaWait = 0; g::RESET_PLAYER_STAMINA(g::PLAYER_ID()); }
}

static void tick() {
    if (!on) { if (loaded) stop(); return; }
    load();
    const unsigned long long now = nowMs();
    const float dt = last ? std::min(0.1f, static_cast<float>(now - last) / 1000.0f) : 0;
    last = now;
    if (needs) {
        static constexpr float RATE[] = {1, 0.5f, 2};
        const float drop = dt * RATE[speed] * 100 / 2400;  // full to empty in 40 minutes
        add(food, -drop); add(energy, -drop); add(fit, -drop / 5);
        if (now >= saveAt) { saveAt = now + 15000; save(); }
    }
    if (meal >= 0 && playMs() >= eatUntil) endEating(true);
    if (now >= moveAt) {
        moveAt = now + 250;
        const int car = myCar();
        move(car);
        if (now >= lookAt) { lookAt = now + 500; look(car ? Vec3{} : myPlace(), car); }
        effects(needs && food < 25, fit >= 60);
        if (needs && energy < 25 && !car && act == Act::None && !blinkFor && (blinkWait += 0.25f) > 25) { blinkWait = 0; blinkFor = 0.8f; g::TRIGGER_SCREENBLUR_FADE_IN(400); }
    }
    if (slowRun) g::SET_PED_MOVE_RATE_OVERRIDE(me(), 0.9f);    // lasts one frame, nothing to undo
    if (blinkFor > 0 && (blinkFor -= dt) <= 0) { blinkFor = 0; g::TRIGGER_SCREENBLUR_FADE_OUT(400); }

    const bool fresh = now < showUntil;
    if (needs && (fresh || food < 25)) hudBar("Food", food / 100, food < 25 ? PINK : WHITE);
    if (needs && act != Act::Rest && (fresh || energy < 25)) hudBar("Energy", energy / 100, energy < 25 ? PINK : WHITE);
    if (fresh) hudBar("Fitness", fit / 100, WHITE);
    if (needs && jogFor > 0 && sprinting && act == Act::None) {
        hudBar("Jog", jogged / 400, PINK);
        hudLine(std::to_string(std::lround(mph)) + " mph, " + howFar(static_cast<float>(400 - jogged)) + " to go", GREY);
    }

    if (act != Act::None) running(dt);
    else if (!activityOn() && meal < 0 && (gym || home || spot >= 0 || bench || (needs && energy < 50))) places(myCar());
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Daily life";
        remember("ModDailyOn", &on, true);
        rememberNumber("ModDailySpeed", &speed, 3);
        remember("ModDailyNeeds", &needs);
        p.items = {
            toggle("Daily life", "Food stands, the gym, naps and home cooking.", &on, [] { if (on) { load(); show(); } else stop(); }),
            toggle("Needs", "Hunger and tiredness to look after.", &needs, [] { load(); show(); }),
            choice("Needs drop", "How fast you get hungry and tired.", &speed, {"Normal", "Slow", "Fast"}, [] {}),
            action("Eat a snack", "From your pocket. Buy more at stands.", eatPocket),
            action("Take a nap", "At a safe house or in a parked car.", nap),
            action("Work out here", "Push-ups wherever you are.", [] { workout(0); }),
            action("Yoga here", "Best at sunrise, between five and nine.", [] { workout(3); }),
            action("Weekly plan", "3 workouts, 2 nights, 2 jogs. Pays $1,500.", planCard),
            action("How I feel", "Fitness and your gym record.", feelCard),
            action("Reset how I feel", "Fed, rested and an ordinary fitness.", feelReset),
        };
        p.open = [](Page &q) {
            const bool was = loaded;
            load();
            q.items[3].tag = std::to_string(pocket) + " of 5";
            q.items[7].tag = std::to_string(plan[0] + plan[1] + plan[2]) + " of 7";
            q.items[8].tag = std::to_string(std::lround(fit)) + "%";
            loaded = was;                              // only reading: don't keep it while off
        };
    }
    return p;
}
}
const Mod dailyMod = {"Daily life", "Food, sleep, gym, and what it does to you.", In::Six, page, tick, stop};
