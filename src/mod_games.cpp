// Minigames: seven arcade games you start anywhere. One small engine does the timer, score, best and the pink area.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {                                    // several of these files use the same names
namespace {
enum Game { NONE, ZOMBIE, DERBY, HIDE, TARGET, SPEED, BOMB, KING };
constexpr const char *NAMES[] = {"", "Zombie waves", "Demolition derby", "Hide from hunters", "Target practice", "Keep your speed", "Hot bomb", "King of the hill"};
constexpr const char *KEYS[] = {"", "Zombie", "Derby", "Hide", "Target", "Speed", "Bomb", "King"};
struct Foe { int ped = 0, car = 0, blip = 0; };

Stuff stuff;
Game game = NONE;
int gen, score, top, pot, wave, toSpawn, count, carrier;
unsigned long long started, next, think, until, outSince, slowSince, lastFrame;
Vec3 center; float radius, inside;
std::vector<Foe> foes;
}

static bool loading; struct Loading { Loading() { loading = true; } ~Loading() { loading = false; } };
static std::string bestKey(int g) { return std::string("ModGames") + KEYS[g] + "Best"; }
static int best(int g) { return std::atoi(settingRead(bestKey(g).c_str()).c_str()); }
static void record() { if (game && score > top) { top = score; settingWrite(bestKey(game).c_str(), std::to_string(top)); } }
static void stop() {
    record();
    game = NONE; ++gen;
    foes.clear(); stuff.clear();
}
static void finish(bool won, const char *title) {
    if (!game) return;
    record();
    const std::string small = "Score " + std::to_string(score) + ", best " + std::to_string(top) + (pot && pay(pot) ? ", paid " + money(pot) : "") + ".";
    if (won) click("CHECKPOINT_PERFECT");
    stop(); activityEnd();
    bigText(title, small, 5000);
}

// Creating can run frames, and the game may have ended meanwhile.
static int keep(int e, int was) { if (gen == was) return e; stuff.drop(e); return 0; }
static int newPed(const char *model, Vec3 at) { const int was = gen; return keep(stuff.ped(model, at, 0, 4), was); }
static int newCar(const char *model, Vec3 at, float heading = 0) { const int was = gen; return keep(stuff.car(model, at, heading), was); }
static int newProp(const char *model, Vec3 at) { const int was = gen; return keep(stuff.prop(model, at), was); }

