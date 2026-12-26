// Gadgets: spy and army toys. One choice picks what aim-and-press does, the rest work straight from their row.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>

namespace {                                    // several of these files use the same names
enum Cool { STRIKE, LASER, TURRET, STICKY, HELI, DRONE, SMOKE, SUPPLY, SHIELD, EMP, DECOY, MINES, COOLS };
static constexpr struct { const char *name; int seconds; } KIT[COOLS] = {{"Airstrike", 30}, {"Sky laser", 25}, {"Auto turret", 5}, {"Sticky charge", 1}, {"Attack helicopter", 120},
    {"Guard drone", 90}, {"Smoke screen", 45}, {"Supply drop", 90}, {"Shield bubble", 40}, {"EMP blast", 30}, {"Decoy", 60}, {"Mine layer", 45}};
static unsigned long long ready[COOLS];
static int gadget; static bool noWait;
static Stuff stuff; static int generation;     // stop() bumps it, so a slow spawn knows it was called off

struct Turret { int id; Vec3 at; unsigned long long until; };
struct Charge { int on; Vec3 at; };            // on: what it's stuck to, 0 for the ground
struct Mine { Vec3 at; unsigned long long armed, until; };
static std::vector<Turret> turrets; static std::vector<Charge> charges; static std::vector<Mine> mines; static std::vector<int> foes, stalled;
static Vec3 strikeAt, strikeWay, dropAt, droneAt;
static int plane, strikeStep, heli, pilot, crate, chute, decoy, pinkBlip, heliBlip;
static unsigned long long strikeFrom, laserUntil, heliUntil, droneUntil, shieldUntil, empUntil, decoyUntil, layUntil, dropUntil;
static unsigned long long nextFoes, nextShot, nextBurn, nextPush, nextMine, nextCheck;

static void note(const char *text) { toast(text); }
static void stallOff() {
    for (const int c : stalled) if (g::DOES_ENTITY_EXIST(c)) {
        g::SET_VEHICLE_UNDRIVEABLE(c, false);
        if (!g::IS_VEHICLE_SEAT_FREE(c, -1, false)) g::SET_VEHICLE_ENGINE_ON(c, true, false, false);      // parked ones stay off
    }
    stalled.clear(); empUntil = 0;
}
static void shieldOff() { if (shieldUntil) g::SET_ENTITY_PROOFS(me(), false, false, false, false, false, false, false, false); shieldUntil = 0; }
static void decoyOff() { if (decoyUntil) g::SET_POLICE_IGNORE_PLAYER(g::PLAYER_ID(), false); decoyUntil = 0; stuff.drop(decoy); decoy = 0; }
static void stop() {
    ++generation;
    stallOff(); shieldOff(); decoyOff(); stuff.clear();
    turrets.clear(); charges.clear(); mines.clear(); foes.clear();
    plane = heli = pilot = crate = chute = decoy = pinkBlip = heliBlip = strikeStep = 0;
    strikeFrom = laserUntil = heliUntil = droneUntil = layUntil = dropUntil = 0;
    std::fill(std::begin(ready), std::end(ready), 0);
}

static bool may(Cool c) {
    if (g::GET_MISSION_FLAG() || chaosLeft() || g::IS_CUTSCENE_PLAYING() || g::IS_PLAYER_DEAD(g::PLAYER_ID())) { note("Not right now."); return false; }
    if (!noWait && playMs() < ready[c]) { toast(std::string(KIT[c].name) + " isn't ready yet."); return false; }
    return true;
}
static void used(Cool c) { ready[c] = playMs() + KIT[c].seconds * 1000ull; }

// Where the camera looks: walk along the view until it meets the ground.
static Vec3 lookPoint() {
    const Vec3 eye = g::GET_GAMEPLAY_CAM_COORD(), way = lookDirection();
    Vec3 at = eye;
    for (float d = 4; d <= 120; d += 4) {
        at = vec(eye.x + way.x * d, eye.y + way.y * d, eye.z + way.z * d);
        float z = 0;
        if (g::GET_GROUND_Z_FOR_3D_COORD(at.x, at.y, at.z + 3, &z, false, false) && at.z <= z) { at.z = z; break; }
    }
    return at;
}
static void mark(int type, Vec3 at, float wide, float tall, int alpha = 180) {
    g::DRAW_MARKER(type, at.x, at.y, at.z, 0, 0, 0, 0, 0, 0, wide, wide, tall, PINK.r, PINK.g, PINK.b, alpha, false, false, 2, false, nullptr, nullptr, false);
}
static void shoot(Vec3 from, int target) {
    const unsigned gun = joaat("weapon_carbinerifle");
    if (!g::HAS_WEAPON_ASSET_LOADED(gun)) return g::REQUEST_WEAPON_ASSET(gun, 31, 0);
    const Vec3 to = g::GET_ENTITY_COORDS(target, false);
    g::SHOOT_SINGLE_BULLET_BETWEEN_COORDS(from.x, from.y, from.z, to.x, to.y, to.z + 0.3f, 30, true, gun, me(), true, false, 300.0f);
}
// The nearest one fighting you that can be seen from there. Nobody else is ever a target.
static int foeFrom(int eyes, Vec3 from, float reach) {
    int best = 0;
    for (const int p : foes) {
        if (!alive(p)) continue;
        const float d = apart(from, g::GET_ENTITY_COORDS(p, false));
        if (d < reach && g::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(eyes, p, 17)) { best = p; reach = d; }
    }
    return best;
}

static void airstrike() {
    if (!may(STRIKE)) return;
    if (strikeFrom) return note("A plane is already on the way.");
    const Vec3 at = lookPoint(), mine = myPlace();
    if (apart(at, mine) < 25) return note("Too close. Look farther away.");
    Vec3 way = lookDirection(); const float flat = std::max(0.1f, std::hypot(way.x, way.y));
    strikeAt = at; strikeWay = vec(way.x / flat, way.y / flat, 0);
    used(STRIKE); strikeFrom = playMs(); strikeStep = 0;
    note("Airstrike called.");
    const int gen = generation;
    const Vec3 start = vec(at.x - strikeWay.x * 150, at.y - strikeWay.y * 150, at.z + 60);
    const int p = stuff.car("lazer", start, std::atan2(-strikeWay.x, strikeWay.y) * 57.296f);
    if (!p) return;
    if (gen != generation || !strikeFrom) return stuff.drop(p);
    plane = p;
    g::SET_ENTITY_COLLISION(p, false, false); g::FREEZE_ENTITY_POSITION(p, true);
}
static void laser() {
    if (!may(LASER)) return;
    used(LASER); laserUntil = playMs() + 6000; note("Sky laser on. Look where it should burn.");
}
static void turret() {
    if (!may(TURRET)) return;
    if (turrets.size() >= 3) { stuff.drop(turrets.front().id); turrets.erase(turrets.begin()); }
    Vec3 at = lookPoint();
    if (apart(at, myPlace()) > 30) at = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 0, 2, -1);
    const int gen = generation;
    const int id = stuff.prop("prop_box_ammo03a", at);
    if (!id) return note("The turret didn't arrive.");
    if (gen != generation) return stuff.drop(id);
    used(TURRET); turrets.push_back({id, at, playMs() + 120000}); note("Turret placed. It only shoots people who fight you.");
}
static void sticky() {
    if (!may(STICKY)) return;
    if (charges.size() >= 8) return note("Eight charges is the most. Set them off.");
    int on = 0;
    if (!g::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(g::PLAYER_ID(), &on) || !g::DOES_ENTITY_EXIST(on)) on = 0;
    used(STICKY); charges.push_back({on, on ? g::GET_ENTITY_COORDS(on, false) : lookPoint()}); note("Charge placed.");
}
static void setOff() {
    if (charges.empty()) return;
    for (auto &c : charges) {
        if (c.on && g::DOES_ENTITY_EXIST(c.on)) c.at = g::GET_ENTITY_COORDS(c.on, false);
        g::ADD_EXPLOSION(c.at.x, c.at.y, c.at.z, 2, 1.0f, true, false, 0.3f, false);
    }
    charges.clear();
}
static void helicopter() {
    if (!may(HELI)) return;
    if (heliUntil) return note("Your helicopter is already here.");
    const Vec3 mine = myPlace(), up = vec(mine.x + 30, mine.y, mine.z + 40);
    const int gen = generation;
    const int h = stuff.car("buzzard", up);
    const int p = h && gen == generation ? stuff.ped("s_m_y_blackops_01", up) : 0;
    if (!p || gen != generation) { stuff.drop(p); stuff.drop(h); return note("The helicopter didn't arrive."); }
    heli = h; pilot = p;
    g::SET_ENTITY_COORDS_NO_OFFSET(h, up.x, up.y, up.z, false, false, false);
    g::SET_PED_INTO_VEHICLE(p, h, -1);
    g::SET_VEHICLE_ENGINE_ON(h, true, true, false); g::SET_HELI_BLADES_FULL_SPEED(h);
    g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, true);
    g::TASK_HELI_MISSION(p, h, 0, me(), 0, 0, 0, 9, 30.0f, 30.0f, -1.0f, 60, 30, -1.0f, 0);
    heliBlip = stuff.blipOn(h, 422, 3, "Your helicopter");
    used(HELI); heliUntil = playMs() + 60000; note("A helicopter is covering you for a minute.");
}
static void drone() {
    if (!may(DRONE)) return;
    used(DRONE); droneUntil = playMs() + 60000; droneAt = myPlace(); note("Guard drone out for a minute.");
}
static void smoke() {
    if (!may(SMOKE)) return;
    const Vec3 m = myPlace();
    for (int i = 0; i < 5; ++i) g::ADD_EXPLOSION(m.x + (i % 3 - 1) * 2.5f, m.y + (i / 2 - 1) * 2.5f, m.z - 0.8f, 20, 1.0f, i == 0, false, 0, true);
    g::CLEAR_PLAYER_WANTED_LEVEL(g::PLAYER_ID()); sixCalm();
    used(SMOKE); note("Smoke out. The police lost you.");
}
static void supply() {
    if (!may(SUPPLY)) return;
    if (dropUntil) return note("A crate is already out.");
    Vec3 at = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 0, 8, 0);
    float z = 0;
    at.z = g::GET_GROUND_Z_FOR_3D_COORD(at.x, at.y, at.z + 5, &z, false, false) ? z : myPlace().z - 1;
    const Vec3 high = vec(at.x, at.y, at.z + 40);
    const int gen = generation;
    const int c = stuff.prop("prop_box_wood05a", high);
    const int p = c && gen == generation ? stuff.prop("p_cargo_chute_s", vec(high.x, high.y, high.z + 1)) : 0;
    if (!c || gen != generation) { stuff.drop(p); stuff.drop(c); return note("The crate didn't arrive."); }
    crate = c; chute = p; dropAt = at;
    pinkBlip = stuff.blip(at, 478, 8, "Supply drop");
    used(SUPPLY); dropUntil = playMs() + 90000; note("Supply drop on the way.");
}
static void shield() {
    if (!may(SHIELD)) return;
    used(SHIELD); shieldUntil = playMs() + 10000;
    note("Shield up for ten seconds.");
}
static void emp() {
    if (!may(EMP)) return;
    stallOff();
    for (const int c : nearbyCars(40)) { g::SET_VEHICLE_ENGINE_ON(c, false, true, true); g::SET_VEHICLE_UNDRIVEABLE(c, true); stalled.push_back(c); }
    used(EMP); empUntil = playMs() + 10000; note("Engines around you are dead for ten seconds.");
}
static void sendDecoy() {
    if (!may(DECOY)) return;
    decoyOff();
    const unsigned mine = g::GET_ENTITY_MODEL(me());
    const char *model = "a_m_y_business_01";
    for (const char *m : {"player_zero", "player_one", "player_two"}) if (joaat(m) == mine) model = m;
    const int gen = generation;
    const int p = stuff.ped(model, g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 1.5f, 1, -1));
    if (!p) return note("The decoy didn't arrive.");
    if (gen != generation) return stuff.drop(p);
    decoy = p;
    g::CLONE_PED_TO_TARGET(me(), p);
    g::TASK_SMART_FLEE_PED(p, me(), 200.0f, -1, false, false);
    g::SET_POLICE_IGNORE_PLAYER(g::PLAYER_ID(), true);
    used(DECOY); decoyUntil = playMs() + 20000; note("The police are after your double.");
}
static void layMines() {
    if (!may(MINES)) return;
    if (!myCar()) return note("Get in a car first.");
    used(MINES); layUntil = playMs() + 15000; note("Dropping mines behind you. Keep driving.");
}

