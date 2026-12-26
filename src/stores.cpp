// GTA 6 mode: store robberies. The story already has its own: aim at the clerk and they fill a bag. This only adds to it, and never gives its clerk orders.
#include "mods.h"
#include "natives.h"
#include "six.h"
#include <algorithm>
#include <iterator>

static constexpr struct { float x, y, z, sx, sy, sz; } STORES[] = {       // the clerk, then the safe out back (0: none)
    {-705.8f, -913, 19.2f, -709.7f, -904.2f, 19.2f}, {-46.1f, -1757.7f, 29.4f, -43.4f, -1748.3f, 29.4f}, {1164.9f, -322.1f, 69.2f, 1159.5f, -314.1f, 69.2f}, {1698.4f, 4922.3f, 42.1f, 0, 0, 0},
    {-1820.3f, 794.9f, 138.1f, -1829.3f, 798.8f, 138.2f}, {1165.3f, 2711.1f, 38.2f, 1169.3f, 2717.8f, 37.2f}, {-2966.1f, 391.5f, 15, -2959.6f, 387.1f, 14}, {-1221.3f, -908.2f, 12.3f, -1220.9f, -916.1f, 11.3f},
    {1134, -983.1f, 46.4f, 1126.8f, -980.1f, 45.4f}, {-1486.5f, -377.4f, 40.2f, -1478.9f, -375.5f, 39.2f}, {-3244, 999.8f, 12.9f, -3250, 1004.4f, 12.8f}, {-3040.5f, 583.7f, 7.9f, -3047.9f, 585.6f, 7.9f},
    {549.7f, 2669.7f, 42.2f, 546.4f, 2662.8f, 42.2f}, {2555.5f, 380.5f, 108.6f, 0, 0, 0}, {2676.4f, 3279.9f, 55.3f, 2672.7f, 3286.6f, 55.2f}, {1728.3f, 6416.9f, 35.1f, 1734.8f, 6420.8f, 35},
    {1958.9f, 3741.3f, 32.4f, 1959.3f, 3748.9f, 32.3f}, {24.1f, -1345.6f, 29.5f, 28.2f, -1339.1f, 29.5f}, {372.6f, 328.2f, 103.6f, 378.2f, 333.4f, 103.6f}};
static int here = -1, clerk; static float panic; static bool robbing, called, quietly; static unsigned long long started, shouted, emptied[std::size(STORES)], robbed[std::size(STORES)], loot;
static int visits[std::size(STORES)];
static Dial dial; static int turns; static bool cracking; static Vec3 from;

