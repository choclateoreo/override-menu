// GTA 6 mode: getting into locked parked cars. Pick the lock, clone the key of a fancy one, or smash the window, then hot-wire it.
#include "mods.h"
#include "natives.h"
#include "six.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

static std::set<int> yours, cold;              // cars you've had, and cars you're in without a key
static std::map<int, unsigned long long> hot;  // stolen not long ago, until when
static int glove, tracked; static unsigned long long calls;   // the stolen car not searched yet, the one with a tracker and when it calls
static Stuff stuff; static Vec3 stash;                        // what a glove box note marked
static int target; static bool picking, seen; static Dial dial; static unsigned long long giveUp, began;
enum Tier { Old, Normal, Fancy };
static constexpr struct { float slack, seconds; int alarm; } HARD[] = {{0.38f, 1.0f, 25}, {0.27f, 1.5f, 70}, {0.18f, 2.2f, 100}};

static Tier tierOf(int car) {
    const int c = g::GET_VEHICLE_CLASS_FROM_NAME(g::GET_ENTITY_MODEL(car));
    return c == 6 || c == 7 ? Fancy : c == 4 || c == 5 || (c >= 9 && c <= 12) ? Old : Normal;
}
// Only a parked car nobody has a claim on, never yours or one from the story. The game can't tell us directly, so it has to pass all of these.
static bool lockedCar(int car) {
    return car % 10 < 7 && !yours.count(car) && !cold.count(car) && car != g::GET_PLAYERS_LAST_VEHICLE() && g::IS_THIS_MODEL_A_CAR(g::GET_ENTITY_MODEL(car)) && g::GET_ENTITY_SPEED(car) < 0.5f
        && !g::GET_PED_IN_VEHICLE_SEAT(car, -1, false) && !g::GET_LAST_PED_IN_VEHICLE_SEAT(car, -1) && !g::GET_BLIP_FROM_ENTITY(car) && !g::DECOR_EXIST_ON(car, "Player_Vehicle") && !g::IS_ENTITY_A_MISSION_ENTITY(car);
}
static Vec3 doorOf(int car) {
    Vec3 low, high;
    g::GET_MODEL_DIMENSIONS(g::GET_ENTITY_MODEL(car), &low, &high);
    return g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car, low.x - 0.35f, 0.2f, 0);
}
static void dots(float x, float y, float r, float from, float to, Tint c, int a) {      // part of a circle, in turns
    static constexpr int ALL = 36;
    for (int i = 0; i < ALL; ++i) {
        const float at = (i + 0.5f) / ALL;
        if (at < from || at > to) continue;
        g::DRAW_RECT(x + std::sin(at * 6.2831853f) * r * squash(), y - std::cos(at * 6.2831853f) * r, 0.0095f * squash(), 0.0095f, c.r, c.g, c.b, a, false);
    }
}
void Dial::start() { aim = fill = 0; sweet = (dice(2) ? 1.0f : -1.0f) * (0.8f + dice(200) / 100.0f); }       // never right where you start
bool Dial::turn(float dt, float slack, float seconds, float x, float y) {
    block({1, 2, 21, 22, 23, 24, 25, 30, 31, 38, 44, 45, 47, 51, 58, 80, 140, 141, 142});
    const float dx = g::GET_DISABLED_CONTROL_NORMAL(0, 1), dy = g::GET_DISABLED_CONTROL_NORMAL(0, 2);
    if (onPad()) { if (dx * dx + dy * dy > 0.25f) aim = std::atan2(dx, -dy); } else aim += dx * 1.6f;       // the mouse turns it, the stick points
    const float off = std::abs(std::remainder(aim - sweet, 6.2831853f));
    const bool in = off < slack;
    fill = std::clamp(fill + (in ? dt / seconds : -dt * 0.4f), 0.0f, 1.0f);
    dots(x, y, 0.055f, 0, 1, DARK, 190); dots(x, y, 0.055f, 0, fill, PINK, 255);
    const float close = in ? 1 : std::clamp(1 - off / 1.2f, 0.0f, 0.8f);                                     // pinker as you get closer
    const auto mix = [close](int a, int b) { return static_cast<int>(a + (b - a) * close); };
    dots(x, y, 0.072f, 0, 1, PINK, static_cast<int>(close * close * 220));                                    // a glow round the lock
    static unsigned long long tick = 0;
    if (close > 0 && nowMs() >= tick) { tick = nowMs() + static_cast<int>(600 - 500 * close); click("NAV_UP_DOWN"); }
    g::DRAW_RECT(x + std::sin(aim) * 0.036f * squash(), y - std::cos(aim) * 0.036f, 0.014f * squash(), 0.014f, mix(240, PINK.r), mix(240, PINK.g), mix(245, PINK.b), 255, false);
    drawText(onPad() ? "Right stick to the sweet spot, where it glows pink. Hold it" : "Mouse to the sweet spot, where it glows pink. Hold it there", 0.5f, 0.88f, 0.4f, 4, 255, 255, 255, 255, 1);
    return fill >= 1;
}
static void stopPicking() { if (picking) { picking = false; g::CLEAR_PED_TASKS(me()); } }
// Whoever is close and can see you at the door turns round and says so, once per try.
static void witness() {
    seen = true;
    for (int ped : nearbyPeds(12))
        if (alive(ped) && g::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(ped, me(), 17)) {
            g::TASK_TURN_PED_TO_FACE_ENTITY(ped, me(), 4000);
            say(ped, "GENERIC_INSULT_HIGH", "GENERIC_INSULT_MED", "SPEECH_PARAMS_FORCE_SHOUTED");
            return toast("Someone saw you at the door.");
        }
}
// A stolen car stays hot: now and then somebody may report it.
static void heat(int car) {
    static unsigned long long check = 0;
    const auto it = hot.find(car);
    if (it == hot.end()) return;
    if (playMs() >= it->second) { hot.erase(it); return toast("The car has cooled off."); }
    hudLine("Hot car " + clockOf(static_cast<int>((it->second - playMs()) / 1000)), GREY);
    if (playMs() < check) return;
    check = playMs() + 15000;
    if (it->second - playMs() < 165000 && !g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) && dice(100) < 15) crime(1, false);
}
static void stolen(int car, bool fancy) {
    yours.insert(car); hot[car] = playMs() + 180000; glove = car;
    if (fancy) { tracked = car; calls = playMs() + 60000; }
}
// Only asked while you sit still in it.
static void inStolen(int car) {
    if (car == tracked) {
        if (playMs() >= calls) { tracked = 0; crime(1, true); toast("The tracker reported the car."); }
        else hudLine("Tracker calls in " + clockOf(static_cast<int>((calls - playMs()) / 1000)), PINK);
    }
    static Press go; static int ready;
    if ((car != tracked && car != glove) || menuOpen() || handsBusy() || g::GET_ENTITY_SPEED(car) > 1) { ready = 0; return; }
    // Not ask(): that is for the mod pages, which run after this and would reset it.
    block({38, 46, 51, 86});
    optionRow(0.786f, onPad() ? "A" : "E", car == tracked ? "Pull the tracker" : "Check the glove box");
    const bool down = onPad() ? g::IS_CONTROL_PRESSED(2, 201) || g::IS_DISABLED_CONTROL_PRESSED(2, 201) : keyDown('E');
    if (ready != car) { ready = car; go.down = down; }       // a key already held doesn't count
    if (!go.hit(down)) return;
    if (car == tracked) { tracked = 0; click("SELECT"); return toast("Tracker pulled. Nobody can follow this car now."); }
    glove = 0; click("SELECT");
    const int what = dice(3);
    if (what == 0) { const int cash = 20 + dice(181); toast(pay(cash) ? "Glove box: " + money(cash) + "." : "The glove box is empty."); }
    else if (what == 1) { g::SET_ENTITY_HEALTH(me(), std::min(g::GET_ENTITY_HEALTH(me()) + 30, g::GET_ENTITY_MAX_HEALTH(me())), 0, 0); toast("Glove box: a snack bar. You feel a bit better."); }
    else { stuff.clear(); stash = spotAway(200, 600); stuff.blip(stash, 1, 8, "Stash"); toast("Glove box: a note. A stash is marked on your map."); }
}
static void stashTick() {
    if (stuff.blips.empty()) return;
    const Vec3 mine = g::GET_ENTITY_COORDS(me(), false);
    if (std::hypot(mine.x - stash.x, mine.y - stash.y) > 8) return;
    const int cash = 300 + dice(701);
    stuff.clear(); click("SELECT"); if (pay(cash)) toast("You found the stash: " + money(cash) + ".");
}
static void alarm(int car, int chance) {
    const bool rings = dice(100) < chance;
    if (rings) { g::SET_VEHICLE_ALARM(car, true); g::START_VEHICLE_ALARM(car); }
    crime(1, rings);
}
static void getIn(int car, int lock) { g::SET_VEHICLE_DOORS_LOCKED(car, lock); g::TASK_ENTER_VEHICLE(me(), car, 12000, -1, 1.0f, 1, nullptr); target = 0; }

