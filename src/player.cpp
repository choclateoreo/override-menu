#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>

static bool god, neverWanted, superJump, fastRun, endlessRun, fastSwim, ghost, steady, ignored, special;
static bool godApplied, fastApplied, swimApplied, ghostApplied, steadyApplied, ignoredApplied;
static int stars, cash;
static const int CASH[] = {10'000, 100'000, 1'000'000, 10'000'000, 100'000'000};

int me() { return g::PLAYER_PED_ID(); }
int myCar() { return g::IS_PED_IN_ANY_VEHICLE(me(), false) ? g::GET_VEHICLE_PED_IS_IN(me(), false) : 0; }
int dice(int below) { return g::GET_RANDOM_INT_IN_RANGE(0, below); }
float distanceTo(int entity) {
    const Vec3 a = g::GET_ENTITY_COORDS(me(), false), b = g::GET_ENTITY_COORDS(entity, false);
    return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
}
bool loadModel(unsigned hash) {
    if (!g::IS_MODEL_IN_CDIMAGE(hash)) return false;
    g::REQUEST_MODEL(hash);
    for (const auto end = nowMs() + 5000; !g::HAS_MODEL_LOADED(hash);) {
        if (nowMs() > end) return false;
        g::REQUEST_MODEL(hash);
        frame();
    }
    return true;
}
// Collecting every person or car is the slow part, so keep each list for a quarter of a second, and drop far ones first.
static std::vector<int> nearby(const int *all, int n, float radius, int skip) {
    std::vector<int> found;
    const Vec3 a = g::GET_ENTITY_COORDS(me(), false);
    for (int i = 0; i < n; ++i) {
        if (all[i] == skip || !g::DOES_ENTITY_EXIST(all[i])) continue;
        const Vec3 b = g::GET_ENTITY_COORDS(all[i], false);
        const float x = a.x - b.x, y = a.y - b.y, z = a.z - b.z;
        if (x * x + y * y + z * z < radius * radius && !g::IS_ENTITY_A_MISSION_ENTITY(all[i])) found.push_back(all[i]);
    }
    return found;
}
std::vector<int> nearbyPeds(float radius) {
    static int all[512], n = 0;
    static unsigned long long fresh = 0;
    if (nowMs() >= fresh) {
        fresh = nowMs() + 250;
        n = worldGetAllPeds(all, 512);
        if (n <= 1) {                          // the hook can refuse; the game's own list has the closest 32
            unsigned long long close[33] = {32};
            n = std::clamp(g::GET_PED_NEARBY_PEDS(me(), close, -1), 0, 32);
            for (int i = 0; i < n; ++i) all[i] = static_cast<int>(close[i + 1]);
        }
    }
    auto found = nearby(all, n, radius, me());
    std::erase_if(found, [](int ped) { return isMine(ped) || g::IS_PED_DEAD_OR_DYING(ped, true); });
    return found;
}
std::vector<int> bodiesNear(float radius) {
    static int all[512];
    auto found = nearby(all, worldGetAllPeds(all, 512), radius, me());
    std::erase_if(found, [](int ped) { return !g::IS_PED_DEAD_OR_DYING(ped, true); });
    return found;
}
std::vector<int> nearbyCars(float radius) {
    static int all[512], n = 0;
    static unsigned long long fresh = 0;
    if (nowMs() >= fresh) { fresh = nowMs() + 250; n = worldGetAllVehicles(all, 512); }
    return nearby(all, n, radius, myCar());
}

// The game keeps a short list of who and what is closest to you. Much cheaper than collecting everything.
std::vector<int> closestPeds(float radius) {
    unsigned long long close[33] = {32};
    int all[32];
    const int n = std::clamp(g::GET_PED_NEARBY_PEDS(me(), close, -1), 0, 32);
    if (!n) return nearbyPeds(radius);
    for (int i = 0; i < n; ++i) all[i] = static_cast<int>(close[i + 1]);
    auto found = nearby(all, n, radius, me());
    std::erase_if(found, [](int ped) { return isMine(ped) || g::IS_PED_DEAD_OR_DYING(ped, true); });
    return found;
}
std::vector<int> closestCars(float radius) {
    unsigned long long close[17] = {16};
    int all[16];
    const int n = std::clamp(g::GET_PED_NEARBY_VEHICLES(me(), close), 0, 16);
    if (!n) return nearbyCars(radius);
    for (int i = 0; i < n; ++i) all[i] = static_cast<int>(close[i + 1]);
    return nearby(all, n, radius, myCar());
}

