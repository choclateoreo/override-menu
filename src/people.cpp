// The People page: bodyguards, street fights, zombies, gang wars, pets, and making everyone do silly things.
#include "features.h"
#include "natives.h"
#include <algorithm>
#include <map>

static const unsigned RED = joaat("OVERRIDE_RED"), BLUE = joaat("OVERRIDE_BLUE"), MOB = joaat("OVERRIDE_MOB");
static constexpr size_t MOST_FIGHTERS = 28, MOST_SPAWNED = 24;
struct Fighter { unsigned team, was; int target; unsigned long long next; bool ours; };
static std::map<int, Fighter> fighters;
static std::vector<int> guards, spawned;
static int crowd, arms, guardKind, guardGun;
static unsigned long long brawlEnds;

static const char *const ARMS[][3] = {{nullptr, nullptr, nullptr}, {"weapon_bat", "weapon_knife", "weapon_crowbar"}, {"weapon_pistol", "weapon_combatpistol", "weapon_snspistol"},
    {"weapon_carbinerifle", "weapon_smg", "weapon_pumpshotgun"}, {"weapon_rpg", "weapon_rpg", "weapon_rpg"}, {"weapon_snowball", "weapon_snowball", "weapon_snowball"}};
static const struct { const char *name, *model; } GUARDS[] = {{"Soldier", "s_m_y_blackops_01"}, {"SWAT", "s_m_y_swat_01"}, {"Clown", "s_m_y_clown_01"},
    {"Alien", "s_m_m_movalien_01"}, {"Bigfoot", "ig_orleans"}, {"Juggernaut", "u_m_y_juggernaut_01"}, {"Astronaut", "s_m_m_movspace_01"}};
static const char *GUARD_GUNS[] = {"weapon_carbinerifle", "weapon_minigun", "weapon_rpg", "weapon_pumpshotgun", "weapon_bat"};

bool isMine(int ped) {
    return ped == me() || std::find(guards.begin(), guards.end(), ped) != guards.end();
}
static void teams() {
    int unused = 0;
    g::ADD_RELATIONSHIP_GROUP("OVERRIDE_RED", &unused); g::ADD_RELATIONSHIP_GROUP("OVERRIDE_BLUE", &unused); g::ADD_RELATIONSHIP_GROUP("OVERRIDE_MOB", &unused);
    const unsigned player = g::GET_PED_RELATIONSHIP_GROUP_HASH(me());
    const auto hate = [](unsigned a, unsigned b) { g::SET_RELATIONSHIP_BETWEEN_GROUPS(5, a, b); g::SET_RELATIONSHIP_BETWEEN_GROUPS(5, b, a); };
    hate(RED, BLUE); hate(MOB, player); hate(MOB, joaat("CIVMALE")); hate(MOB, joaat("CIVFEMALE"));
}
static void order(int ped, Fighter &f) {
    f.next = nowMs() + 2500;
    if (g::IS_PED_IN_ANY_VEHICLE(ped, false)) { g::TASK_LEAVE_ANY_VEHICLE(ped, 0, 256); f.next = nowMs() + 1500; return; }
    f.target = 0;
    if (f.team == MOB) f.target = me();
    else {                                      // the closest living enemy
        const Vec3 a = g::GET_ENTITY_COORDS(ped, false);
        float best = 1e9f;
        for (const auto &[other, o] : fighters) {
            if (o.team == f.team || o.team == MOB || !g::DOES_ENTITY_EXIST(other) || g::IS_PED_DEAD_OR_DYING(other, true)) continue;
            const Vec3 b = g::GET_ENTITY_COORDS(other, false);
            const float d = (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z);
            if (d < best) { best = d; f.target = other; }
        }
    }
    if (!f.target) return;
    g::TASK_COMBAT_PED(ped, f.target, 0, 16);
    g::SET_PED_KEEP_TASK(ped, true);
}
static void enlist(int ped, unsigned team, int weapon, bool ours) {
    if (fighters.count(ped) || fighters.size() >= MOST_FIGHTERS) return;
    fighters[ped] = {team, static_cast<unsigned>(g::GET_PED_RELATIONSHIP_GROUP_HASH(ped)), 0, 0, ours};
    g::SET_PED_RELATIONSHIP_GROUP_HASH(ped, team);          // people on the same team refuse to fight, so split them first
    g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped, true);
    g::SET_PED_FLEE_ATTRIBUTES(ped, 0, false);
    for (int yes : {5, 46}) g::SET_PED_COMBAT_ATTRIBUTES(ped, yes, true);     // always fight, even against guns
    g::SET_PED_COMBAT_ATTRIBUTES(ped, 17, false);                             // never run away
    g::SET_PED_CONFIG_FLAG(ped, 140, true);                                   // may attack friends
    g::SET_PED_COMBAT_ABILITY(ped, 2); g::SET_PED_COMBAT_MOVEMENT(ped, 2); g::SET_PED_ALERTNESS(ped, 3);
    if (const char *gun = ARMS[weapon][dice(3)]) g::GIVE_WEAPON_TO_PED(ped, joaat(gun), 500, false, true);
}
static void standDown(int ped, const Fighter &f) {
    if (!g::DOES_ENTITY_EXIST(ped) || f.ours) return;
    g::SET_PED_RELATIONSHIP_GROUP_HASH(ped, f.was);
    g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped, false);
    if (!g::IS_PED_DEAD_OR_DYING(ped, true)) { g::REMOVE_ALL_PED_WEAPONS(ped, true); g::CLEAR_PED_TASKS(ped); g::RESET_PED_MOVEMENT_CLIPSET(ped, 0.5f); }
}
static void calm(bool everyone) {
    for (auto it = fighters.begin(); it != fighters.end();) {
        if (it->second.ours && !everyone) { ++it; continue; }
        standDown(it->first, it->second);
        it = fighters.erase(it);
    }
}
static void crowdChanged() { calm(false); if (crowd || brawlEnds) teams(); }
void brawl(int ms) { brawlEnds = ms ? nowMs() + ms : 0; crowdChanged(); }

