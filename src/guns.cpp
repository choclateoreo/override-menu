#include "data.h"
#include "mods.h"
#include "natives.h"
#include <deque>

static bool endlessAmmo, explosive, ammoApplied, fireBullets, punch, grab, aimSlow;
static int special, damage, damageApplied;
static std::deque<int> thrown;
static const char *THROW[] = {"a_c_cow", "a_c_pig", "s_m_y_clown_01"};
enum { None, Teleport, Delete, Launch, CarGun, CowGun, RocketGun, FireworkGun, Boom };

static bool give(const Gun &gun, bool hold) {
    const unsigned hash = joaat(gun.model);
    if (!g::IS_WEAPON_VALID(hash)) return false;
    g::GIVE_WEAPON_TO_PED(me(), hash, 9999, false, hold);
    return true;
}
std::vector<unsigned> gunsOwned() {
    std::vector<unsigned> out;
    for (const Gun &gun : GUNS) if (const unsigned h = joaat(gun.model); g::HAS_PED_GOT_WEAPON(me(), h, false)) out.push_back(h);
    return out;
}
void gunsGive(const std::vector<unsigned> &guns) { for (unsigned h : guns) g::GIVE_WEAPON_TO_PED(me(), h, 500, false, false); }

static bool usable(int e) { return e && g::DOES_ENTITY_EXIST(e) && e != myCar() && !isMine(e) && !g::IS_ENTITY_A_MISSION_ENTITY(e); }
static int aimedAt() { int e = 0; return g::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(g::PLAYER_ID(), &e) && usable(e) ? e : 0; }
static Vec3 ahead(float by) { const Vec3 c = g::GET_GAMEPLAY_CAM_COORD(), d = lookDirection(); return vec(c.x + d.x * by, c.y + d.y * by, c.z + d.z * by); }
static void clearThrown() { for (int e : thrown) if (g::DOES_ENTITY_EXIST(e) && e != myCar()) g::DELETE_ENTITY(&e); thrown.clear(); }
static void hurl(bool car) {
    const unsigned model = joaat(car ? "blista" : THROW[dice(3)]);
    if (!g::HAS_MODEL_LOADED(model)) return g::REQUEST_MODEL(model);
    const Vec3 at = ahead(car ? 9.0f : 6.0f), d = lookDirection();
    const int e = car ? g::CREATE_VEHICLE(model, at.x, at.y, at.z, g::GET_GAMEPLAY_CAM_ROT(2).z, false, false, false) : g::CREATE_PED(28, model, at.x, at.y, at.z, 0, false, false);
    if (!e) return;
    if (!car) g::SET_PED_TO_RAGDOLL(e, 4000, 4000, 0, false, false, false);
    g::SET_ENTITY_VELOCITY(e, d.x * 60, d.y * 60, d.z * 60 + 3);
    thrown.push_back(e);
    if (thrown.size() > 14) { int old = thrown.front(); thrown.pop_front(); if (old != myCar() && g::DOES_ENTITY_EXIST(old)) g::DELETE_ENTITY(&old); }
}
static void specialTick() {
    static unsigned long long next = 0;
    if (!special || nowMs() < next || !g::IS_PED_SHOOTING(me())) return;
    next = nowMs() + 180;
    const int target = aimedAt();
    const Vec3 d = lookDirection();
    Vec3 hit = vec(0, 0, 0);
    const bool landed = g::GET_PED_LAST_WEAPON_IMPACT_COORD(me(), &hit);
    if (special == Teleport && landed) g::SET_ENTITY_COORDS_NO_OFFSET(me(), hit.x - d.x, hit.y - d.y, hit.z + 1, false, false, true);
    if (special == Delete && target) { int e = target; g::SET_ENTITY_AS_MISSION_ENTITY(e, true, true); g::DELETE_ENTITY(&e); }
    if (special == Launch && target) { if (g::IS_ENTITY_A_PED(target)) g::SET_PED_TO_RAGDOLL(target, 5000, 5000, 0, false, false, false); g::SET_ENTITY_VELOCITY(target, d.x * 50, d.y * 50, 35); }
    if (special == CarGun || special == CowGun) hurl(special == CarGun);
    if (special == RocketGun) fireRocket(ahead(4), ahead(200));
    if ((special == FireworkGun || special == Boom) && landed) g::ADD_EXPLOSION(hit.x, hit.y, hit.z, special == Boom ? 29 : 38, 1, true, false, 0.5f, false);
}
static void grabTick() {
    static int held = 0;
    static bool was = false;
    const bool key = grab && !myCar() && g::IS_PLAYER_FREE_AIMING(g::PLAYER_ID()), press = key && holding(51);
    if (held && (!key || !usable(held))) held = 0;
    if (press && !was) { if (held) held = 0; else if ((held = aimedAt()) && g::IS_ENTITY_A_PED(held)) g::SET_PED_TO_RAGDOLL(held, 20000, 20000, 0, false, false, false); }
    was = press;
    if (!held) return;
    const Vec3 want = ahead(11), at = g::GET_ENTITY_COORDS(held, false), d = lookDirection();
    if (g::IS_PED_SHOOTING(me())) { g::SET_ENTITY_VELOCITY(held, d.x * 90, d.y * 90, d.z * 90 + 4); held = 0; }
    else g::SET_ENTITY_VELOCITY(held, (want.x - at.x) * 6, (want.y - at.y) * 6, (want.z - at.z) * 6);
}