static float flat(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
static Vec3 ring(Vec3 around, float far_, int degrees) {
    const float t = degrees * 0.01745f;
    return vec(around.x + std::sin(t) * far_, around.y + std::cos(t) * far_, around.z);
}
static Vec3 ground(Vec3 at) {
    Vec3 safe;
    if (g::GET_SAFE_COORD_FOR_PED(at.x, at.y, at.z, true, &safe, 16) && flat(safe, at) < 25) return safe;
    float z = at.z;
    if (g::GET_GROUND_Z_FOR_3D_COORD(at.x, at.y, at.z + 20, &z, false, false)) at.z = z;
    return at;
}
static void marker(Vec3 at, float wide, float high) {
    g::DRAW_MARKER(1, at.x, at.y, at.z - 1, 0, 0, 0, 0, 0, 0, wide, wide, high, PINK.r, PINK.g, PINK.b, 90, false, false, 2, false, nullptr, nullptr, false);
}
static int fighter(int ped, const char *name) {
    g::SET_PED_RELATIONSHIP_GROUP_HASH(ped, joaat("HATES_PLAYER"));
    g::SET_PED_FLEE_ATTRIBUTES(ped, 0, false);
    g::SET_PED_COMBAT_ATTRIBUTES(ped, 46, true);
    return stuff.blipOn(ped, 1, 1, name);
}

static bool begin(Game which) {
    if (!activityStart(NAMES[which], stop)) return false;
    stop();
    game = which; top = best(which); score = pot = wave = toSpawn = count = carrier = 0;
    started = lastFrame = playMs(); next = think = until = outSince = slowSince = 0;
    center = myPlace(); radius = inside = 0;
    return true;
}
// The car you sit in, or a new one. False ends the game.
static bool needCar() {
    if (myCar()) return true;
    const int was = gen, car = newCar("sultan", myPlace());
    if (!car) { if (gen == was) { toast("No car could be made."); stop(); activityEnd(); } return false; }
    g::SET_PED_INTO_VEHICLE(me(), car, -1);
    return true;
}
// Cars with drivers in a ring around you.
static void rivals(int n) {
    const char *MODELS[] = {"bison", "dominator", "sultan", "blista", "sandking"};
    const int was = gen;
    for (int i = 0; i < n && gen == was; ++i) {
        const int car = newCar(MODELS[i % 5], ring(center, 30, i * 360 / n), static_cast<float>((540 - i * 360 / n) % 360));
        if (!car) continue;
        const int driver = newPed("a_m_m_skater_01", ring(center, 30, i * 360 / n));
        if (!driver) { if (gen == was) stuff.drop(car); continue; }
        g::SET_PED_INTO_VEHICLE(driver, car, -1);
        g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(driver, true);
        foes.push_back({driver, car, stuff.blipOn(car, 1, 1, "Rival")});
    }
}

static void startZombie() {
    if (!begin(ZOMBIE)) return;
    if (!g::HAS_PED_GOT_WEAPON(me(), joaat("weapon_pistol"), false)) g::GIVE_WEAPON_TO_PED(me(), joaat("weapon_pistol"), 90, false, true);
    next = playMs() + 4000;
}
static void startDerby() {
    Loading wait;                               // models load over several frames: no playing until then
    if (!begin(DERBY) || !needCar()) return;
    g::SET_VEHICLE_FIXED(myCar());
    radius = 60; rivals(5);
    if (game == DERBY && foes.empty()) { toast("No rivals showed up."); stop(); activityEnd(); }
    started = playMs();
}
static void startHide() { if (begin(HIDE)) { radius = 200; until = playMs() + 60000; } }
static void startTarget() { if (begin(TARGET)) { toSpawn = 20; wave = static_cast<int>(g::GET_ENTITY_HEADING(me())); } }
static void startSpeed() { Loading wait; if (begin(SPEED) && needCar()) started = playMs(); }
static void startBomb() {
    Loading wait;                               // models load over several frames: no playing until then
    if (!begin(BOMB) || !needCar()) return;
    rivals(4);
    if (game == BOMB && foes.empty()) { toast("No rivals showed up."); stop(); activityEnd(); return; }
    wave = 1; until = playMs() + 30000;
}
static void startKing() {
    if (!begin(KING)) return;
    radius = 10; until = playMs() + 120000; next = playMs() + 4000;
    stuff.blip(center, 1, 8, "Hill");
}

// Too long outside the area loses.
static bool stayIn(Vec3 mine, int seconds) {
    if (flat(mine, center) <= radius) { outSince = 0; return true; }
    if (!outSince) outSince = playMs();
    const int left = seconds - static_cast<int>((playMs() - outSince) / 1000);
    hudLine("Get back in the area " + std::to_string(std::max(0, left)), PINK);
    if (left <= 0) finish(false, "You left the area");
    return false;
}

static void zombies(unsigned long long now) {
    if (now >= think) {
        think = now + 500;
        for (size_t i = foes.size(); i--;)
            if (!alive(foes[i].ped)) {
                stuff.unblip(foes[i].blip); stuff.letGo(foes[i].ped); foes.erase(foes.begin() + i); ++score;
            } else if (!g::IS_PED_IN_COMBAT(foes[i].ped, me())) g::TASK_COMBAT_PED(foes[i].ped, me(), 0, 16);
    }
    const float rate = std::min(1.15f, 1.0f + wave * 0.02f);
    for (const Foe &z : foes) g::SET_PED_MOVE_RATE_OVERRIDE(z.ped, rate);
    if (!toSpawn && foes.empty()) {
        if (!next) {                            // wave cleared: pay, ammo, health
            pot += wave * 300; next = now + 8000;
            g::SET_ENTITY_HEALTH(me(), g::GET_ENTITY_MAX_HEALTH(me()), 0, 0);
            g::SET_PED_ARMOUR(me(), 100);
            g::ADD_AMMO_TO_PED(me(), g::GET_SELECTED_PED_WEAPON(me()), 90);
            toast("Wave cleared. Health and ammo are refilled.");
        }
        if (now < next) { hudLine("Next wave " + std::to_string((next - now) / 1000 + 1), GREY); return; }
        ++wave; next = 0; count = wave % 5 == 0;
        toSpawn = std::min(4 + wave * 2, 30);
        bigText("Wave " + std::to_string(wave), count ? "A big one is coming." : "", 2500);
    }
    if (!toSpawn || foes.size() >= 14 || now < until) return;
    until = now + 600;
    const int z = newPed("u_m_y_zombie_01", ground(ring(myPlace(), 25.0f + dice(15), dice(360))));
    if (!z) return;
    const bool big = count == 1;
    const int health = big ? 1500 + wave * 100 : 200 + wave * 20;
    g::SET_PED_MAX_HEALTH(z, health); g::SET_ENTITY_HEALTH(z, health, 0, 0);
    if (big) { g::SET_PED_ARMOUR(z, 100); count = 0; }
    foes.push_back({z, 0, fighter(z, big ? "Big zombie" : "Zombie")}); --toSpawn;
    g::TASK_COMBAT_PED(z, me(), 0, 16);
}

static bool wrecked(int car) { return !g::DOES_ENTITY_EXIST(car) || g::GET_VEHICLE_ENGINE_HEALTH(car) < 500 || g::GET_VEHICLE_BODY_HEALTH(car) < 500; }
static void derby(unsigned long long now, Vec3 mine) {
    marker(center, radius * 2, 3);
    const int car = myCar();
    if (!car || wrecked(car)) return finish(false, "You're out");
    if (!stayIn(mine, 8) || now < think) return;
    think = now + 2000;
    for (size_t i = foes.size(); i--;) {
        const Foe f = foes[i];
        if (!alive(f.ped) || wrecked(f.car) || flat(g::GET_ENTITY_COORDS(f.car, false), center) > radius + 40) {
            if (g::DOES_ENTITY_EXIST(f.car)) g::SET_VEHICLE_ENGINE_HEALTH(f.car, 0);
            stuff.unblip(f.blip); stuff.drop(f.ped); stuff.letGo(f.car); foes.erase(foes.begin() + i);
            score += 200; pot += 500; toast("A rival is out.");
            continue;
        }
        const int other = dice(static_cast<int>(foes.size()) + 2);      // the extra picks are you
        const int target = other < static_cast<int>(foes.size()) && other != static_cast<int>(i) ? foes[other].car : car;
        g::TASK_VEHICLE_MISSION(f.ped, f.car, target, 6, 30.0f, 786468, 1.0f, 1.0f, true);
    }
    if (foes.empty()) { score += 500; pot += 3000; finish(true, "Last one running"); }
}

static void hide(unsigned long long now, Vec3 mine) {
    marker(center, radius * 2, 4);
    const int was = gen;
    if (now < until) { hudLine("Head start " + std::to_string((until - now) / 1000 + 1), PINK); return; }
    const int lasted = static_cast<int>((now - until) / 1000);
    score = lasted;
    hudBar("Survive", lasted / 180.0f);
    radius = std::max(40.0f, 200.0f - lasted);
    if (lasted >= 180) { pot = 10000; return finish(true, "They gave up"); }
    if (!stayIn(mine, 10)) return;
    if (!wave) {
        wave = 1; bigText("The hunters are here", "Stay out of sight.");
        for (int i = 0; i < 6 && gen == was; ++i) {
            const int h = newPed("g_m_y_ballaeast_01", ground(ring(center, radius * 0.8f, i * 60)));
            if (!h) continue;
            g::GIVE_WEAPON_TO_PED(h, joaat("weapon_pistol"), 120, false, true);
            g::SET_PED_ACCURACY(h, 20);
            foes.push_back({h, 0, fighter(h, "Hunter")});
        }
        return;
    }
    if (now < think) return;
    think = now + 6000;
    for (const Foe &f : foes) if (alive(f.ped) && !g::IS_PED_IN_COMBAT(f.ped, me())) {
        const Vec3 to = ring(center, radius * dice(100) / 100.0f, dice(360));
        g::TASK_FOLLOW_NAV_MESH_TO_COORD(f.ped, to.x, to.y, to.z, 2.0f, -1, 2.0f, 0, 0);
    }
}

static void targets(unsigned long long now) {
    const int prop = foes.empty() ? 0 : foes[0].car;
    if (prop) {
        const Vec3 at = g::GET_ENTITY_COORDS(prop, false);
        const bool hit = !g::DOES_ENTITY_EXIST(prop) || g::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(prop, me(), true);
        marker(vec(at.x, at.y, at.z + 2.5f), 0.5f, 0.5f);
        hudBar("Time", until > now ? (until - now) / 5000.0f : 0);
        if (hit) { score += 10 + static_cast<int>(until > now ? until - now : 0) / 50; ++count; click("CHECKPOINT_NORMAL"); }
        if (hit || now >= until) {
            for (const int b : std::vector<int>(stuff.blips)) stuff.unblip(b);
            stuff.drop(prop); foes.clear(); next = now + 700;
        }
        return;
    }
    if (!toSpawn) { pot = std::min(score * 2, 4000); return finish(count >= 15, "Out of targets"); }
    if (now < next) return;
    const int was = gen, p = newProp("prop_barrel_exp_01a", ground(ring(center, 10.0f + dice(16), 360 - wave + dice(81) - 40)));
    if (gen != was) return;
    --toSpawn;
    if (!p) return;
    foes.push_back({0, p}); until = playMs() + 5000;
    stuff.blipOn(p, 1, 8, "Target");
}

static void speed(unsigned long long now) {
    const int car = myCar(), lasted = static_cast<int>((now - started) / 1000);
    if (!car) {
        const int left = g::GET_PLAYERS_LAST_VEHICLE();
        if (g::DOES_ENTITY_EXIST(left)) g::EXPLODE_VEHICLE(left, true, false);
        return finish(false, "You bailed out");
    }
    score = lasted; pot = lasted * 20;
    const float need = 8.0f + lasted * 0.1f, have = g::GET_ENTITY_SPEED(car);
    hudLine("Stay above " + std::to_string(static_cast<int>(need * 2.237f)) + " mph", PINK);
    if (now - started < 8000 || have >= need) { slowSince = 0; return; }
    if (!slowSince) slowSince = now;
    hudBar("Bomb", (now - slowSince) / 4000.0f);
    if (now - slowSince >= 4000) { g::EXPLODE_VEHICLE(car, true, false); finish(false, "Too slow"); }
}

static void bomb(unsigned long long now) {
    const int car = myCar();
    if (!car) return finish(false, "You left your car");
    for (size_t i = foes.size(); i--;)
        if (!alive(foes[i].ped) || !g::DOES_ENTITY_EXIST(foes[i].car)) {
            if (carrier == foes[i].car) carrier = 0;
            stuff.unblip(foes[i].blip); stuff.drop(foes[i].ped); stuff.letGo(foes[i].car); foes.erase(foes.begin() + i);
        }
    if (foes.empty()) return finish(true, "No cars left");
    const int left = until > now ? static_cast<int>((until - now) / 1000) + 1 : 0;
    hudLine("Round " + std::to_string(wave) + " of 5", WHITE);
    hudLine((carrier ? "Bomb passed " : "Bomb on you ") + std::to_string(left), carrier ? GREY : PINK);
    if (!carrier)
        for (const Foe &f : foes) if (g::IS_ENTITY_TOUCHING_ENTITY(car, f.car)) {
            carrier = f.car; ++score; pot += 500; think = 0; click("CHECKPOINT_NORMAL"); toast("Passed. Get clear of it."); break;
        }
    if (now >= until) {
        if (!carrier) { g::EXPLODE_VEHICLE(car, true, false); return finish(false, "Boom"); }
        g::EXPLODE_VEHICLE(carrier, true, false);
        for (size_t i = foes.size(); i--;) if (foes[i].car == carrier) { stuff.unblip(foes[i].blip); stuff.drop(foes[i].ped); stuff.letGo(carrier); foes.erase(foes.begin() + i); }
        carrier = 0;
        if (++wave > 5 || foes.empty()) { pot += 3000; return finish(true, "You survived"); }
        until = now + 32000 - wave * 3000; think = 0;
        toast("The bomb is back on you.");
    }
    if (now < think) return;
    think = now + 5000;
    for (const Foe &f : foes) g::TASK_VEHICLE_DRIVE_WANDER(f.ped, f.car, carrier ? 20.0f : 12.0f, 786468);
}

static void king(unsigned long long now, Vec3 mine) {
    marker(center, radius * 2, 2);
    const float passed = static_cast<float>(now - lastFrame);
    const bool in = stayIn(mine, 8);
    if (!game) return;
    if (in) inside += passed;
    score = static_cast<int>(inside / 1000);
    hudBar("Hold the hill", inside / 120000.0f);
    if (inside >= 120000) { pot = 8000; return finish(true, "The hill is yours"); }
    if (now >= think) {
        think = now + 1000;
        for (size_t i = foes.size(); i--;) if (!alive(foes[i].ped)) {
            stuff.unblip(foes[i].blip); stuff.letGo(foes[i].ped); foes.erase(foes.begin() + i);
        }
    }
    if (now < next || foes.size() >= 8) return;
    next = now + 3500;
    const int was = gen, e = newPed("g_m_y_ballaeast_01", ground(ring(center, 35, dice(360))));
    if (!e || gen != was) return;
    g::GIVE_WEAPON_TO_PED(e, joaat(dice(3) ? "weapon_bat" : "weapon_pistol"), 60, false, true);
    g::SET_PED_ACCURACY(e, 15);
    foes.push_back({e, 0, fighter(e, "Gang member")});
    g::TASK_COMBAT_PED(e, me(), 0, 16);
}

static void tick() {
    if (!game || loading) return;
    if (ask(Key::G, "Quit the game")) return finish(false, "Game over");
    const unsigned long long now = playMs();
    const Vec3 mine = myPlace();
    hudLine(NAMES[game], PINK);
    switch (game) {
    case ZOMBIE: hudLine("Wave " + std::to_string(wave) + ", " + std::to_string(toSpawn + static_cast<int>(foes.size())) + " left"); zombies(now); break;
    case DERBY: hudLine("Rivals left: " + std::to_string(foes.size())); derby(now, mine); break;
    case HIDE: hide(now, mine); break;
    case TARGET: hudLine("Targets left: " + std::to_string(toSpawn)); targets(now); break;
    case SPEED: speed(now); break;
    case BOMB: bomb(now); break;
    case KING: king(now, mine); break;
    default: break;
    }
    if (game) hudLine("Score " + std::to_string(score) + ", best " + std::to_string(std::max(score, top)), GREY);
    lastFrame = now;
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Minigames";
        p.items = {
            action("Zombie waves", "Bigger and faster waves. A big one every fifth.", startZombie),
            action("Demolition derby", "Ram five cars. Last one running wins.", startDerby),
            action("Hide from hunters", "A minute head start, then survive three.", startHide),
            action("Target practice", "Twenty targets. Faster hits score more.", startTarget),
            action("Keep your speed", "Stay above a rising speed or your car blows.", startSpeed),
            action("Hot bomb", "Bump another car to pass the bomb.", startBomb),
            action("King of the hill", "Hold the pink circle against a gang.", startKing),
            action("Quit the game", "Stop the minigame you're playing.", [] { if (game) finish(false, "Game over"); else toast("No minigame is running."); }),
        };
        p.open = [](Page &pg) { for (int i = 1; i <= KING; ++i) pg.items[i - 1].tag = best(i) ? "Best " + std::to_string(best(i)) : ""; };
    }
    return p;
}
}
const Mod gamesMod = {"Minigames", "Zombie waves, demolition derby and more.", In::Fun, page, tick, stop};