static void crowdTick() {
    static unsigned long long next = 0;
    if (nowMs() < next) return;
    next = nowMs() + 500;
    if (brawlEnds && nowMs() > brawlEnds) { brawlEnds = 0; if (!crowd) calm(false); }
    for (auto it = fighters.begin(); it != fighters.end();) {
        const int ped = it->first;
        if (g::DOES_ENTITY_EXIST(ped) && !g::IS_PED_DEAD_OR_DYING(ped, true) && distanceTo(ped) < 110) { ++it; continue; }
        standDown(ped, it->second);
        it = fighters.erase(it);
    }
    const int mode = crowd ? crowd : brawlEnds ? 1 : 0;
    if (mode) {
        const auto people = nearbyPeds(55);
        static int counted = -1;
        if (const int n = static_cast<int>(people.size()); n != counted) settingWrite("PeopleNearby", std::to_string(counted = n));   // so a problem can be seen from outside the game
        int reds = 0, blues = 0;
        for (const auto &[ped, f] : fighters) { reds += f.team == RED; blues += f.team == BLUE; }
        for (int ped : people) {
            if (fighters.count(ped) || !g::IS_PED_HUMAN(ped)) continue;
            if (mode == 1) { const bool red = reds <= blues; (red ? reds : blues)++; enlist(ped, red ? RED : BLUE, arms, false); }
            else enlist(ped, MOB, mode == 3 ? 0 : arms, false);
            if (mode == 3) {
                g::APPLY_PED_DAMAGE_PACK(ped, "BigHitByVehicle", 0, 1);
                if (g::HAS_CLIP_SET_LOADED("move_m@drunk@verydrunk")) g::SET_PED_MOVEMENT_CLIPSET(ped, "move_m@drunk@verydrunk", 1.0f);
                else g::REQUEST_CLIP_SET("move_m@drunk@verydrunk");
            }
        }
    }
    for (auto &[ped, f] : fighters) {
        const bool lost = !f.target || !g::DOES_ENTITY_EXIST(f.target) || g::IS_PED_DEAD_OR_DYING(f.target, true);
        if (nowMs() >= f.next && (lost || !g::IS_PED_IN_COMBAT(ped, 0))) order(ped, f);
    }
}