void gunTick() {
    const int player = g::PLAYER_ID();
    if (endlessAmmo || ammoApplied) g::SET_PED_INFINITE_AMMO_CLIP(me(), ammoApplied = endlessAmmo);
    if (explosive) g::SET_EXPLOSIVE_AMMO_THIS_FRAME(player);
    if (fireBullets) g::SET_FIRE_AMMO_THIS_FRAME(player);
    if (punch) g::SET_EXPLOSIVE_MELEE_THIS_FRAME(player);
    static const float HURT[] = {1, 2, 5, 50};
    if (damage || damageApplied) { damageApplied = damage; g::SET_PLAYER_WEAPON_DAMAGE_MODIFIER(player, HURT[damage]); g::SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER(player, HURT[damage], true); }
    const bool slowNow = aimSlow && !myCar() && g::IS_PLAYER_FREE_AIMING(player);
    if (slowNow != slowAim) { slowAim = slowNow; applySlowMotion(); }
    specialTick(); grabTick();
}
Page &gunPage() {
    static Page p, one;
    if (p.items.empty()) {
        p.title = "Weapons";
        one.title = "Weapons / Pick one";
        remember("EndlessAmmo", &endlessAmmo); remember("ExplosiveBullets", &explosive); remember("FireBullets", &fireBullets); remember("ExplosivePunch", &punch);
        remember("GravityGun", &grab); remember("AimSlowMotion", &aimSlow);
        whenOff([] { special = damage = 0; clearThrown(); });
        for (const Gun &gun : GUNS) one.items.push_back(action(gun.name, "Enter to take it.", [&gun] {
            if (!give(gun, true)) toast(std::string(gun.name) + " isn't in your game."); }));
        p.items = {
            action("Give all weapons", "Everything, online guns too, with full ammo.", [] {
                int n = 0;
                for (const Gun &gun : GUNS) n += give(gun, false);
                toast(std::to_string(n) + " weapons added." + (oneLongGun() ? " One long gun is on you, the rest are in your trunk." : ""));
            }),
            link("Pick one weapon", "Choose from the full list.", &one),
            choice("Special gun", "What your bullets do. Works with any gun.", &special, {"Off", "Teleport me there", "Delete it", "Launch it", "Shoot cars", "Shoot cows", "Shoot rockets", "Fireworks", "Huge explosion"}, [] {}),
            toggle("Gravity gun", "Aim at a car or person, press E to grab, shoot to throw.", &grab),
            toggle("Infinite ammo", "Never reload.", &endlessAmmo),
            toggle("Explosive bullets", "Every shot explodes. Don't shoot your feet.", &explosive),
            toggle("Fire bullets", "Sets what you hit on fire.", &fireBullets),
            toggle("Explosive punches", "Punch a car and see.", &punch),
            toggle("Slow motion when aiming", "Bullet time, only while you aim.", &aimSlow),
            choice("Damage", "Guns and fists.", &damage, {"Normal", "Double", "5 times", "One hit"}, [] {}),
            action("Remove all weapons", "Empties your weapon wheel.", [] { g::REMOVE_ALL_PED_WEAPONS(me(), true); }),
        };
        modLinks(p, In::Guns);
    }
    return p;
}