static void fight(unsigned long long now, Vec3 mine) {
    if (now >= nextFoes && (!turrets.empty() || heliUntil || droneUntil)) {
        nextFoes = now + 300; foes.clear();
        for (const int p : nearbyPeds(70)) if (!isMine(p) && p != decoy && p != pilot && g::IS_PED_IN_COMBAT(p, me())) foes.push_back(p);
    }
    std::erase_if(turrets, [&](const Turret &t) { if (now < t.until && g::DOES_ENTITY_EXIST(t.id)) return false; stuff.drop(t.id); return true; });
    const bool fire = now >= nextShot;
    if (fire) nextShot = now + 250;
    for (const auto &t : turrets) {
        const Vec3 top = vec(t.at.x, t.at.y, t.at.z + 1.1f);
        mark(28, top, 0.15f, 0.15f);
        if (fire) if (const int p = foeFrom(t.id, t.at, 40)) shoot(top, p);
    }
    if (droneUntil) {
        if (now >= droneUntil) droneUntil = 0;
        else {
            droneAt = vec(mine.x + 1.2f, mine.y, mine.z + 1.3f + 0.15f * std::sin(now / 300.0f));
            mark(28, droneAt, 0.3f, 0.3f);
            if (fire) if (const int p = foeFrom(me(), mine, 35)) shoot(droneAt, p);
        }
    }
    if (heliUntil) {
        if (now >= heliUntil || !g::DOES_ENTITY_EXIST(heli) || !alive(pilot)) { stuff.drop(pilot); stuff.drop(heli); stuff.unblip(heliBlip); heli = pilot = heliBlip = 0; heliUntil = 0; }
        else if (fire) if (const int p = foeFrom(heli, mine, 70)) { Vec3 from = g::GET_ENTITY_COORDS(heli, false); from.z -= 2; shoot(from, p); }
    }
}

