// Be a cop: Pull people over, chase and arrest them.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cstdlib>

namespace {                                    // several of these files use the same names
enum class St { Stopping, Waiting, Running, Out, Loose, HandsUp, Walking };
struct Sus { int ped, car, blip; St st; bool borrowed, wanted, armed, fought, ran; unsigned long long at; float held; };
static const char *const CARS[] = {"police", "police2", "police3", "sheriff", "policeb"};
static const char *const WEAPONS[] = {"weapon_pistol", "weapon_stungun", "weapon_nightstick"};
static const char *const CALLS[] = {"Robbery", "Street fight", "Stolen car", "Armed suspect"};
static Stuff duty, scene, help;            // your police car and prisoner, the people in trouble, the backup
static std::vector<Sus> sus;
static std::vector<int> borrowed;          // ordinary traffic we hold for the length of a stop, never deleted
static bool onDuty, loading, radio = true, gave[3];
static int gen, maxStars, carPick, score, car, prisoner, victim, candidate;
static int job = -1; static bool taken, spawned; static Vec3 callAt; static unsigned long long callTime, nextCall, nextLook, nextHelp, helpUntil;
static int helpCar, cop[2];

static const char *rank() { return score >= 70 ? "Chief" : score >= 45 ? "Captain" : score >= 25 ? "Lieutenant" : score >= 12 ? "Sergeant" : score >= 5 ? "Officer" : "Rookie"; }
static void addScore(int n) {
    const std::string was = rank();
    score = std::max(0, score + n);
    settingWrite("ModCopsScore", std::to_string(score));
    if (n > 0 && was != rank()) bigText("Promoted", rank());
}
static void give(int e) {                  // a borrowed driver or car goes back to the game
    if (std::erase(borrowed, e) && g::DOES_ENTITY_EXIST(e)) g::SET_ENTITY_AS_NO_LONGER_NEEDED(&e);
}
static void borrow(int e) { g::SET_ENTITY_AS_MISSION_ENTITY(e, true, true); borrowed.push_back(e); }
static void forget(Sus &s) {
    scene.unblip(s.blip);
    if (s.borrowed) {
        if (g::DOES_ENTITY_EXIST(s.ped)) {
            g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(s.ped, false); g::SET_PED_KEEP_TASK(s.ped, false); g::CLEAR_PED_TASKS(s.ped);
            if (s.car && g::DOES_ENTITY_EXIST(s.car) && g::IS_PED_IN_VEHICLE(s.ped, s.car, false)) g::TASK_VEHICLE_DRIVE_WANDER(s.ped, s.car, 15.0f, 786603);
            else g::TASK_WANDER_STANDARD(s.ped, 10.0f, 10);
        }
        give(s.ped); give(s.car);
    } else { scene.letGo(s.ped); if (s.car) scene.letGo(s.car); }
}
static void endScene() {
    for (Sus &s : sus) forget(s);
    sus.clear();
    if (victim) { scene.letGo(victim); victim = 0; }
    while (!scene.blips.empty()) scene.unblip(scene.blips.back());
    while (!scene.things.empty()) scene.letGo(scene.things.back());
    job = -1; taken = spawned = false;
}
static void endBackup() { help.clear(); helpCar = cop[0] = cop[1] = 0; }
static void stop() {
    ++gen;
    if (!onDuty) { duty.clear(); return; }
    onDuty = false; candidate = 0;
    for (Sus &s : sus) scene.unblip(s.blip);
    for (Sus &s : sus) if (s.borrowed) forget(s);
    sus.clear(); victim = 0; job = -1; taken = spawned = false;
    scene.clear(); endBackup();
    while (!borrowed.empty()) give(borrowed.back());
    duty.clear(); car = prisoner = 0;
    g::SET_MAX_WANTED_LEVEL(maxStars);
    g::SET_POLICE_IGNORE_PLAYER(g::PLAYER_ID(), false);          // the menu's own "police ignore you" puts itself back
    for (int i = 0; i < 3; ++i) if (gave[i]) { g::REMOVE_WEAPON_FROM_PED(me(), joaat(WEAPONS[i])); gave[i] = false; }
}
static void goOn() {
    if (onDuty) return toast("You're already on duty.");
    if (loading || !activityStart("On duty", stop)) return;
    loading = true;
    const int mine = gen;
    const Vec3 at = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 3.0f, 2.0f, 0.0f);
    const int made = duty.car(CARS[carPick], at, g::GET_ENTITY_HEADING(me()));
    loading = false;
    if (mine != gen) return duty.clear();
    if (!made) { activityEnd(); return toast("The police car didn't show up."); }
    onDuty = true; car = made;
    if (!myCar()) g::SET_PED_INTO_VEHICLE(me(), car, -1);
    duty.blipOn(car, 225, 3, "Your police car");
    for (int i = 0; i < 3; ++i) if ((gave[i] = !g::HAS_PED_GOT_WEAPON(me(), joaat(WEAPONS[i]), false))) g::GIVE_WEAPON_TO_PED(me(), joaat(WEAPONS[i]), 120, false, false);
    maxStars = g::GET_MAX_WANTED_LEVEL();
    g::CLEAR_PLAYER_WANTED_LEVEL(g::PLAYER_ID()); g::SET_MAX_WANTED_LEVEL(0);
    g::SET_POLICE_IGNORE_PLAYER(g::PLAYER_ID(), true);
    nextCall = playMs() + 30000 + dice(30000);
    toast("On duty. Turn the siren on behind a car to stop it.");
}
static void goOff() {
    if (!onDuty) return toast("You're not on duty.");
    stop(); activityEnd(); toast("Off duty.");
}

