// Partner: one partner in crime who stays with you, takes orders, and grows to trust you.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cstdlib>
#include <iterator>

namespace {                                    // several of these files use the same names
static const struct { const char *name, *model; } WHOS[] = {{"Nova", "a_f_y_hipster_01"}, {"Dex", "a_m_y_hipster_01"}, {"Juno", "a_f_y_vinewood_01"},
    {"Rafi", "a_m_y_vinewood_01"}, {"Vex", "g_f_y_vagos_01"}, {"Teo", "g_m_y_mexgoon_01"}};
static const char *GUNS[] = {"weapon_pistol", "weapon_smg", "weapon_pumpshotgun", "weapon_carbinerifle", "weapon_bat"};
enum State { Gone, Coming, With, Waiting, Down, Driving, Fetching, Away, Hanging };
static Stuff stuff;
static State state;
static int pal, ride, look, weapon, trust, stars;
static bool covering, busyBefore, wheeling;                  // wheeling: they arrive in a car of their own
static unsigned long long next, nextMinute, until, decoyAt;
static int gen;                                               // counts stop(), so a load can tell it ran meanwhile

static const char *who() { return WHOS[look].name; }
static void tell(const std::string &what) { toast(std::string(who()) + " " + what); }
static void gain(int by) {
    trust = std::clamp(trust + by, 0, 100);
    settingWrite("ModPartnerTrust", std::to_string(trust));
}
static void stats() {
    g::SET_PED_ACCURACY(pal, 30 + trust / 2);
    g::SET_PED_MAX_HEALTH(pal, 300 + trust * 4);
}
static void heal() { g::SET_ENTITY_HEALTH(pal, 300 + trust * 4, 0, 0); g::SET_PED_ARMOUR(pal, trust); }
static void arm() { g::REMOVE_ALL_PED_WEAPONS(pal, true); g::GIVE_WEAPON_TO_PED(pal, joaat(GUNS[weapon]), 9999, false, true); }
static void join() {
    const int group = g::GET_PLAYER_GROUP(g::PLAYER_ID());
    g::SET_PED_AS_GROUP_MEMBER(pal, group);
    g::SET_PED_NEVER_LEAVES_GROUP(pal, true);
    g::SET_PED_CAN_TELEPORT_TO_GROUP_LEADER(pal, group, true);
}
static void leave() { g::SET_PED_NEVER_LEAVES_GROUP(pal, false); g::REMOVE_PED_FROM_GROUP(pal); }
static void follow() { state = With; g::CLEAR_PED_TASKS(pal); join(); }

static void stop() {
    ++gen;
    if (state == Hanging) g::CLEAR_PED_TASKS(me());
    if (pal && g::DOES_ENTITY_EXIST(pal)) leave();
    state = Gone; pal = ride = stars = 0; covering = busyBefore = false; decoyAt = 0;
    stuff.clear();
}
static bool here() {
    if (pal && g::DOES_ENTITY_EXIST(pal)) return true;
    toast("Call your partner first.");
    return false;
}
static bool ready() {
    if (!needSix() || !here()) return false;
    if (state == Down) { tell("is down. Help them up first."); return false; }
    return true;
}

static void callThem() {
    if (!needSix()) return;
    if (pal) return tell("is already with you.");
    Vec3 at = spotAway(40, 60);
    const bool drive = dice(2);
    const int mine = gen;
    const int ped = stuff.ped(WHOS[look].model, vec(at.x, at.y, at.z + 0.5f));
    if (mine != gen) return stuff.drop(ped);
    if (!ped) return toast("Your partner couldn't make it. Try again.");
    if (pal) return stuff.drop(ped);             // called twice while the model was loading
    pal = ped; state = Coming; until = nowMs() + 30000; nextMinute = nowMs() + 60000;
    g::SET_PED_RELATIONSHIP_GROUP_HASH(pal, g::GET_PED_RELATIONSHIP_GROUP_HASH(me()));
    g::SET_PED_DIES_WHEN_INJURED(pal, false);
    g::SET_PED_SUFFERS_CRITICAL_HITS(pal, false);
    g::SET_PED_FLEE_ATTRIBUTES(pal, 0, false);
    for (int yes : {0, 1, 2, 5, 46}) g::SET_PED_COMBAT_ATTRIBUTES(pal, yes, true);      // cover, cars, drive-bys, always fight
    stats(); heal(); arm();
    stuff.blipOn(pal, 1, 3, who());
    wheeling = false;
    if (drive) {
        const int car = stuff.car("sultan", at);
        if (mine != gen) { stuff.drop(car); return stuff.drop(ped); }
        if (car) {
            ride = car; wheeling = true;
            g::SET_PED_INTO_VEHICLE(pal, ride, -1);
            const Vec3 me_ = myPlace();
            g::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(pal, ride, me_.x, me_.y, me_.z, 15.0f, 786603, 8.0f);
        }
    }
    if (!wheeling) g::TASK_GO_TO_ENTITY(pal, me(), 30000, 3.0f, 2.0f, 1073741824.0f, 0);
    tell("is on the way.");
}
static void sendHome() {
    if (!here()) return;
    if (state == Down || g::IS_PED_IN_COMBAT(me(), 0)) { gain(-10); tell("won't forget that you left them."); }
    else { say(pal, "GENERIC_BYE"); tell("heads home."); }
    stop();
}

static void waitOrFollow() {
    if (!ready()) return;
    if (state == Waiting) { follow(); say(pal, "GENERIC_HI"); return tell("is with you."); }
    leave(); g::CLEAR_PED_TASKS(pal); g::TASK_STAND_STILL(pal, -1);
    state = Waiting; say(pal, "GENERIC_THANKS"); tell("is waiting here.");
}
static void cover() {
    if (!ready()) return;
    covering = !covering;
    if (state != With) follow();
    g::SET_PED_COMBAT_ABILITY(pal, covering ? 2 : 1);
    g::SET_PED_COMBAT_ATTRIBUTES(pal, 13, covering);          // aggressive: the game itself takes on mission enemies
    if (covering) { g::SET_PED_ARMOUR(pal, 100); say(pal, "GENERIC_HI"); }
    tell(covering ? "has your back." : "relaxes.");
}
static void getCar() {
    if (!ready()) return;
    const int car = g::GET_PLAYERS_LAST_VEHICLE();
    if (!car || !g::DOES_ENTITY_EXIST(car) || car == myCar()) return toast("Get out of your car and leave it somewhere first.");
    if (distanceTo(car) > 250) return toast("Your car is too far away.");
    leave(); g::CLEAR_PED_TASKS(pal);
    g::TASK_ENTER_VEHICLE(pal, car, 30000, -1, 2.0f, 1, nullptr);
    ride = car; state = Fetching; until = nowMs() + 60000; wheeling = false;
    tell("is getting your car.");
}
static void youDrive() {
    if (!ready()) return;
    const int car = myCar();
    if (!car || !g::DOES_ENTITY_EXIST(car)) return toast("Get in a car with them first.");
    if (!g::IS_WAYPOINT_ACTIVE()) return toast("Set a marker on the map first.");
    if (g::GET_PED_IN_VEHICLE_SEAT(car, 0, false) && g::GET_PED_IN_VEHICLE_SEAT(car, 0, false) != pal) return toast("The front seat is taken.");
    const Vec3 to = g::GET_BLIP_INFO_ID_COORD(g::GET_FIRST_BLIP_INFO_ID(8));
    leave();
    g::SET_PED_INTO_VEHICLE(me(), car, 0);
    g::SET_PED_INTO_VEHICLE(pal, car, -1);
    g::SET_DRIVER_ABILITY(pal, 1.0f);
    g::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(pal, car, to.x, to.y, to.z, 22.0f, 786603, 15.0f);
    ride = car; state = Driving; until = nowMs() + 600000; decoyAt = 0;
    say(pal, "GENERIC_HI"); tell("is driving.");
}
static void distract() {
    static unsigned long long again = 0;
    if (!ready()) return;
    if (nowMs() < again) return tell("needs a few minutes before doing that again.");
    again = nowMs() + 180000;
    leave(); g::CLEAR_PED_TASKS(pal);
    g::TASK_SMART_FLEE_PED(pal, me(), 80.0f, 15000, false, false);
    g::ADD_SHOCKING_EVENT_AT_POSITION(86, myPlace().x + 30, myPlace().y + 30, myPlace().z, 10.0f);
    state = Away; until = nowMs() + 20000; decoyAt = nowMs() + 6000;
    say(pal, "GENERIC_CURSE_MED"); tell("is drawing them away.");
}

static void hang(const char *mine, const char *theirs, const char *dict, int bonus) {
    if (!ready()) return;
    if (myCar() || distanceTo(pal) > 6) return toast("Get out and stand next to them.");
    if (dict && (!loadAnim(dict) || !pal)) return;
    leave(); g::CLEAR_PED_TASKS(pal); g::CLEAR_PED_TASKS(me());
    g::TASK_TURN_PED_TO_FACE_ENTITY(pal, me(), 1000);
    if (dict) { play(me(), dict, mine, 0, 3000); play(pal, dict, theirs, 0, 3000); }
    else { g::TASK_START_SCENARIO_IN_PLACE(me(), mine, 0, true); g::TASK_START_SCENARIO_IN_PLACE(pal, theirs, 0, true); }
    state = Hanging; until = nowMs() + (dict ? 3000 : 12000);
    say(pal, bonus ? "GENERIC_THANKS" : "CHAT_STATE");
    static unsigned long long paid = 0;
    if (nowMs() >= paid) { paid = nowMs() + 60000; gain(1); stats(); }
    if (bonus && trust >= 50) { g::SET_PED_ARMOUR(me(), bonus); tell("gives you some armor."); }
}

static void dailyGift() {
    const int day = g::GET_CLOCK_DAY_OF_MONTH();
    if (trust < 20 || settingRead("ModPartnerDay") == std::to_string(day)) return;
    const int gift = 200 + trust * 10;
    if (!pay(gift)) return;
    settingWrite("ModPartnerDay", std::to_string(day));
    tell("shares a cut with you: " + money(gift) + ".");
}
static void defend() {
    for (int ped : closestPeds(40)) {
        if (ped == pal || !(g::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(me(), ped, true) || (covering && g::IS_PED_IN_COMBAT(ped, me())))) continue;
        g::CLEAR_ENTITY_LAST_DAMAGE_ENTITY(me());
        g::TASK_COMBAT_PED(pal, ped, 0, 16);
        return;
    }
}
// Four times a second: hurt, falling behind, trust, and whatever they're busy with.
static void think() {
    if (g::IS_PED_DEAD_OR_DYING(pal, true)) { gain(-10); tell("didn't make it. They'll need time."); return stop(); }
    if (g::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(pal, me(), true)) { g::CLEAR_ENTITY_LAST_DAMAGE_ENTITY(pal); gain(-5); stats(); say(pal, "GENERIC_CURSE_MED"); }
    if (state != Down && g::GET_ENTITY_HEALTH(pal) < 150) {
        if (state == Hanging) g::CLEAR_PED_TASKS(me());
        leave(); g::SET_ENTITY_INVINCIBLE(pal, true, false);
        state = Down; covering = false; tell("is down. Go and help them up.");
    }
    if (state == Down) { g::SET_PED_TO_RAGDOLL(pal, 1500, 1500, 0, false, false, false); return; }
    const float far = distanceTo(pal);
    if (state == With) {
        if (far > 200) { gain(-3); tell("got left behind and went home."); return stop(); }
        const int car = myCar();
        static unsigned long long enter = 0;
        if (car && g::DOES_ENTITY_EXIST(car) && far < 30 && !g::IS_PED_IN_ANY_VEHICLE(pal, true) && nowMs() >= enter) { enter = nowMs() + 5000; g::TASK_ENTER_VEHICLE(pal, car, 10000, -2, 2.0f, 1, nullptr); }
        defend();
    }
    if (far < 30 && state != Coming && nowMs() >= nextMinute) { nextMinute = nowMs() + 60000; gain(1); stats(); dailyGift(); }
    const int now = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
    if (stars && !now && !decoyAt && far < 40) { gain(3); stats(); say(pal, "GENERIC_THANKS"); }      // got away together
    stars = now;
    if (busyBefore && !activityOn() && far < 60) { gain(2); stats(); }
    busyBefore = activityOn();
}
static void orders() {
    const bool timeUp = nowMs() >= until;
    if (state == Coming && (distanceTo(pal) < 10 || timeUp)) {
        if (wheeling) { g::TASK_LEAVE_VEHICLE(pal, ride, 0); stuff.letGo(ride); }
        state = With; join(); say(pal, "GENERIC_HI"); tell("is here.");
    } else if (state == Fetching) {
        if (!g::DOES_ENTITY_EXIST(ride) || timeUp) { follow(); tell("couldn't get the car."); }
        else if (!wheeling && g::IS_PED_SITTING_IN_VEHICLE(pal, ride)) {
            wheeling = true;
            const Vec3 to = myPlace();
            g::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(pal, ride, to.x, to.y, to.z, 15.0f, 786603, 8.0f);
        } else if (wheeling && distanceTo(ride) < 12) { g::TASK_LEAVE_VEHICLE(pal, ride, 0); state = With; join(); say(pal, "GENERIC_HI"); tell("brought your car."); }
    } else if (state == Driving) {
        if (myCar() != ride || timeUp || !g::IS_WAYPOINT_ACTIVE()) { follow(); tell("stops driving."); }
    } else if (state == Away) {
        if (decoyAt && nowMs() >= decoyAt) { decoyAt = 0; if (stars) { sixCalm(); stars = 0; tell("shook the police off you."); } }
        if (timeUp) follow();
    } else if (state == Hanging && timeUp) { g::CLEAR_PED_TASKS(me()); follow(); }
}
static void tick() {
    if (!pal) return;
    if (!g::DOES_ENTITY_EXIST(pal)) return stop();
    if (nowMs() >= next) {
        next = nowMs() + 250;
        think();
        if (!pal) return;
        orders();
    }
    const Vec3 mine = myPlace(), theirs = g::GET_ENTITY_COORDS(pal, false);
    const float d = apart(mine, theirs);
    if (state == Down) {
        hudLine(std::string(who()) + " is down", PINK);
        g::DRAW_MARKER(0, theirs.x, theirs.y, theirs.z + 1.1f, 0, 0, 0, 0, 0, 0, 0.25f, 0.25f, 0.25f, PINK.r, PINK.g, PINK.b, 200, true, true, 2, false, nullptr, nullptr, false);
        if (d < 2.5f && !myCar() && ask(Key::E, "Help them up")) {
            g::SET_ENTITY_INVINCIBLE(pal, false, false); heal(); follow();
            gain(2); stats(); say(pal, "GENERIC_THANKS"); tell("is back on their feet.");
        }
    } else if (state == Driving) {
        if (ask(Key::G, "Stop driving")) { g::TASK_STAND_STILL(pal, 3000); follow(); }
    } else if (state == Hanging) {
        if (ask(Key::G, "Stop")) until = 0;
    } else if (!myCar() && d < 5 && watching(mine, theirs)) {
        hudBar((std::string(who()) + " trust").c_str(), trust / 100.0f);
        if (ask(Key::E, state == Waiting ? "Follow me" : "Wait here")) waitOrFollow();
        if (ask(Key::R, "Cover me")) cover();
        if (ask(Key::T, "Get the car")) getCar();
    }
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Partner";
        trust = std::clamp(std::atoi(settingRead("ModPartnerTrust").c_str()), 0, 100);
        rememberNumber("ModPartnerLook", &look, static_cast<int>(std::size(WHOS)));
        rememberNumber("ModPartnerGun", &weapon, static_cast<int>(std::size(GUNS)));
        std::vector<std::string> names;
        for (const auto &w : WHOS) names.push_back(w.name);
        p.items = {
            action("Call your partner", "They come to you from down the road.", callThem),
            action("Send them home", "Leaving them in trouble costs trust.", sendHome),
            choice("Partner", "Takes effect the next time you call.", &look, names, [] {}),
            choice("Their weapon", "What they carry.", &weapon, {"Pistol", "SMG", "Shotgun", "Rifle", "Bat"}, [] { if (pal && g::DOES_ENTITY_EXIST(pal)) arm(); }),
            action("Wait or follow", "Hold this spot, or stick with you.", waitOrFollow),
            action("You drive", "They drive to your map marker while you ride.", youDrive),
            action("Cover me", "They go after anyone fighting you.", cover),
            action("Get the car", "They bring your last car to you.", getCar),
            action("Distract people", "Draws the police or a crowd away.", distract),
            action("Sit and talk", "Time together builds trust.", [] { hang("WORLD_HUMAN_PICNIC", "WORLD_HUMAN_PICNIC", nullptr, 0); }),
            action("High five", "Gives armor once they trust you.", [] { hang("highfive_guy_a", "highfive_guy_b", "mp_ped_interaction", 50); }),
            action("Fist bump", "A quick one. Armor once they trust you.", [] { hang("handshake_guy_a", "handshake_guy_b", "mp_ped_interaction", 25); }),
            action("Dance", "A little party for two.", [] { hang("WORLD_HUMAN_PARTYING", "WORLD_HUMAN_PARTYING", nullptr, 0); }),
            action("Take a selfie", "Both of you, phones out.", [] { hang("WORLD_HUMAN_MOBILE_FILM_SHOCKING", "WORLD_HUMAN_CHEERING", nullptr, 0); }),
        };
    }
    return p;
}
}
const Mod partnerMod = {"Partner", "Someone to ride, rob and fight with you.", In::Six, page, tick, stop};