static void hotwire(int car, float dt) {
    static int in = 0; static float together = 0;
    if (in != car) { in = car; together = 0; }
    g::SET_VEHICLE_ENGINE_ON(car, false, true, true);
    block({59, 63, 64, 71, 72, 218, 220});
    const bool both = onPad() ? g::GET_DISABLED_CONTROL_NORMAL(0, 218) > 0.6f && g::GET_DISABLED_CONTROL_NORMAL(0, 220) < -0.6f : keyDown('A') && keyDown('D');
    together = std::clamp(together + (both ? dt / 2 : -dt / 2), 0.0f, 1.0f);
    const float gap = (1 - together) * 0.075f * squash(), y = 0.42f;
    const Tint c = both ? PINK : GREY;
    dots(0.5f - gap, y, 0.05f, 0.5f, 1, c, 255); dots(0.5f + gap, y, 0.05f, 0, 0.5f, c, 255);
    drawText("L", 0.5f - gap - 0.022f * squash(), y - 0.017f, 0.42f, 4, 255, 255, 255, 255, 1); drawText("R", 0.5f + gap + 0.022f * squash(), y - 0.017f, 0.42f, 4, 255, 255, 255, 255, 1);
    drawText(onPad() ? "Left stick right and right stick left, and hold" : "Hold A and D together to hot-wire it", 0.5f, 0.5f, 0.4f, 4, 255, 255, 255, 255, 1);
    if (together < 1) return;
    in = 0; cold.erase(car); stolen(car, false);
    g::SET_VEHICLE_ENGINE_ON(car, true, false, false); click("SELECT"); toast("The engine is running. This car is hot for a while.");
}