static void addSus(int ped, int vehicle, St st, bool borrowedOne, bool wanted, bool armed) {
    sus.push_back({ped, vehicle, scene.blipOn(ped, 1, 1, "Suspect"), st, borrowedOne, wanted, armed, false, false, playMs(), 0});
}
static void flee(Sus &s) { s.st = St::Running; s.ran = s.wanted = true; s.held = 0; g::TASK_VEHICLE_DRIVE_WANDER(s.ped, s.car, 35.0f, 786468); }
static void pullOver(Sus &s) {
    s.st = St::Stopping; s.at = playMs();
    g::TASK_VEHICLE_TEMP_ACTION(s.ped, s.car, 11, 1500);         // ease to the right first
}
static void pullThemOver(int vehicle) {
    const int driver = g::GET_PED_IN_VEHICLE_SEAT(vehicle, -1, false);
    if (!driver || !g::DOES_ENTITY_EXIST(driver) || isMine(driver)) return;
    borrow(vehicle); borrow(driver);
    g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(driver, true); g::SET_PED_KEEP_TASK(driver, true);
    const bool runs = dice(100) < 20;
    addSus(driver, vehicle, St::Stopping, true, dice(100) < 25, false);
    if (runs) { flee(sus.back()); toast("They're making a run for it."); }
    else { pullOver(sus.back()); toast("They're pulling over."); }
}

static void startCall(int which) {
    job = which; taken = spawned = false; callTime = playMs(); callAt = spotAway(150, 350);
    toast(std::string("Radio: ") + CALLS[which] + " reported nearby.");
}
static void take() {
    taken = true; callTime = playMs();
    scene.blip(callAt, 1, 8, CALLS[job], true);
}
// Spawned only once you're close, so they're on solid ground.
static void spawnCall() {
    const int mine = gen, kind = job;
    spawned = true; loading = true;
    while (!scene.blips.empty()) scene.unblip(scene.blips.back());
    const auto person = [&](const char *model, float side) { return scene.ped(model, vec(callAt.x + side, callAt.y, callAt.z + 0.5f)); };
    if (kind == 2) {
        const int v = scene.car("sultan", callAt, 90), p = v ? person("a_m_y_hipster_01", 3) : 0;
        if (mine == gen && p) { g::SET_PED_INTO_VEHICLE(p, v, -1); g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, true); addSus(p, v, St::Running, false, true, false); flee(sus.back()); }
    } else {
        const int count = kind == 1 ? 2 : kind == 3 ? 1 + dice(3) : 1;
        for (int i = 0; i < count && mine == gen; ++i) {
            const int p = person(i % 2 ? "g_m_y_ballaorig_01" : "g_m_y_lost_01", i * 2.0f);
            if (mine != gen || !p) continue;
            g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, true);
            const bool armed = kind == 3 || kind == 0;
            if (armed) g::GIVE_WEAPON_TO_PED(p, joaat("weapon_pistol"), 60, false, true);
            g::SET_PED_RELATIONSHIP_GROUP_HASH(p, joaat(i % 2 ? "AMBIENT_GANG_BALLAS" : "AMBIENT_GANG_LOST"));
            addSus(p, 0, St::Loose, false, true, armed);
        }
        if (mine == gen && kind == 1 && sus.size() == 2) { g::TASK_COMBAT_PED(sus[0].ped, sus[1].ped, 0, 16); g::TASK_COMBAT_PED(sus[1].ped, sus[0].ped, 0, 16); }
        if (mine == gen && kind == 0 && !sus.empty()) {
            const int v = person("a_f_y_business_01", -2);
            if (mine == gen && v) { victim = v; g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(v, true); g::TASK_HANDS_UP(v, 600000, sus[0].ped, -1, 0); }
        }
    }
    loading = false;
    if (mine != gen) { scene.clear(); sus.clear(); victim = 0; }
    else if (sus.empty()) endScene();
}