static void sky(unsigned long long now, Vec3 mine) {
    if (strikeFrom) {
        const int t = static_cast<int>(now - strikeFrom);
        if (t < 2500) mark(1, strikeAt, 3, 1.5f);
        if (plane && g::DOES_ENTITY_EXIST(plane)) {
            const float along = -150 + t * 0.075f;
            g::SET_ENTITY_COORDS_NO_OFFSET(plane, strikeAt.x + strikeWay.x * along, strikeAt.y + strikeWay.y * along, strikeAt.z + 60, false, false, false);
        }
        if (strikeStep < 8 && t > 2000 + strikeStep * 200) {
            const float along = (strikeStep++ - 3) * 5.0f;
            const Vec3 at = vec(strikeAt.x + strikeWay.x * along, strikeAt.y + strikeWay.y * along, strikeAt.z);
            if (apart(at, mine) > 8) g::ADD_EXPLOSION(at.x, at.y, at.z, 4, 1.0f, true, false, 0.4f, false);
        }
        if (t > 4500) { stuff.drop(plane); plane = 0; strikeFrom = 0; }
    }
    if (laserUntil) {
        if (now >= laserUntil) { laserUntil = 0; return; }
        const Vec3 at = lookPoint();
        mark(1, at, 0.6f, 60, 200);
        g::DRAW_LIGHT_WITH_RANGE(at.x, at.y, at.z + 1, PINK.r, PINK.g, PINK.b, 8, 5);
        if (now >= nextBurn && apart(at, mine) > 8) { nextBurn = now + 300; g::ADD_EXPLOSION(at.x, at.y, at.z, 18, 1.0f, true, false, 0.1f, false); }
    }
}

