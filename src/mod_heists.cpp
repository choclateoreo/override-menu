// Heists: plan, get in, grab, get out, lay low.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>

namespace {                                    // several of these files use the same names
enum Job { Bank, Truck, Van, Warehouse, Atm };
enum Phase { Off, Go, Break, Grab, Escape, Lay };
struct Spot { float x, y, z; };
static constexpr Spot BANKS[] = {{147, -1045, 29.4f}, {-2962, 482, 15.7f}, {312, -284, 54.2f}, {-352, -54, 49}, {-1212, -336, 37.8f}, {1176, 2711, 38.1f}};
static constexpr Spot ATMS[] = {{147.6f, -1035.8f, 29.3f}, {112.6f, -819.4f, 31.3f}, {-203.8f, -861.4f, 30.3f}, {-56.9f, -1752.1f, 29.4f}};
static constexpr Spot SAFE[] = {{-14, -1442, 31}, {-1150, -1520, 10.6f}, {1973, 3815, 33.4f}};
static constexpr struct { const char *name, *verb; int stars; float take, seconds; } JOBS[] = {
    {"Bank job", "Drill the vault", 2, 60000, 45}, {"Armored truck", "Drill the doors", 2, 40000, 30}, {"Jewelry van", "Drill the doors", 1, 30000, 25},
    {"Warehouse raid", "Open the crates", 1, 80000, 50}, {"ATM crack", "Crack the machine", 1, 1500, 8}};

static int difficulty = 1, crewSize, safeChoice, branch;
static Job job; static Phase phase = Off;
static Stuff stuff; static std::vector<int> guards, crew;
static int truck, goalBlip, turn; static Spot spot; static Dial dial;
static float bag, grabbing, lay; static unsigned long long began, then; static bool spawned, alarmed, loading;

static Vec3 at(const Spot &s) { return vec(s.x, s.y, s.z); }
static void goal(Vec3 where, const char *name, bool route = true) { stuff.unblip(goalBlip); goalBlip = stuff.blip(where, 1, 8, name, route); }
static void stop() {
    if (phase != Off) toast(bag >= 1 ? "You lost the bag." : "The heist is off.");
    phase = Off; ++turn; bag = 0;
    for (int c : crew) if (g::DOES_ENTITY_EXIST(c)) g::REMOVE_PED_FROM_GROUP(c);
    stuff.clear(); crew.clear(); guards.clear(); truck = goalBlip = 0;
}
static void end() { stop(); activityEnd(); }
static void fail(const char *why) { phase = Off; end(); toast(why); }

// Spawning runs frames, so the job can be called off in the middle of it. False when it was.
static bool arm(int ped, const char *gun) {
    g::GIVE_WEAPON_TO_PED(ped, joaat(gun), 500, false, true);
    g::SET_PED_ACCURACY(ped, 15 + difficulty * 12);
    g::SET_PED_ARMOUR(ped, difficulty * 40);
    return true;
}
static bool guard(Vec3 where, const char *model) {
    const int mine = turn, p = stuff.ped(model, where);
    if (mine != turn) { stuff.clear(); return false; }
    if (!p) return true;
    arm(p, difficulty == 2 ? "weapon_carbinerifle" : "weapon_pistol");
    g::SET_PED_RELATIONSHIP_GROUP_HASH(p, joaat("SECURITY_GUARD"));
    stuff.blipOn(p, 1, 1, "Guard"); guards.push_back(p);
    return true;
}
static void hireCrew() {
    const int mine = turn;
    for (int i = 0; i < crewSize; ++i) {
        const Vec3 m = myPlace();
        const int p = stuff.ped("g_m_y_mexgoon_01", vec(m.x + 1.5f + i, m.y - 1.5f, m.z));
        if (mine != turn) return stuff.clear();
        if (!p) continue;
        arm(p, "weapon_smg");
        g::SET_PED_RELATIONSHIP_GROUP_HASH(p, joaat("PLAYER"));
        g::SET_PED_AS_GROUP_MEMBER(p, g::GET_PED_GROUP_INDEX(me()));
        stuff.blipOn(p, 1, 3, "Crew"); crew.push_back(p);
    }
}
static bool spawnTruck() {
    const int mine = turn;
    Vec3 road = spotAway(150, 300); float heading = 0; roadNear(road, &road, &heading);
    truck = stuff.car("stockade", road, heading);
    if (mine != turn) { stuff.clear(); return false; }
    if (!truck) return false;
    for (int seat = -1; seat <= 0; ++seat) {
        if (!guard(road, "s_m_m_armoured_01")) return false;
        if (static_cast<int>(guards.size()) > seat + 1) g::SET_PED_INTO_VEHICLE(guards.back(), truck, seat);
    }
    if (!guards.empty()) g::TASK_VEHICLE_DRIVE_WANDER(guards.front(), truck, 10.0f, 786603);
    goalBlip = stuff.blipOn(truck, 67, 8, "Armored truck");
    return true;
}
static void begin(Job which) {
    if (loading || !activityStart(JOBS[which].name, stop)) return;
    stop();
    job = which; loading = true; spawned = alarmed = false; bag = grabbing = lay = 0; began = then = playMs();
    const int mine = turn;
    if (job == Bank) spot = BANKS[branch];
    else if (job == Van) spot = {-633, -245, 38};
    else if (job == Warehouse) spot = {133, -3092, 5.9f};
    else if (job == Atm) { const Vec3 m = myPlace(); spot = ATMS[0]; for (const Spot &s : ATMS) if (apart(m, at(s)) < apart(m, at(spot))) spot = s; }
    bool ok = true;
    if (job == Truck) ok = spawnTruck();
    else goal(at(spot), JOBS[job].name);
    if (ok && mine == turn) hireCrew();
    loading = false;
    if (mine != turn) return;
    if (!ok) return fail("The truck did not show up.");
    phase = Go;
    toast(job == Truck ? "Stop the truck, then get at the back doors." : "Get to the marked spot.");
}
// Guards and the van only appear once you're close enough for the ground to be there.
static bool populate() {
    spawned = loading = true;
    const int mine = turn;
    if (job == Van) {
        Vec3 road = at(spot); float heading = 0; roadNear(road, &road, &heading);
        const int van = stuff.car("burrito3", road, heading);
        if (mine != turn) stuff.clear();
        else if (van) { const Vec3 back = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(van, 0, -3.5f, 0); spot = {back.x, back.y, back.z}; goal(back, JOBS[job].name, false); }
    }
    const int count = job == Bank ? difficulty : job == Atm ? 0 : 2 + difficulty * 2;
    for (int i = 0; i < count && mine == turn; ++i)
        guard(vec(spot.x + (i % 3 - 1) * 2.5f, spot.y + 3 + i / 3 * 3.0f, spot.z), job == Warehouse ? "s_m_y_blackops_01" : "s_m_m_security_01");
    loading = false;
    return mine == turn;
}
static void alarm() {
    if (alarmed) return;
    alarmed = true;
    for (int p : guards) if (alive(p)) g::TASK_COMBAT_PED(p, me(), 0, 16);
}
static void wanted(int stars) {
    stars = std::min(stars, 5);
    const int player = g::PLAYER_ID();
    if (g::GET_PLAYER_WANTED_LEVEL(player) >= stars) return;
    g::SET_PLAYER_WANTED_LEVEL(player, stars, false); g::SET_PLAYER_WANTED_LEVEL_NOW(player, false);
}
static void mark(Vec3 v) { g::DRAW_MARKER(1, v.x, v.y, v.z - 1, 0, 0, 0, 0, 0, 0, 1.5f, 1.5f, 0.6f, PINK.r, PINK.g, PINK.b, 150, false, false, 2, false, nullptr, nullptr, false); }
static float take() { return JOBS[job].take * (difficulty + 2) / 3.0f * (difficulty == 2 ? 1.5f : 1.0f); }
static void escape() {
    phase = Escape;
    const Vec3 m = myPlace();
    Spot safe = SAFE[safeChoice ? safeChoice - 1 : 0];
    if (!safeChoice) for (const Spot &s : SAFE) if (apart(m, at(s)) < apart(m, at(safe))) safe = s;
    spot = safe; goal(at(safe), "Safe house");
    for (int p : guards) stuff.drop(p);
    guards.clear();
    if (job == Truck && truck) { stuff.letGo(truck); truck = 0; }
    toast("Lose the police, then lay low at the safe house.");
}
static void paid() {
    int helpers = 0;
    for (int c : crew) if (alive(c)) ++helpers;
    const int gross = static_cast<int>(bag), share = gross * helpers / 5, mine = gross - share;
    const bool wallet = pay(mine);
    if (wallet) {
        settingWrite("ModHeistsDone", std::to_string(std::atoi(settingRead("ModHeistsDone").c_str()) + 1));
        settingWrite("ModHeistsEarned", std::to_string(std::atoi(settingRead("ModHeistsEarned").c_str()) + mine));
    }
    phase = Off; bag = 0; end();
    bigText("Heist done", wallet ? money(mine) + (share ? ", crew took " + money(share) : std::string()) : "No wallet to pay into.");
}
static void tick() {
    if (phase == Off || loading) return;
    if (g::IS_PLAYER_BEING_ARRESTED(g::PLAYER_ID(), true)) return fail(bag >= 1 ? "Busted. The bag is gone." : "Busted. The heist is off.");
    const unsigned long long now = playMs();
    const float dt = std::min(0.1f, (now - then) / 1000.0f);
    then = now;
    const Vec3 mine = myPlace();
    Vec3 loot = at(spot);
    if (job == Truck && phase < Escape) {
        if (!g::DOES_ENTITY_EXIST(truck)) return fail("The truck got away.");
        loot = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(truck, 0, -4.5f, 0);
    }
    const float away = apart(mine, loot);
    const bool foot = !myCar();
    const int seconds = static_cast<int>((now - began) / 1000);
    hudLine(phase == Go ? "Get in" : phase == Break ? "Break in" : phase == Grab ? "Grab the cash"
        : phase == Lay ? "Lay low" : g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) ? "Lose the police" : "Reach the safe house", PINK);
    if (bag >= 1) hudLine("Bag " + money(static_cast<int>(bag)));
    hudLine("Time " + clockOf(seconds), GREY);
    if (phase == Go) {
        if (!spawned && job != Truck && away < 120 && !populate()) return;
        if (away < (job == Truck ? 20 : 15)) alarm();
        if (away < 60 && job != Truck) mark(loot);
        if (away < 3 && foot) {
            if (job == Truck && g::GET_ENTITY_SPEED(truck) > 1) hudLine("Stop the truck first.");
            else {
                if (ask(Key::E, JOBS[job].verb)) { phase = Break; dial.start(); alarm(); return; }
                if ((job == Truck || job == Van) && ask(Key::R, "Blow the doors")) {
                    g::ADD_EXPLOSION(loot.x, loot.y, loot.z, 2, 0.5f, true, false, 0.6f, true);
                    if (truck) { g::SET_VEHICLE_DOOR_OPEN(truck, 2, false, false); g::SET_VEHICLE_DOOR_OPEN(truck, 3, false, false); }
                    phase = Grab; alarm(); wanted(JOBS[job].stars + difficulty + 1); return;
                }
            }
        }
        if (ask(Key::G, "Quit the heist")) end();
    } else if (phase == Break) {
        if (away > 4 || !foot || g::IS_PED_RAGDOLL(me()) || ask(Key::G, "Stop")) { phase = Go; return; }
        if (!dial.turn(dt, 0.35f - difficulty * 0.08f, 1.5f, 0.5f, 0.5f)) return;
        click("SELECT");
        if (truck) { g::SET_VEHICLE_DOOR_OPEN(truck, 2, false, false); g::SET_VEHICLE_DOOR_OPEN(truck, 3, false, false); }
        phase = Grab; wanted(JOBS[job].stars + difficulty);
    } else if (phase == Grab) {
        const float full = take();
        if (away < 3.5f && foot) {
            grabbing += dt;
            bag = std::min(full, bag + full * dt / JOBS[job].seconds);
            wanted(JOBS[job].stars + difficulty + static_cast<int>(grabbing / 15));
        } else if (bag >= 1) hudLine("Go back for more, or drive off.", GREY);
        mark(loot);
        hudBar("Bag", bag / full);
        if (bag >= full || (bag >= 1 && away > (foot ? 15 : 6))) escape();
    } else {
        const bool clean = !g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
        if (away < 60) mark(loot);
        if (!clean || away > 6) { phase = Escape; lay = 0; return; }
        phase = Lay; lay += dt;
        hudBar("Laying low", lay / 8);
        if (lay >= 8) paid();
    }
}
static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Heists";
        rememberNumber("ModHeistsDifficulty", &difficulty, 3);
        rememberNumber("ModHeistsCrew", &crewSize, 3);
        rememberNumber("ModHeistsSafeHouse", &safeChoice, 4);
        p.items = {
            choice("Difficulty", "More guards, more stars, more money.", &difficulty, {"Easy", "Normal", "Hard"}, [] {}),
            choice("Crew", "Armed helpers. Each takes a fifth.", &crewSize, {"Alone", "One", "Two"}, [] {}),
            choice("Safe house", "Where you lay low to get paid.", &safeChoice, {"Nearest", "Strawberry", "Vespucci", "Sandy Shores"}, [] {}),
            choice("Rob a bank", "Pick a branch, then press Enter.", &branch,
                {"Legion Square", "Ocean Highway", "Hawick Avenue", "Burton", "Del Perro", "Route 68"}, [] { begin(Bank); }, true),
            action("Armored truck", "Stop it, open the back and grab the bags.", [] { begin(Truck); }),
            action("Jewelry van", "Armed guards watch it in Rockford Hills.", [] { begin(Van); }),
            action("Warehouse raid", "A big take at the docks, well guarded.", [] { begin(Warehouse); }),
            action("Crack an ATM", "A small, quick job at the nearest machine.", [] { begin(Atm); }),
            action("Quit the heist", "Ends the heist. The bag is lost.", [] { if (phase != Off) end(); else toast("No heist is running."); }),
            action("Heist record", "Jobs done and money earned.", [] {
                toast("Heists done " + std::to_string(std::atoi(settingRead("ModHeistsDone").c_str())) + ", earned " + money(std::atoi(settingRead("ModHeistsEarned").c_str())) + "."); }),
        };
    }
    return p;
}
}
const Mod heistsMod = {"Heists", "Banks, armored trucks and big jobs.", In::Fun, page, tick, stop};