static void pick(float dt) {
    const Tier tier = tierOf(target);
    if (tier == Fancy) { if (!g::IS_ENTITY_PLAYING_ANIM(me(), "anim@heists@keypad@", "idle_a", 3)) play(me(), "anim@heists@keypad@", "idle_a", 49); }
    else if (!g::IS_ENTITY_PLAYING_ANIM(me(), "mp_common_heist", "pick_door", 3)) play(me(), "mp_common_heist", "pick_door", 1);
    const Vec3 door = doorOf(target);
    float x = 0.5f, y = 0.5f;
    if (!g::GET_SCREEN_COORD_FROM_WORLD_COORD(door.x, door.y, door.z + 0.3f, &x, &y)) x = y = 0.5f;
    if (!seen && playMs() - began > 900) witness();
    if (dial.turn(dt, HARD[tier].slack, HARD[tier].seconds, std::clamp(x, 0.15f, 0.85f), std::clamp(y, 0.15f, 0.8f))) {
        const int car = target;
        stopPicking(); click("SELECT");
        if (tier == Fancy) { stolen(car, true); toast("Key cloned. It has a tracker, so stop and pull it."); } else cold.insert(car);
        getIn(car, 1);
    } else if (playMs() > giveUp) { const int car = target; stopPicking(); target = 0; toast("You set off the alarm."); alarm(car, 100); }
}