static void field(unsigned long long now, Vec3 mine) {
    if (shieldUntil) {
        if (now >= shieldUntil) shieldOff();
        else {
            g::SET_ENTITY_PROOFS(me(), true, false, false, true, false, false, false, false);      // every frame: Safe landings shares these
            mark(28, mine, 3, 3, 50);
            if (now >= nextPush) {
                nextPush = now + 250;
                const auto push = [&](int e) {
                    const Vec3 at = g::GET_ENTITY_COORDS(e, false); const float d = std::max(0.5f, apart(at, mine));
                    g::SET_ENTITY_VELOCITY(e, (at.x - mine.x) / d * 12, (at.y - mine.y) / d * 12, 3);
                };
                for (const int p : nearbyPeds(6)) if (!isMine(p)) { g::SET_PED_TO_RAGDOLL(p, 1000, 1000, 0, false, false, false); push(p); }
                for (const int c : nearbyCars(8)) push(c);
            }
        }
    }
    if (empUntil && now >= empUntil) stallOff();
    if (decoyUntil) {
        if (now >= decoyUntil || !alive(decoy)) decoyOff();
        else if (now >= nextCheck) {
            nextCheck = now + 1000;
            for (const int p : nearbyPeds(60)) if (p != decoy && g::GET_PED_TYPE(p) == 6) g::TASK_COMBAT_PED(p, decoy, 0, 16);
        }
    }
    if (dropUntil) {
        if (now >= dropUntil || !g::DOES_ENTITY_EXIST(crate)) { stuff.drop(chute); stuff.drop(crate); stuff.unblip(pinkBlip); crate = chute = pinkBlip = 0; dropUntil = 0; return; }
        const float up = std::max(0.0f, 40 - (static_cast<float>(now - (dropUntil - 90000))) * 0.006f);
        if (up > 0) {
            g::SET_ENTITY_COORDS_NO_OFFSET(crate, dropAt.x, dropAt.y, dropAt.z + up, false, false, false);
            if (chute && g::DOES_ENTITY_EXIST(chute)) g::SET_ENTITY_COORDS_NO_OFFSET(chute, dropAt.x, dropAt.y, dropAt.z + up + 1, false, false, false);
        } else { stuff.drop(chute); chute = 0; }
        mark(0, vec(dropAt.x, dropAt.y, dropAt.z + up + 2), 0.6f, 0.6f);
        if (up <= 0 && !myCar() && apart(mine, dropAt) < 2.5f) {
            g::SET_PED_ARMOUR(me(), 100);
            for (const unsigned gun : gunsOwned()) g::ADD_AMMO_TO_PED(me(), gun, 120);
            note("Armor and ammo picked up."); dropUntil = now;      // cleared next frame
        }
    }
}