static const char *wallet() {
    const unsigned model = g::GET_ENTITY_MODEL(me());
    return model == joaat("player_zero") ? "SP0_TOTAL_CASH" : model == joaat("player_one") ? "SP1_TOTAL_CASH" : model == joaat("player_two") ? "SP2_TOTAL_CASH" : nullptr;
}
int cashNow() {
    int now = 0;
    if (const char *stat = wallet()) g::STAT_GET_INT(joaat(stat), &now, -1);
    return now;
}
bool pay(int change) {
    const char *stat = wallet();
    if (change < 0 && cashNow() < -change) return false;      // nobody pays what they don't have
    if (stat) g::STAT_SET_INT(joaat(stat), static_cast<int>(std::clamp(0LL + cashNow() + change, 0LL, 2'000'000'000LL)), true);
    return stat;
}
static void giveMoney() { toast(pay(CASH[cash]) ? "Money added." : "Only Michael, Franklin and Trevor have a wallet."); }
static void setStars() {
    if (stars && neverWanted) { neverWanted = false; settingsSave(); toast("Never wanted is now off."); }
    if (stars) { g::SET_PLAYER_WANTED_LEVEL(g::PLAYER_ID(), stars, false); g::SET_PLAYER_WANTED_LEVEL_NOW(g::PLAYER_ID(), false); }
    else g::CLEAR_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
}

void playerTick() {
    const int player = g::PLAYER_ID();
    const bool safe = god || chaosProtects();
    if (safe || godApplied) g::SET_PLAYER_INVINCIBLE(player, godApplied = safe);
    if (fastRun || fastApplied) g::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(player, (fastApplied = fastRun) ? 1.49f : 1.0f);
    if (superJump) g::SET_SUPER_JUMP_THIS_FRAME(player);
    if (endlessRun) g::RESET_PLAYER_STAMINA(player);
    if (fastSwim || swimApplied) g::SET_SWIM_MULTIPLIER_FOR_PLAYER(player, (swimApplied = fastSwim) ? 1.49f : 1.0f);
    if (ghost || ghostApplied) g::SET_ENTITY_VISIBLE(me(), !(ghostApplied = ghost), false);
    if (steady || steadyApplied) g::SET_PED_CAN_RAGDOLL(me(), !(steadyApplied = steady));
    if (ignored || ignoredApplied) { ignoredApplied = ignored; g::SET_POLICE_IGNORE_PLAYER(player, ignored); g::SET_EVERYONE_IGNORE_PLAYER(player, ignored); }
    if (special) g::SPECIAL_ABILITY_FILL_METER(player, true, 0);
    if (neverWanted && g::GET_PLAYER_WANTED_LEVEL(player) > 0) g::CLEAR_PLAYER_WANTED_LEVEL(player);
}

Page &playerPage() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Player";
        remember("GodMode", &god); remember("NeverWanted", &neverWanted); remember("SuperJump", &superJump);
        remember("FastRun", &fastRun); remember("EndlessRun", &endlessRun);
        remember("FastSwim", &fastSwim); remember("NoFalling", &steady); remember("Ignored", &ignored); remember("EndlessAbility", &special); session(&ghost);
        p.items = {
            toggle("God mode", "Nothing can hurt you.", &god),
            toggle("Never wanted", "The police forget you right away.", &neverWanted),
            choice("Wanted stars", "Left and right to pick, Enter to set.", &stars, {"0", "1", "2", "3", "4", "5"}, setStars, true),
            toggle("Super jump", "Jump over houses. Best with god mode.", &superJump),
            toggle("Fast run", "Sprint much faster.", &fastRun),
            toggle("Endless sprint", "Never get tired.", &endlessRun),
            toggle("Fast swim", "Swim much faster.", &fastSwim),
            toggle("Never fall over", "Nothing knocks you down.", &steady),
            toggle("Endless special ability", "Slow motion driving, rage and focus never run out.", &special),
            toggle("Invisible", "Nobody can see you, not even you.", &ghost),
            toggle("Everyone ignores you", "Police and people don't react to you.", &ignored),
            action("Fall over", "Just for fun.", [] { g::SET_PED_TO_RAGDOLL(me(), 3000, 3000, 0, false, false, false); }),
            action("Give me a parachute", "For jumping off things.", [] { g::GIVE_WEAPON_TO_PED(me(), joaat("gadget_parachute"), 1, false, false); }),
            action("Heal and armor", "Full health, full armor, clean clothes.", [] {
                g::SET_ENTITY_HEALTH(me(), g::GET_ENTITY_MAX_HEALTH(me()), 0, 0);
                g::SET_PED_ARMOUR(me(), 100);
                g::CLEAR_PED_BLOOD_DAMAGE(me());
            }),
            choice("Add money", "Goes to the character you're playing. Saved with your game.", &cash,
                   {"$10,000", "$100,000", "$1 million", "$10 million", "$100 million"}, giveMoney, true),
        };
        bodyItems(p); modLinks(p, In::Player);
    }
    return p;
}