static void book(Sus &s, bool seated) {
    const int reward = (s.armed ? 1500 : 500) + (s.ran ? 500 : 0) + dice(201);
    scene.unblip(s.blip);
    if (seated) {                              // one in the back at a time
        if (prisoner) { duty.letGo(prisoner); give(prisoner); }
        prisoner = s.ped;
        if (!s.borrowed && std::erase(scene.things, s.ped)) duty.things.push_back(s.ped);
    } else if (s.borrowed) give(s.ped);
    else scene.drop(s.ped);
    if (s.car) { if (s.borrowed) give(s.car); else scene.letGo(s.car); }
    if (!s.wanted) { addScore(-2); toast("They did nothing wrong. Your score went down."); return; }
    pay(reward); addScore(1);
    toast("Arrest booked. You earned " + money(reward) + ".");
}
static void surrender(Sus &s) {
    s.st = St::HandsUp;
    g::CLEAR_PED_TASKS(s.ped); g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(s.ped, true); g::TASK_HANDS_UP(s.ped, 600000, me(), -1, 0);
}

// False when this one is finished with.
static bool one(Sus &s, float dt) {
    if (!g::DOES_ENTITY_EXIST(s.ped)) { forget(s); return false; }
    if (g::IS_PED_DEAD_OR_DYING(s.ped, true)) {
        if (s.armed || s.fought) { pay(300); addScore(1); toast("Suspect down."); }
        else if (g::GET_PED_SOURCE_OF_DEATH(s.ped) == me()) { addScore(-3); toast("They didn't have to die. Your score went down."); }
        forget(s); return false;
    }
    const float away = distanceTo(s.ped);
    if (away > 350) { toast("They got away."); forget(s); return false; }
    const bool inCar_ = s.car && g::DOES_ENTITY_EXIST(s.car);
    switch (s.st) {
    case St::Stopping:
        if (!inCar_) { s.st = St::Loose; break; }
        if (playMs() - s.at > 1500 && playMs() - s.at < 100000) { g::TASK_VEHICLE_TEMP_ACTION(s.ped, s.car, 6, 600000); s.st = St::Waiting; }
        break;
    case St::Waiting:
        if (myCar() || !inCar_ || distanceTo(s.car) > 4.5f) break;
        if (ask(Key::E, "Check them")) { toast(s.ran ? "They ran from you. Arrest them." : s.wanted ? "There's a warrant out for them." : "Their record is clean."); }
        if (ask(Key::R, "Write a ticket")) { pay(200); if (!s.ran) addScore(1); toast("Ticket written. You earned $200."); forget(s); return false; }
        if (ask(Key::T, "Arrest them")) { s.st = St::Out; s.at = playMs(); g::TASK_LEAVE_VEHICLE(s.ped, s.car, 0); }
        if (ask(Key::G, "Let them go")) { toast("You let them go."); forget(s); return false; }
        break;
    case St::Running:
        if (!inCar_ || !g::IS_PED_IN_VEHICLE(s.ped, s.car, false)) { if (playMs() - s.at > 3000) { s.st = St::Loose; s.at = playMs(); } break; }
        // stay on their tail long enough and they give up
        s.held = std::max(0.0f, s.held + (away < 25 ? dt : -dt * 0.5f));
        if (s.held > 10) { toast("They're giving up."); pullOver(s); }
        break;
    case St::Out:
        if (playMs() - s.at > 2500) surrender(s), s.at = playMs();
        break;
    case St::Loose:
        if (job == 2 && s.car) { surrender(s); break; }
        if (!s.fought && away < 30) {
            s.fought = true;
            if (s.armed) g::TASK_COMBAT_PED(s.ped, me(), 0, 16);
            else if (dice(100) < 30) g::TASK_SMART_FLEE_PED(s.ped, me(), 100.0f, -1, false, false);
        }
        {
            const bool aimed = away < 15 && g::IS_PLAYER_FREE_AIMING_AT_ENTITY(g::PLAYER_ID(), s.ped);
            s.held = aimed ? s.held + dt : 0;
            if (g::IS_PED_BEING_STUNNED(s.ped, 0) || s.held > 1.5f || g::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(s.ped, me(), true) || (!s.armed && away < 4)) surrender(s);
        }
        break;
    case St::HandsUp:
        if (myCar() || away > 4 || playMs() - s.at < 1000 || !ask(Key::E, "Arrest them")) break;
        if (car && g::DOES_ENTITY_EXIST(car) && distanceTo(car) < 30) {
            if (prisoner && g::DOES_ENTITY_EXIST(prisoner)) g::TASK_LEAVE_VEHICLE(prisoner, car, 16);
            s.st = St::Walking; s.at = playMs();
            g::CLEAR_PED_TASKS(s.ped); g::TASK_ENTER_VEHICLE(s.ped, car, 15000, 1, 1.0f, 1, nullptr);
        } else { book(s, false); return false; }
        break;
    case St::Walking: {
        const bool in = car && g::DOES_ENTITY_EXIST(car) && g::IS_PED_IN_VEHICLE(s.ped, car, false);
        if (in || playMs() - s.at > 16000) { book(s, in); return false; }
        break;
    }
    }
    return true;
}