static void ground(unsigned long long now) {
    for (auto &c : charges) {
        if (c.on && g::DOES_ENTITY_EXIST(c.on)) c.at = g::GET_ENTITY_COORDS(c.on, false);
        mark(28, vec(c.at.x, c.at.y, c.at.z + 0.3f), 0.18f, 0.18f);
    }
    if (layUntil) {
        const int car = myCar();
        if (now >= layUntil || !car) layUntil = 0;
        else if (now >= nextMine && g::GET_ENTITY_SPEED(car) > 3) {
            nextMine = now + 2000;
            if (mines.size() >= 6) mines.erase(mines.begin());
            Vec3 at = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car, 0, -4, 0); float z = 0;
            if (g::GET_GROUND_Z_FOR_3D_COORD(at.x, at.y, at.z + 1, &z, false, false)) at.z = z;
            mines.push_back({at, now + 1000, now + 60000});
        }
    }
    if (mines.empty()) return;
    for (const auto &m : mines) mark(1, m.at, 0.8f, 0.25f);
    static unsigned long long next = 0;
    if (now < next) return;
    next = now + 250;
    const auto cars = nearbyCars(80);
    std::erase_if(mines, [&](const Mine &m) {
        if (now >= m.until) return true;
        if (now < m.armed) return false;
        for (const int c : cars) if (apart(m.at, g::GET_ENTITY_COORDS(c, false)) < 5) { g::ADD_EXPLOSION(m.at.x, m.at.y, m.at.z, 4, 1.0f, true, false, 0.3f, false); return true; }
        return false;
    });
}

static const char *AIM[] = {"", "Call an airstrike", "Fire the sky laser", "Place a turret", "Stick a charge"};
static void tick() {
    const unsigned long long now = playMs();
    if (gadget && held(25)) {
        if (ask(Key::E, AIM[gadget])) { static void (*const RUN[])() = {nullptr, airstrike, laser, turret, sticky}; RUN[gadget](); }
    }
    if (!charges.empty() && ask(Key::T, "Set off charges")) setOff();
    if (const int i = gadget - 1; !noWait && gadget && ready[i] > now) hudLine(std::string(KIT[i].name) + " in " + std::to_string((ready[i] - now + 999) / 1000) + " s", GREY);      // the choices are in Cool order
    if (turrets.empty() && charges.empty() && mines.empty() && !strikeFrom && !laserUntil && !heliUntil && !droneUntil && !shieldUntil && !empUntil && !decoyUntil && !layUntil && !dropUntil) return;
    const Vec3 mine = myPlace();
    fight(now, mine); sky(now, mine); field(now, mine); ground(now);
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Gadgets";
        session(&noWait);
        whenOff([] { gadget = 0; });
        p.items = {
            choice("Gadget", "Aim, then press E to use it.", &gadget, {"Off", "Airstrike", "Sky laser", "Auto turret", "Sticky charge"}, [] {}),
            action("Airstrike", "A plane bombs a line where you look.", airstrike),
            action("Sky laser", "A beam follows where you look for a while.", laser),
            action("Auto turret", "Up to 3. They shoot people who fight you.", turret),
            action("Sticky charge", "Up to 8. Press T to set them off.", sticky),
            action("Attack helicopter", "Covers you for a minute.", helicopter),
            action("Guard drone", "Floats beside you and shoots attackers.", drone),
            action("Smoke screen", "The police lose you in the smoke.", smoke),
            action("Supply drop", "A crate with ammo and armor.", supply),
            action("Shield bubble", "Pushes people and stops bullets.", shield),
            action("EMP blast", "Stops engines around you for ten seconds.", emp),
            action("Decoy", "The police run after your double.", sendDecoy),
            action("Mine layer", "Drops mines behind your car.", layMines),
            toggle("No waiting", "Use every gadget as often as you like.", &noWait),
        };
    }
    return p;
}
}
const Mod gadgetsMod = {"Gadgets", "Airstrikes, turrets, sticky charges, drones.", In::Guns, page, tick, stop};