static int keep(int ped) {
    if (!ped) return 0;
    spawned.push_back(ped);
    if (spawned.size() > MOST_SPAWNED) { int old = spawned.front(); spawned.erase(spawned.begin()); fighters.erase(old); if (g::DOES_ENTITY_EXIST(old)) g::DELETE_ENTITY(&old); }
    return ped;
}
int spawnPerson(const char *name, float side, float ahead) {
    const unsigned model = joaat(name);
    if (!loadModel(model)) { toast("That one isn't in your game."); return 0; }
    const Vec3 at = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), side, ahead, 0);
    const int ped = keep(g::CREATE_PED(26, model, at.x, at.y, at.z, g::GET_ENTITY_HEADING(me()) + 180, false, false));
    g::SET_MODEL_AS_NO_LONGER_NEEDED(model);
    return ped;
}
static void clearSpawned() {
    for (int ped : spawned) { fighters.erase(ped); if (g::DOES_ENTITY_EXIST(ped)) g::DELETE_ENTITY(&ped); }
    spawned.clear();
}
static void gangWar() {
    teams();
    for (int i = 0; i < 6; ++i) {
        if (const int p = spawnPerson("g_m_y_ballaeast_01", i * 2.0f - 5, 12)) enlist(p, RED, arms ? arms : 2, true);
        if (const int p = spawnPerson("g_m_y_famca_01", i * 2.0f - 5, 30)) enlist(p, BLUE, arms ? arms : 2, true);
    }
}
static void addCrowd() {
    for (int i = 0; i < 10; ++i) {
        const Vec3 at = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), dice(16) - 8.0f, 6.0f + dice(14), 0);
        int ped = g::CREATE_RANDOM_PED(at.x, at.y, at.z);
        if (!ped) continue;
        g::TASK_WANDER_STANDARD(ped, 10, 10);
        g::SET_PED_AS_NO_LONGER_NEEDED(&ped);                // from here on they're ordinary pedestrians
    }
}
static void follow(int ped) {
    g::SET_PED_AS_GROUP_MEMBER(ped, g::GET_PLAYER_GROUP(g::PLAYER_ID()));
    g::SET_PED_NEVER_LEAVES_GROUP(ped, true);
    g::SET_PED_CAN_TELEPORT_TO_GROUP_LEADER(ped, g::GET_PLAYER_GROUP(g::PLAYER_ID()), true);
    g::SET_PED_RELATIONSHIP_GROUP_HASH(ped, g::GET_PED_RELATIONSHIP_GROUP_HASH(me()));
}
static void addGuard() {
    if (guards.size() >= 7) return toast("Seven is the most you can have.");
    const unsigned model = joaat(GUARDS[guardKind].model);
    if (!loadModel(model)) return toast("Couldn't load that bodyguard.");
    const Vec3 at = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), static_cast<float>(guards.size()) - 2.5f, -2.0f, 0);
    const int ped = g::CREATE_PED(26, model, at.x, at.y, at.z, g::GET_ENTITY_HEADING(me()), false, false);
    g::SET_MODEL_AS_NO_LONGER_NEEDED(model);
    if (!ped) return toast("Couldn't make a bodyguard here.");
    follow(ped);
    g::SET_PED_MAX_HEALTH(ped, 500); g::SET_ENTITY_HEALTH(ped, 500, 0, 0); g::SET_PED_ARMOUR(ped, 100);
    g::SET_PED_ACCURACY(ped, 60); g::SET_PED_COMBAT_ABILITY(ped, 2);
    for (int yes : {5, 46}) g::SET_PED_COMBAT_ATTRIBUTES(ped, yes, true);
    g::GIVE_WEAPON_TO_PED(ped, joaat(GUARD_GUNS[guardGun]), 9999, false, true);
    guards.push_back(ped);
}
static void dismissGuards() {
    for (int ped : guards) if (g::DOES_ENTITY_EXIST(ped)) g::DELETE_ENTITY(&ped);
    guards.clear();
}

static const struct Move { const char *name, *scenario; } MOVES[] = {{"Cheer", "WORLD_HUMAN_CHEERING"}, {"Party", "WORLD_HUMAN_PARTYING"}, {"Flex", "WORLD_HUMAN_MUSCLE_FLEX"},
    {"Push-ups", "WORLD_HUMAN_PUSH_UPS"}, {"Sit-ups", "WORLD_HUMAN_SIT_UPS"}, {"Yoga", "WORLD_HUMAN_YOGA"}, {"Film with phone", "WORLD_HUMAN_MOBILE_FILM_SHOCKING"},
    {"Play music", "WORLD_HUMAN_MUSICIAN"}, {"Jog in place", "WORLD_HUMAN_JOG_STANDING"}, {"Sunbathe", "WORLD_HUMAN_SUNBATHE"}, {"Statue", "WORLD_HUMAN_HUMAN_STATUE"}};