static void callBackup() {
    if (!onDuty) return toast("Go on duty first.");
    if (loading || helpCar) return toast("Backup is already with you.");
    loading = true;
    const int mine = gen;
    float h = 0; Vec3 at = spotAway(50, 90), road;
    if (roadNear(at, &road, &h)) at = road;
    const int v = help.car("police", at, h);
    int made[2] = {};
    for (int i = 0; i < 2 && v && mine == gen; ++i) made[i] = help.ped("s_m_y_cop_01", vec(at.x + 3, at.y + i, at.z), 0, 6);
    loading = false;
    if (mine != gen || !v || !made[0]) return help.clear();
    helpCar = v; helpUntil = playMs() + 120000; nextHelp = 0;
    for (int i = 0; i < 2; ++i) if ((cop[i] = made[i])) {
        g::SET_PED_INTO_VEHICLE(cop[i], v, i - 1);
        g::GIVE_WEAPON_TO_PED(cop[i], joaat("weapon_pistol"), 200, false, false);
        help.blipOn(cop[i], 1, 3, "Backup");
    }
    g::SET_VEHICLE_SIREN(v, true);
    toast("Backup is on the way.");
}
static void backupTick() {
    if (!helpCar || playMs() < nextHelp) return;
    nextHelp = playMs() + 2500;
    if (sus.empty() && playMs() > helpUntil) { while (!help.blips.empty()) help.unblip(help.blips.back()); while (!help.things.empty()) help.letGo(help.things.back()); helpCar = cop[0] = cop[1] = 0; return; }
    const int target = sus.empty() || !g::DOES_ENTITY_EXIST(sus[0].ped) ? 0 : sus[0].ped;
    const bool shoot = target && sus[0].st == St::Loose && (sus[0].armed || job == 1);
    const Vec3 to = target ? g::GET_ENTITY_COORDS(target, false) : myPlace();
    for (int i = 0; i < 2; ++i) {
        const int c = cop[i];
        if (!alive(c)) continue;
        const bool sitting = g::DOES_ENTITY_EXIST(helpCar) && g::IS_PED_IN_VEHICLE(c, helpCar, false);
        if (sitting && apart(g::GET_ENTITY_COORDS(helpCar, false), to) > 20) { if (i == 0) g::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(c, helpCar, to.x, to.y, to.z, 30.0f, 786468, 12.0f); }
        else if (sitting) g::TASK_LEAVE_VEHICLE(c, helpCar, 0);
        else if (shoot) { if (!g::IS_PED_IN_COMBAT(c, target)) g::TASK_COMBAT_PED(c, target, 0, 16); }
        else { g::CLEAR_PED_TASKS(c); g::TASK_GO_TO_ENTITY(c, target ? target : me(), -1, 4.0f, 2.0f, 1073741824.0f, 0); }
    }
}