bool inStore() { return here >= 0 && (robbing || called); }
static void leave() { if (cracking) { cracking = false; g::CLEAR_PED_TASKS(me()); } robbing = called = false; here = -1; clerk = 0; }
void storeStop() { leave(); loot = 0; }
static void getaway(Vec3 mine) { from = mine; loot = playMs() + 300000; }      // five minutes to get well away, with no stars
// Customers get out of the way. The clerk and story people are left alone.
static void customers() {
    int n = 0;
    for (int ped : nearbyPeds(12)) {
        if (ped == clerk || !alive(ped) || g::GET_ENTITY_MODEL(ped) == joaat("mp_m_shopkeep_01")) continue;
        if (n++ % 2) g::TASK_SMART_FLEE_PED(ped, me(), 80, -1, false, false);
        else g::TASK_COWER(ped, 15000);
    }
}
static void safeTick(float dt, Vec3 mine) {
    const auto &s = STORES[here];
    static Press go;
    if (!s.sx || apart(mine, vec(s.sx, s.sy, s.sz)) > 9) return;
    if (playMs() < emptied[here]) { if (apart(mine, vec(s.sx, s.sy, s.sz)) < 2.2f) hudLine("The safe is empty for now.", GREY); return; }
    if (!cracking) {
        g::DRAW_MARKER(0, s.sx, s.sy, s.sz + 0.6f, 0, 0, 0, 0, 0, 0, 0.25f, 0.25f, 0.25f, PINK.r, PINK.g, PINK.b, 200, true, true, 2, false, nullptr, nullptr, false);
        if (apart(mine, vec(s.sx, s.sy, s.sz)) > 2.2f) return;
        if (g::IS_PED_ARMED(me(), 4)) return hudLine("Put your gun away to crack the safe.");
        block({38, 46, 51});
        optionRow(0.858f, onPad() ? "A" : "E", "Crack the safe");
        if (go.hit(onPad() ? g::IS_CONTROL_PRESSED(2, 201) || g::IS_DISABLED_CONTROL_PRESSED(2, 201) : keyDown('E'))) { cracking = true; turns = 0; dial.start(); }
        return;
    }
    if (apart(mine, vec(s.sx, s.sy, s.sz)) > 3 || g::IS_PED_RAGDOLL(me())) { cracking = false; g::CLEAR_PED_TASKS(me()); return; }
    block({47, 58});
    optionRow(0.858f, onPad() ? "B" : "G", "Leave the safe");     // the dial holds your feet, so there has to be a way out
    if (onPad() ? g::IS_CONTROL_PRESSED(2, 202) || g::IS_DISABLED_CONTROL_PRESSED(2, 202) : keyDown('G')) { cracking = false; g::CLEAR_PED_TASKS(me()); return; }
    if (!g::IS_ENTITY_PLAYING_ANIM(me(), "mini@safe_cracking", "dial_turn_clock_normal", 3)) play(me(), "mini@safe_cracking", "dial_turn_clock_normal", 1);
    drawText("Number " + std::to_string(turns + 1) + " of 3", 0.5f, 0.36f, 0.45f, 4, 255, 255, 255, 255, 1);
    if (!dial.turn(dt, 0.2f, 1.0f, 0.5f, 0.5f)) return;
    click("SELECT");
    if (++turns < 3) return dial.start();
    cracking = false; g::CLEAR_PED_TASKS(me());
    emptied[here] = playMs() + 96 * 60000;      // two days in the game
    int cash = 500 + dice(1001);
    if (here == 4 || here == 10 || here == 18) cash += 500;      // the richer parts of town
    if (quietly) cash += cash / 4;
    getaway(mine);
    if (!pay(cash)) return toast("There's nowhere to put the money.");
    toast("Safe: $" + std::to_string(cash) + (quietly ? ". Nobody raised the alarm." : "."));
}
void storeTick(float dt) {
    static unsigned long long next = 0; static Press shout;
    const Vec3 mine = g::GET_ENTITY_COORDS(me(), false);
    if (nowMs() >= next) {
        next = nowMs() + 400;
        if (loot && playMs() > loot) loot = 0;
        if (loot && apart(mine, from) > 250 && !g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID())) { loot = 0; if (pay(500)) toast("Clean getaway: $500."); }
        int found = -1;
        for (int i = 0; i < static_cast<int>(std::size(STORES)); ++i) if (apart(mine, vec(STORES[i].x, STORES[i].y, STORES[i].z)) < 16) found = i;
        if (found != here) {
            leave(); here = found; quietly = false;
            if (here >= 0 && playMs() < robbed[here]) toast("The clerk remembers you, and stays near the button.");
            else if (here >= 0 && ++visits[here] == 3) toast("The clerk knows you as a regular now.");
        }
        clerk = 0;
        if (here >= 0) {
            static int all[256];
            const unsigned model = joaat("mp_m_shopkeep_01");
            for (int i = 0, n = worldGetAllPeds(all, 256); i < n && !clerk; ++i)
                if (g::DOES_ENTITY_EXIST(all[i]) && g::GET_ENTITY_MODEL(all[i]) == model && distanceTo(all[i]) < 20 && !g::IS_PED_DEAD_OR_DYING(all[i], true)) clerk = all[i];
        }
    }
    if (here < 0 || myCar() || menuOpen() || handsBusy()) return;
    const bool there = clerk && g::DOES_ENTITY_EXIST(clerk) && g::IS_PED_ARMED(me(), 6);
    const bool fired = there && !called && g::IS_PED_SHOOTING(me()) && distanceTo(clerk) < 10;
    const bool on = there && (fired || g::IS_PLAYER_FREE_AIMING_AT_ENTITY(g::PLAYER_ID(), clerk));
    if (on && !robbing && !called) { robbing = true; panic = fired ? 0.4f : playMs() < robbed[here] ? 0.3f : 0.0f; robbed[here] = playMs() + 48 * 60000; started = playMs(); quietly = false; customers(); toast("Keep your aim on the clerk while the bag fills."); }
    if (robbing) {
        if (!clerk || playMs() - started > 26000) { robbing = false; called = true; quietly = clerk != 0; if (quietly) getaway(mine); if (STORES[here].sx) toast("There's a safe out back."); }      // the bag takes about 20 seconds
        else {
            panic += dt / (on ? 8.0f : 4.0f);  // faster when you look away
            block({45, 47, 58, 140});
            optionRow(0.858f, onPad() ? "B" : "G", "Shout at them");
            if (shout.hit(onPad() ? g::IS_CONTROL_PRESSED(2, 202) || g::IS_DISABLED_CONTROL_PRESSED(2, 202) : keyDown('G')) && playMs() > shouted) {
                shouted = playMs() + 2500; panic = std::max(0.0f, panic - 0.55f);
                say(me(), "GENERIC_INSULT_HIGH", "GENERIC_INSULT_MED", "SPEECH_PARAMS_FORCE_SHOUTED"); say(clerk, "SHOP_REACT_TO_SHOUT", "GUN_BEG");
            }
            hudBar("Bag", (playMs() - started) / 26000.0f, WHITE);
            hudBar("Panic button", std::min(1.0f, panic));
            if (panic >= 1) { robbing = false; called = true; toast("The clerk hit the panic button."); say(clerk, "PHONE_CALL_COPS", "GENERIC_FRIGHTENED_HIGH"); crime(2, true); }
        }
        return;
    }
    if (called) safeTick(dt, mine);
}