static int everyone;
static void everyoneDoes() {
    const int moves = static_cast<int>(std::size(MOVES));
    for (int ped : nearbyPeds(45)) {
        if (!g::IS_PED_HUMAN(ped) || g::IS_PED_IN_ANY_VEHICLE(ped, false)) continue;
        if (everyone < moves) { g::CLEAR_PED_TASKS(ped); g::TASK_START_SCENARIO_IN_PLACE(ped, MOVES[everyone].scenario, 0, true); }
        else if (everyone == moves) g::TASK_HANDS_UP(ped, 8000, me(), -1, false);
        else if (everyone == moves + 1) g::TASK_SMART_FLEE_PED(ped, me(), 120, 15000, false, false);
        else if (everyone == moves + 2) g::SET_PED_TO_RAGDOLL(ped, 4000, 4000, 0, false, false, false);
        else g::SET_ENTITY_VELOCITY(ped, 0, 0, 25);
    }
}
Page &movesPage() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Player / Moves";
        p.items.push_back(action("Stop", "Back to normal.", [] { g::CLEAR_PED_TASKS(me()); }));
        for (const Move &m : MOVES) p.items.push_back(action(m.name, "Pick Stop when you're done.", [&m] {
            if (myCar()) return toast("Get out of the car first.");
            g::CLEAR_PED_TASKS(me()); g::TASK_START_SCENARIO_IN_PLACE(me(), m.scenario, 0, true); }));
    }
    return p;
}

bool peopleAreFighting() { return crowd || !fighters.empty(); }
void peopleTick() {
    std::erase_if(guards, [](int ped) { return !g::DOES_ENTITY_EXIST(ped) || g::IS_PED_DEAD_OR_DYING(ped, true); });
    std::erase_if(spawned, [](int ped) { return !g::DOES_ENTITY_EXIST(ped); });
    crowdTick();
}
Page &peoplePage() {
    static Page p, pets, others;
    if (p.items.empty()) {
        p.title = "People"; pets.title = "People / Pets"; others.title = "People / Spawn someone";
        whenOff([] { crowd = 0; brawlEnds = 0; calm(true); dismissGuards(); clearSpawned(); });
        std::vector<std::string> kinds, todo;
        for (const auto &k : GUARDS) kinds.push_back(k.name);
        for (const Move &m : MOVES) todo.push_back(m.name);
        for (const char *extra_ : {"Hands up", "Run away", "Fall over", "Fly up"}) todo.push_back(extra_);
        for (const Who &w : WHO) {
            others.items.push_back(action(w.name, "Enter to add one in front of you.", [&w] { spawnPerson(w.model, 0, 4); }));
            if (w.pet) pets.items.push_back(action(w.name, "Follows you everywhere.", [&w] { if (const int ped = spawnPerson(w.model, 1, 2)) follow(ped); }));
        }
        p.items = {
            choice("Street fight", "People nearby start fighting right away.", &crowd, {"Off", "Each other", "You", "Zombies"}, crowdChanged),
            choice("Fighters use", "Changes the next people who join.", &arms, {"Fists", "Bats and knives", "Pistols", "Big guns", "Rockets", "Snowballs"}, [] { crowdChanged(); }),
            action("Gang war", "Two gangs show up and shoot it out.", gangWar),
            action("Add a crowd", "Ten more people. Good for fights in empty places.", addCrowd),
            choice("Everyone nearby", "Left and right to pick, Enter to do it.", &everyone, todo, everyoneDoes, true),
            action("Add a bodyguard", "Follows you and shoots back. Up to seven.", addGuard),
            choice("Bodyguard type", "Changes the next one you add.", &guardKind, kinds, [] {}),
            choice("Bodyguard gun", "Changes the next one you add.", &guardGun, {"Rifle", "Minigun", "Rockets", "Shotgun", "Bat"}, [] {}),
            action("Send bodyguards away", "Removes all of them.", dismissGuards),
            link("Pets", "Animals that follow you.", &pets),
            link("Spawn someone", "Animals, aliens, heroes and more.", &others),
            action("Remove everyone I added", "Pets, gangs and people you spawned.", clearSpawned),
        };
        lifeItems(p);
    }
    return p;
}