// People you hurt who had nothing to do with it.
static void innocents() {
    const int mine = myCar();
    for (const int p : closestPeds(25)) {
        if (isMine(p) || std::count(help.things.begin(), help.things.end(), p) || std::any_of(sus.begin(), sus.end(), [p](const Sus &s) { return s.ped == p; })) continue;
        if (g::GET_PED_TYPE(p) == 6) continue;
        if (!g::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(p, me(), true) && !(mine && g::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(p, mine, true))) continue;
        g::CLEAR_ENTITY_LAST_DAMAGE_ENTITY(p);
        addScore(-2); toast("You hurt a bystander. Your score went down.");
        return;
    }
}
static void look() {
    g::CLEAR_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
    innocents();
    candidate = 0;
    const int mine = myCar();
    if (!mine || !sus.empty() || taken || !g::IS_VEHICLE_SIREN_ON(mine)) return;
    float best = 25;
    for (const int v : nearbyCars(25)) {
        if (v == car || v == helpCar || g::IS_VEHICLE_SEAT_FREE(v, -1, false)) continue;
        const Vec3 c = g::GET_ENTITY_COORDS(v, false), rel = g::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(mine, c.x, c.y, c.z);
        if (rel.y < 2 || rel.y >= best || rel.x < -6 || rel.x > 6) continue;
        const int d = g::GET_PED_IN_VEHICLE_SEAT(v, -1, false);
        if (d && !isMine(d) && g::GET_PED_TYPE(d) != 6) { candidate = v; best = rel.y; }
    }
}
static void tick() {
    if (!onDuty) return;
    const float dt = g::GET_FRAME_TIME();
    hudLine(std::string("On duty: ") + rank(), PINK);
    if (playMs() >= nextLook) { nextLook = playMs() + 400; look(); }
    if (candidate && sus.empty() && g::DOES_ENTITY_EXIST(candidate) && myCar() && ask(Key::E, "Pull them over")) { const int v = candidate; candidate = 0; pullThemOver(v); }
    for (size_t i = 0; i < sus.size();) { if (one(sus[i], dt)) ++i; else sus.erase(sus.begin() + i); }
    backupTick();
    if (job >= 0 && !taken) {
        hudLine(std::string("Radio: ") + CALLS[job], GREY);
        if (ask(Key::T, "Take the call")) take();
        else if (ask(Key::G, "Ignore it") || playMs() - callTime > 15000) job = -1;
    } else if (taken && !spawned) {
        hudLine(CALLS[job], WHITE);
        if (apart(myPlace(), callAt) < 110) { if (!loading) spawnCall(); }
        else if (playMs() - callTime > 240000) { endScene(); toast("Another unit took the call."); }
    } else if (taken && sus.empty()) {
        if (victim && alive(victim)) { pay(400); addScore(1); toast("The victim is safe. You earned $400."); }
        else if (victim) { addScore(-2); toast("The victim didn't make it."); }
        endScene();
    } else if (!taken && job < 0 && sus.empty() && radio && playMs() > nextCall) {
        startCall(dice(4));
    }
    if (job >= 0 || !sus.empty()) nextCall = playMs() + 45000 + dice(45000);
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Be a cop";
        score = std::atoi(settingRead("ModCopsScore").c_str());
        remember("ModCopsRadio", &radio, true);
        p.items = {
            choice("Police car", "What you drive on duty.", &carPick, {"Cruiser", "Fast cruiser", "Unmarked", "Sheriff", "Police bike"}, [] {}),
            action("Go on duty", "A police car, a pistol, a stun gun and a stick.", goOn),
            action("Go off duty", "Hand it all back.", goOff),
            action("Call for backup", "Two officers come to help.", callBackup),
            action("Ask for a call", "Get a job from the radio now.", [] {
                if (!onDuty) return toast("Go on duty first.");
                if (job >= 0 || !sus.empty()) return toast("Finish this one first.");
                startCall(dice(4));
            }),
            toggle("Radio calls", "Jobs come in while you're on duty.", &radio),
            action("My rank", "Goes up with arrests and saves.", [] { toast(std::string(rank()) + ". Score " + std::to_string(score) + "."); }),
        };
    }
    return p;
}
}
const Mod copsMod = {"Be a cop", "Pull people over, chase and arrest them.", In::Fun, page, tick, stop};