static void quit() {
    stopPicking(); target = 0;
    if (const int car = myCar(); car && cold.count(car)) g::SET_VEHICLE_ENGINE_ON(car, true, false, false);      // never leave a car that won't start
}
void breakInStop() { quit(); stuff.clear(); glove = tracked = 0; }
bool atLockedCar() { return target || picking; }
void breakInTick(float dt) {
    static unsigned long long next = 0; static Press quiet, smash;
    stashTick();
    if (const int car = myCar()) {
        stopPicking(); target = 0;
        if (!cold.count(car)) { yours.insert(car); heat(car); inStolen(car); }
        else if (menuOpen() || handsBusy()) g::SET_VEHICLE_ENGINE_ON(car, false, true, true);     // A and D typed in the menu don't count
        else hotwire(car, dt);
        return;
    }
    if (yours.size() > 200) {                  // forget the old ones, never the car you just left
        const int last = g::GET_PLAYERS_LAST_VEHICLE();
        std::erase_if(yours, [last](int car) { return car != last; });
    }
    if (handsBusy() || posed || menuOpen() || (held(25) && !picking) || g::IS_PED_RAGDOLL(me())) return quit();
    const bool pad = onPad();
    const auto pressed = [pad](Press &p, int key, int button) { return p.hit(pad ? g::IS_DISABLED_CONTROL_PRESSED(2, button) || g::IS_CONTROL_PRESSED(2, button) : keyDown(key)); };
    if (picking) {
        if (!g::DOES_ENTITY_EXIST(target) || apart(g::GET_ENTITY_COORDS(me(), false), doorOf(target)) > 2.6f || g::GET_PED_IN_VEHICLE_SEAT(target, -1, false)) return quit();
        optionRow(0.822f, pad ? "B" : "G", "Stop picking");
        if (pressed(smash, 'G', 202)) return quit();
        hudBar("Alarm", (playMs() - began) / 10000.0f);
        return pick(dt);
    }
    if (nowMs() >= next) {
        next = nowMs() + 250;
        const int before = target; target = 0;
        // Gone cars give their numbers to new ones.
        const auto gone = [](int car) { return !g::DOES_ENTITY_EXIST(car); };
        std::erase_if(cold, gone); std::erase_if(yours, gone);
        std::erase_if(hot, [gone](const auto &h) { return gone(h.first); });
        float best = 1.9f;
        if (!g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()))        // never slow a getaway down
        for (int car : closestCars(7)) if (const float d = apart(g::GET_ENTITY_COORDS(me(), false), doorOf(car)); d < best && lockedCar(car)) { best = d; target = car; }
        if (target && target != before) quiet.down = smash.down = true;     // a key already held doesn't count
    }
    if (!target) return;
    if (!g::DOES_ENTITY_EXIST(target)) { target = 0; return; }
    const Tier tier = tierOf(target);
    block({23, 47, 58, 140});
    optionRow(0.822f, pad ? "Y" : "F", tier == Fancy ? "Clone the key" : "Pick the lock");
    if (tier != Fancy) optionRow(0.858f, pad ? "B" : "G", "Smash the window");
    const bool a = pressed(quiet, 'F', 204), b = pressed(smash, 'G', 202);
    if (a) {
        picking = true; dial.start(); began = playMs(); giveUp = began + 10000; seen = false;
        g::SET_ENTITY_HEADING(me(), g::GET_ENTITY_HEADING(target) - 90);
    } else if (b && tier != Fancy) {
        const int car = target;
        cold.insert(car); getIn(car, 7);       // 7: the game smashes the window on its way in
        alarm(car, HARD[tier].alarm);
    }
}
