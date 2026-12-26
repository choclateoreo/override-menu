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

enum Mood { HELLO, FAST, SMOOTH, CRASH, RAIN, NIGHT, MORNING, BEACH, HILLS, DESERT, CITY, IDLE, LAW, FIGHT, BIG, WORRIED, CLOSE };
static const char *const LINES[][5] = {
    {"Good to see you.", "I was getting bored.", "Where are we headed?", "You called, I came.", "What's the plan?"},
    {"You drive like we're late.", "Faster. I dare you.", "My stomach is two streets back.", "Eyes on the road, please.", "Now this is driving."},
    {"Look at you, driving nicely.", "I could fall asleep like this.", "Smooth. Who taught you?", "I like the quiet rides.", "No rush. It's a good day."},
    {"That was a wall.", "I felt that one in my teeth.", "The car did not enjoy that.", "You meant to do that, right?", "Next time I'm driving."},
    {"Should have brought a jacket.", "Rain. My favorite, said nobody.", "At least the streets get a wash.", "Careful, it's slippery.", "My shoes are ruined."},
    {"The city looks better at night.", "Past my bedtime. Not really.", "Night work pays better.", "All those lights.", "Keep close, it's dark out."},
    {"Too early for this.", "Breakfast first, trouble later.", "Morning. I need coffee.", "Sun's up. So are we.", "Nobody robs anyone before nine."},
    {"Smell that salt.", "We should just stay at the beach.", "Sand gets everywhere.", "That water looks good.", "I could live out here."},
    {"You can see everything from here.", "Rich people and their views.", "One day we get a house up here.", "Watch those bends.", "Fresh air. Feels strange."},
    {"Nothing out here but dust.", "Good place to hide something.", "My phone has no bars.", "It's so quiet out here.", "I'm already thirsty."},
    {"So much noise. I love it.", "Everyone here is in a hurry.", "I know a guy on this block.", "Smells like hot dogs.", "Keep your wallet close."},
    {"Are we waiting for something?", "I'm counting parked cars.", "You okay? You got quiet.", "Take your time. I guess.", "Say something. Anything."},
    {"Lights behind us. Go.", "Don't stop. Don't you dare.", "Lose them and dinner's on me.", "This is why we can't relax.", "Side streets. Trust me."},
    {"I've got your back.", "Wrong people to start with.", "Stay low, I'm with you.", "You take left, I take right.", "Let's finish this fast."},
    {"Did we just pull that off?", "That's how it's done.", "I'm still shaking.", "We make a good team.", "Remember this one."},
    {"You look rough. Sit a minute.", "Easy. You're hurt.", "Don't you fall down on me.", "Let's get you patched up.", "No more hero stuff today."},
    {"Glad it's you out here with me.", "I'd follow you anywhere. Mostly.", "Best partner I ever had.", "We've come a long way.", "You and me, same team."},
};
static const char *const YESTERDAY[] = {"", "Still thinking about that last job.", "My legs still hurt from that chase.",
    "Thanks for picking me up last time.", "I liked that fist bump. Don't tell.", "My neck still hurts from your driving."};
enum Memory { NOTHING, JOB, CHASE, HELPED, BUMP, WRECK };
static bool talks = true, texts = true;
static unsigned long long quietUntil;

static void speak(const std::string &line) { toast(std::string(who()) + ": " + line); }
// A short remark, never the same one twice in a row. unasked: nothing the player did set it off.
static void comment(Mood mood, bool unasked = false) {
    static int last[std::size(LINES)];
    if (!talks || nowMs() < quietUntil || (unasked && !mayHappen(40))) return;
    quietUntil = nowMs() + static_cast<unsigned long long>(15000 * pace());
    last[mood] = (last[mood] + 1 + dice(3)) % 5;
    speak(LINES[mood][last[mood]]);
    say(pal, "CHAT_STATE");
}
static void rememberThat(Memory m) {
    settingWrite("ModPartnerMemory", std::to_string(m));
    settingWrite("ModPartnerMemoryDay", std::to_string(g::GET_CLOCK_DAY_OF_MONTH()));
}
static void greet() {
    const int m = std::atoi(settingRead("ModPartnerMemory").c_str());
    if (talks && m > 0 && m < static_cast<int>(std::size(YESTERDAY)) && settingRead("ModPartnerMemoryDay") != std::to_string(g::GET_CLOCK_DAY_OF_MONTH())) {
        settingWrite("ModPartnerMemory", "0");
        speak(YESTERDAY[m]);
    } else if (talks) { quietUntil = 0; comment(trust >= 60 && dice(2) ? CLOSE : HELLO); }
    say(pal, "GENERIC_HI");
}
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
    g::SET_PED_CAN_TELEPORT_TO_GROUP_LEADER(pal, group, false);    // catchUp() does it, out of sight
    g::SET_GROUP_SEPARATION_RANGE(group, 9999.0f);
}
static void leave() { g::SET_PED_NEVER_LEAVES_GROUP(pal, false); g::REMOVE_PED_FROM_GROUP(pal); }
static void follow() { state = With; g::CLEAR_PED_TASKS(pal); join(); }

// Something to go and get: a text while you're apart, or a small job for two.
enum Lead { Nothing, Stash, Ride, View, PickUp, DropOff };
static Stuff lead;
static Lead kind;
static Vec3 spot;
static int item, bag;
static unsigned long long leadUntil, momentUntil, nextText, idleSince, guarded, bagAgain;
static bool idling, guarding, robbed;

static void endLead() { lead.clear(); kind = Nothing; item = 0; }
static void leadTo(Lead what, const char *name, float nearest, float farthest) {
    endLead();
    kind = what;
    spot = spotAway(nearest, farthest);
    lead.blip(spot, 1, 8, name, false);        // on the map, but your own route stays
    leadUntil = playMs() + 480000;
}
static void carryBag() {
    if (bag || !pal) return;
    const Vec3 at = g::GET_ENTITY_COORDS(pal, false);
    const int mine = gen, made = stuff.prop("p_ld_heist_bag_s_1", at, false);
    if (mine != gen || !made) return stuff.drop(made);
    bag = made;
    g::ATTACH_ENTITY_TO_ENTITY(bag, pal, g::GET_PED_BONE_INDEX(pal, 24818), -0.1f, -0.15f, 0, 0, 90, 0, false, false, false, true, 2, true, 0);
}
static void dropBag() { stuff.drop(bag); bag = 0; }

static void stop() {
    ++gen;
    if (state == Hanging) g::CLEAR_PED_TASKS(me());
    if (pal && g::DOES_ENTITY_EXIST(pal)) leave();
    state = Gone; pal = ride = stars = bag = 0; covering = busyBefore = idling = guarding = robbed = false; decoyAt = momentUntil = 0;
    if (kind == PickUp || kind == DropOff) activityEnd();
    endLead();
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

static bool makePal(Vec3 at) {
    const int mine = gen;
    const int ped = stuff.ped(WHOS[look].model, vec(at.x, at.y, at.z + 0.5f));
    if (mine != gen || !ped || pal) { stuff.drop(ped); return false; }   // stopped, or called twice while the model was loading
    settingWrite("ModPartnerMet", "1");
    pal = ped; state = Coming; until = nowMs() + 30000; nextMinute = nowMs() + 60000;
    g::SET_PED_RELATIONSHIP_GROUP_HASH(pal, g::GET_PED_RELATIONSHIP_GROUP_HASH(me()));
    g::SET_PED_DIES_WHEN_INJURED(pal, false);
    g::SET_PED_SUFFERS_CRITICAL_HITS(pal, false);
    g::SET_PED_FLEE_ATTRIBUTES(pal, 0, false);
    for (int yes : {0, 1, 2, 5, 46}) g::SET_PED_COMBAT_ATTRIBUTES(pal, yes, true);      // cover, cars, drive-bys, always fight
    stats(); heal(); arm();
    stuff.blipOn(pal, 1, 3, who());
    wheeling = false;
    return true;
}
static void callThem() {
    if (!needSix()) return;
    if (pal) return tell("is already with you.");
    const Vec3 at = spotAway(40, 60);
    const int mine = gen;
    if (!makePal(at)) { if (mine == gen && !pal) toast("Your partner couldn't make it. Try again."); return; }
    if (dice(2)) {
        const int car = stuff.car("sultan", at);
        if (mine != gen) return stuff.drop(car);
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
static void switchSeats() {
    if (!ready()) return;
    const int car = myCar();
    if (!car || !g::DOES_ENTITY_EXIST(car)) return toast("Get in a car with them first.");
    const int front = g::GET_PED_IN_VEHICLE_SEAT(car, 0, false), wheel = g::GET_PED_IN_VEHICLE_SEAT(car, -1, false);
    leave();
    if (state == Driving || wheel == pal) {
        g::CLEAR_PED_TASKS(pal);
        g::SET_PED_INTO_VEHICLE(pal, car, 0);
        g::SET_PED_INTO_VEHICLE(me(), car, -1);
        follow(); say(pal, "GENERIC_THANKS"); return tell("hands you the wheel.");
    }
    if (front && front != pal) { join(); return toast("The front seat is taken."); }
    g::SET_PED_INTO_VEHICLE(me(), car, 0);
    g::SET_PED_INTO_VEHICLE(pal, car, -1);
    g::SET_DRIVER_ABILITY(pal, 1.0f);
    if (g::IS_WAYPOINT_ACTIVE()) {
        const Vec3 to = g::GET_BLIP_INFO_ID_COORD(g::GET_FIRST_BLIP_INFO_ID(8));
        g::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(pal, car, to.x, to.y, to.z, 22.0f, 786603, 15.0f);
    } else g::TASK_VEHICLE_DRIVE_WANDER(pal, car, 16.0f, 786603);
    ride = car; state = Driving; until = nowMs() + 600000; decoyAt = 0;
    say(pal, "GENERIC_HI"); tell(g::IS_WAYPOINT_ACTIVE() ? "drives to your marker." : "takes you for a cruise.");
}
static void job() {
    if (!ready()) return;
    if (kind == PickUp || kind == DropOff) return toast("Finish the job you're on first.");
    if (!activityStart("Job for two", [] { dropBag(); endLead(); })) return;
    leadTo(PickUp, "Pick up", 150, 350);
    if (state != With) follow();
    speak("I know about a bag. Come on.");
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
    if (bonus) rememberThat(BUMP);
    momentUntil = 0; idling = false;
    if (bonus && trust >= 40) { g::SET_PED_ARMOUR(me(), bonus); tell("gives you some armor."); }
}
static void hangPick(int which) {
    if (which == 0) hang("WORLD_HUMAN_PICNIC", "WORLD_HUMAN_PICNIC", nullptr, 0);
    else if (which == 1) hang("handshake_guy_a", "handshake_guy_b", "mp_ped_interaction", 25);
    else if (which == 2) hang("highfive_guy_a", "highfive_guy_b", "mp_ped_interaction", 50);
    else if (which == 3) hang("WORLD_HUMAN_PARTYING", "WORLD_HUMAN_PARTYING", nullptr, 0);
    else if (which == 4) hang("WORLD_HUMAN_MOBILE_FILM_SHOCKING", "WORLD_HUMAN_CHEERING", nullptr, 0);
    else if (trust < 40) toast("A hug takes more trust. See the Trust page.");
    else hang("hugs_guy_a", "hugs_guy_b", "mp_ped_interaction", 75);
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
        if (ped == pal || !(g::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(me(), ped, true) || g::IS_PED_IN_COMBAT(ped, me()))) continue;
        g::CLEAR_ENTITY_LAST_DAMAGE_ENTITY(me());
        g::TASK_COMBAT_PED(pal, ped, 0, 16);
        idling = false; comment(FIGHT);
        return;
    }
}
// Keeps up without popping into view: only while you can't see them, to a place you aren't looking at.
static void catchUp(float far, int car) {
    static unsigned long long again = 0;
    if (nowMs() < again || far < (car ? 40 : 70) || g::IS_ENTITY_ON_SCREEN(pal)) return;
    again = nowMs() + 3000;
    if (car) {
        if (g::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(car) > 0) g::SET_PED_INTO_VEHICLE(pal, car, -2);
        return;
    }
    Vec3 to = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 0, -25.0f, 0);
    Vec3 safe{};
    if (g::GET_SAFE_COORD_FOR_PED(to.x, to.y, to.z, true, &safe, 16)) to = safe;
    else { float h = 0; if (!roadNear(to, &safe, &h)) return; to = safe; }
    if (g::IS_SPHERE_VISIBLE(to.x, to.y, to.z + 1, 1.5f)) return;
    g::SET_ENTITY_COORDS_NO_OFFSET(pal, to.x, to.y, to.z + 1, false, false, false);
    follow();
}
// In and out of the car with you, and a remark about how you drive.
static void cars(float far) {
    static unsigned long long enter = 0;
    static float before = 0; static int smooth = 0; static bool full = false;
    const int car = myCar();
    const bool in = g::IS_PED_IN_ANY_VEHICLE(pal, false);
    if (!car) {
        before = 0; smooth = 0; full = false;
        if (in && ride && g::DOES_ENTITY_EXIST(ride) && nowMs() >= enter) { enter = nowMs() + 3000; g::TASK_LEAVE_VEHICLE(pal, ride, 0); }
        return;
    }
    if (!g::DOES_ENTITY_EXIST(car)) return;
    if (!in) {
        if (far < 40 && nowMs() >= enter) {
            enter = nowMs() + 5000; ride = car; idling = false;
            if (g::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(car) == 0 && !full) { full = true; speak("No seat for me on that."); }
            else { g::CLEAR_PED_TASKS(pal); g::TASK_ENTER_VEHICLE(pal, car, 10000, -2, 2.0f, 1, nullptr); }
        }
        return;
    }
    ride = car;
    const float speed = g::GET_ENTITY_SPEED(car);
    if (before > 15 && speed < before * 0.4f && g::HAS_ENTITY_COLLIDED_WITH_ANYTHING(car)) { quietUntil = 0; comment(CRASH); rememberThat(WRECK); smooth = 0; }
    else if (speed > 40) { comment(FAST); smooth = 0; }
    else if (speed > 5 && speed < 22 && ++smooth > 240) { comment(SMOOTH, true); smooth = 0; }
    before = speed;
}
// Weather, the hour and where you are. One thing at a time, and only every so often.
static void notice() {
    static unsigned long long look_ = 0;
    static std::string zoneWas;
    if (!talks || nowMs() < look_) return;
    look_ = nowMs() + 20000;
    const char *z = g::GET_NAME_OF_ZONE(myPlace().x, myPlace().y, myPlace().z);
    const std::string zone = z ? z : "";
    const auto among = [&](const char *list) { return zone.size() > 2 && std::string(list).find(" " + zone + " ") != std::string::npos; };
    const int hour = g::GET_CLOCK_HOURS();
    if (g::GET_ENTITY_HEALTH(me()) > 0 && g::GET_ENTITY_HEALTH(me()) < 160) return comment(WORRIED, true);
    if (g::GET_RAIN_LEVEL() > 0.2f) return comment(RAIN, true);
    if (zone != zoneWas) {
        zoneWas = zone;
        if (among(" BEACH DELBE PBLUFF CHU PALCOV ")) return comment(BEACH, true);
        if (among(" VINE CHIL RICHM MTCHIL MTGORDO TONGVAH ")) return comment(HILLS, true);
        if (among(" DESRT SANDY ALAMO GRAPES HARMO ZANCUDO ")) return comment(DESERT, true);
        if (among(" DOWNT PBOX SKID TEXTI KOREAT ")) return comment(CITY, true);
    }
    if (hour >= 22 || hour < 5) return comment(NIGHT, true);
    if (hour >= 5 && hour < 10) return comment(MORNING, true);
}
// Standing around: they watch you, look about, check their phone. They never stand in the way.
static void live(float far) {
    static const char *IDLES[] = {"WORLD_HUMAN_STAND_MOBILE", "WORLD_HUMAN_HANG_OUT_STREET", "WORLD_HUMAN_STAND_IMPATIENT", "WORLD_HUMAN_TOURIST_MAP"};
    static unsigned long long act = 0;
    static int last = 0;
    if (myCar()) { idleSince = 0; return; }
    if (far < 0.9f && nowMs() >= act) {          // in your doorway: step back
        act = nowMs() + 2000;
        const Vec3 to = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 1.2f, -2.0f, 0);
        g::TASK_FOLLOW_NAV_MESH_TO_COORD(pal, to.x, to.y, to.z, 1.0f, 3000, 0.3f, 0, 0);
        idling = false; return;
    }
    if (g::GET_ENTITY_SPEED(me()) > 0.5f) {
        idleSince = 0;
        if (idling) { idling = false; g::CLEAR_PED_TASKS(pal); }
        return;
    }
    if (!idleSince) idleSince = nowMs();
    if (nowMs() - idleSince < 8000 || far > 12 || nowMs() < act) return;
    act = nowMs() + 12000;
    const int what = dice(4);
    if (what == 0) g::TASK_LOOK_AT_ENTITY(pal, me(), 4000, 0, 2);
    else if (what == 1) { gesture(pal, "gesture_shrug_soft"); comment(IDLE, true); }
    else if (!idling) { last = (last + 1 + dice(3)) % 4; idling = true; g::TASK_START_SCENARIO_IN_PLACE(pal, IDLES[last], 0, true); }
}
// During a store robbery they watch the door, keep people back and take a second bag.
static void robbery() {
    if (inStore() && held(25)) {
        guarded = nowMs();
        if (!guarding) {
            guarding = true; idling = false; quietUntil = nowMs() + 15000;
            speak("I've got the door.");
            for (int ped : closestPeds(12)) if (ped != pal && !isMine(ped)) { g::TASK_AIM_GUN_AT_ENTITY(pal, ped, 6000, false); break; }
        }
    } else if (guarding && !inStore()) { guarding = false; g::CLEAR_PED_TASKS(pal); }
}
static void escaped() {
    if (!robbed) { gain(3); comment(BIG); }
    else {
        const int share = 300 + dice(600);
        if (nowMs() >= bagAgain && nowMs() - calmedAt > 5000 && pay(share)) { bagAgain = nowMs() + 300000; gain(3); speak("Grabbed a second bag. " + money(share) + " for you."); }
        robbed = false; dropBag();
    }
    stats(); say(pal, "GENERIC_THANKS"); rememberThat(CHASE); momentUntil = nowMs() + 45000;
}
// Four times a second: hurt, falling behind, trust, and whatever they're busy with.
static void think() {
    if (g::IS_PED_DEAD_OR_DYING(pal, true)) { gain(-10); tell("didn't make it. They'll need time."); return stop(); }
    if (g::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(pal, me(), true)) { g::CLEAR_ENTITY_LAST_DAMAGE_ENTITY(pal); gain(-5); stats(); say(pal, "GENERIC_CURSE_MED"); tell("didn't like that. Trust went down."); }
    if (state != Down && g::GET_ENTITY_HEALTH(pal) < 150) {
        if (state == Hanging) g::CLEAR_PED_TASKS(me());
        leave(); g::SET_ENTITY_INVINCIBLE(pal, true, false);
        state = Down; covering = false; tell("is down. Go and help them up.");
    }
    if (state == Down) { g::SET_PED_TO_RAGDOLL(pal, 1500, 1500, 0, false, false, false); return; }
    const float far = distanceTo(pal);
    const int now = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
    if (state == With) {
        catchUp(far, myCar());
        cars(far);
        robbery();
        if (!guarding) { defend(); if (!now && !momentUntil) live(far); }
        if (far < 30) notice();
    }
    if (far < 30 && state != Coming && nowMs() >= nextMinute) { nextMinute = nowMs() + 60000; gain(1); stats(); dailyGift(); }
    if (!stars && now) {
        comment(LAW);
        if (guarded && nowMs() - guarded < 60000) { robbed = true; carryBag(); if (!pal) return; }
    }
    if (stars && !now && !decoyAt && far < 80) escaped();
    stars = now;
    if (busyBefore && !activityOn() && far < 60) { gain(2); stats(); comment(BIG); momentUntil = nowMs() + 45000; }
    busyBefore = activityOn();
    if (momentUntil && nowMs() >= momentUntil) momentUntil = 0;
}

// A text while you're apart. Only after you've met, and never on top of something else.
static void message() {
    if (!texts || kind != Nothing || nowMs() < nextText) return;
    if (!nextText) { nextText = nowMs() + static_cast<unsigned long long>(180000 * pace()); return; }
    nextText = nowMs() + 30000;
    if (settingRead("ModPartnerMet") != "1" || !mayHappen(300)) return;
    nextText = nowMs() + static_cast<unsigned long long>(420000 * pace());
    const int what = dice(pal ? 2 : 3);
    static const char *TEXTS[] = {"Found something for us. A bag nobody's watching.", "Found something for us. Keys are in it.", "Found something for us. Come and see the view."};
    leadTo(static_cast<Lead>(Stash + what), "Partner's find", 200, 450);
    speak(TEXTS[what]); click("Text_Arrive_Tone");
}
static void arrived() {
    gain(3); if (pal) stats();
    endLead();
}
static void follower() {                         // whatever the pink blip is for, four times a second
    const Vec3 mine = myPlace();
    const float d = std::hypot(mine.x - spot.x, mine.y - spot.y);
    if (playMs() >= leadUntil && d > 80) {
        const bool work = kind == PickUp || kind == DropOff;
        if (work) { activityEnd(); busyBefore = false; dropBag(); }
        toast(work ? "The job is off. Took too long." : "That find is gone now.");
        return endLead();
    }
    if (d > 70 || item) return;
    const int mineGen = gen;
    if (kind == Stash || kind == PickUp) {
        const int made = lead.prop("prop_money_bag_01", spot);
        if (mineGen != gen || (kind != Stash && kind != PickUp)) return lead.drop(made);
        item = made;
    } else if (kind == Ride) {
        const int made = lead.car("banshee", spot);
        if (mineGen != gen || kind != Ride) return lead.drop(made);
        item = made;
    } else if (kind == View && !pal && d < 50) {
        if (makePal(spot)) { state = Waiting; g::TASK_START_SCENARIO_IN_PLACE(pal, "WORLD_HUMAN_HANG_OUT_STREET", 0, true); }
    }
}
static void leadTick() {
    const Vec3 mine = myPlace();
    const float d = std::hypot(mine.x - spot.x, mine.y - spot.y);
    if (d < 60 && !myCar()) g::DRAW_MARKER(1, spot.x, spot.y, spot.z - 1.0f, 0, 0, 0, 0, 0, 0, 1.5f, 1.5f, 0.6f, PINK.r, PINK.g, PINK.b, 90, false, false, 2, false, nullptr, nullptr, false);
    const bool near = pal && distanceTo(pal) < 20;
    if (kind == Stash && d < 3 && !myCar()) {
        if (!ask(Key::E, "Take the bag")) return;
        const int got = (trust >= 60 ? 1200 : 500) + dice(800);
        if (pay(got)) toast("You found " + money(got) + ".");
        arrived();
    } else if (kind == Ride && item && myCar() == item) {
        lead.letGo(item); toast("A car from your partner. It's yours."); arrived();
    } else if (kind == View && d < 8 && !myCar() && pal) {
        if (!ask(Key::E, "Take it in")) return;
        arrived(); follow(); speak("Worth the trip, right?"); momentUntil = nowMs() + 45000; rememberThat(BUMP);
    } else if (kind == PickUp && d < 3 && !myCar()) {
        if (!near) return hudLine(std::string("Wait for ") + who());
        if (!ask(Key::E, "Pick up the bag")) return;
        leadTo(DropOff, "Drop off", 300, 700);
        carryBag(); speak("I'll carry it. You get us there.");
    } else if (kind == DropOff && d < 8) {
        if (!near) return hudLine(std::string("Wait for ") + who());
        const int got = (800 + dice(1000)) * (trust >= 80 ? 3 : 2) / 2;
        activityEnd(); busyBefore = false; dropBag();
        if (pay(got)) toast("Job done. Your half is " + money(got) + ".");
        rememberThat(JOB); momentUntil = nowMs() + 45000; gain(2); arrived();
    }
}
static void orders() {
    const bool timeUp = nowMs() >= until;
    if (state == Coming && (distanceTo(pal) < 10 || timeUp)) {
        if (wheeling) { g::TASK_LEAVE_VEHICLE(pal, ride, 0); stuff.letGo(ride); }
        state = With; join(); greet();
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
    if (kind != Nothing) leadTick();
    if (!pal) {
        if (nowMs() >= next) { next = nowMs() + 250; if (kind != Nothing) follower(); else message(); }
        return;
    }
    if (!g::DOES_ENTITY_EXIST(pal)) return stop();
    if (nowMs() >= next) {
        next = nowMs() + 250;
        think();
        if (!pal) return;
        orders();
        if (kind != Nothing) follower(); else if (state == Waiting && distanceTo(pal) > 150) message();
        if (!pal) return;
    }
    const Vec3 mine = myPlace(), theirs = g::GET_ENTITY_COORDS(pal, false);
    const float d = apart(mine, theirs);
    if (state == Down) {
        hudLine(std::string(who()) + " is down", PINK);
        g::DRAW_MARKER(0, theirs.x, theirs.y, theirs.z + 1.1f, 0, 0, 0, 0, 0, 0, 0.25f, 0.25f, 0.25f, PINK.r, PINK.g, PINK.b, 200, true, true, 2, false, nullptr, nullptr, false);
        if (d < 2.5f && !myCar() && ask(Key::E, "Help them up")) {
            g::SET_ENTITY_INVINCIBLE(pal, false, false); heal(); follow();
            gain(2); stats(); say(pal, "GENERIC_THANKS"); tell("is back on their feet.");
            rememberThat(HELPED); momentUntil = nowMs() + 30000;
        }
    } else if (state == Driving) {
        if (ask(Key::G, "Take the wheel")) switchSeats();
    } else if (state == Hanging) {
        if (ask(Key::G, "Stop")) until = 0;
    } else if (!myCar() && d < 2.2f && g::GET_ENTITY_SPEED(me()) < 0.5f && watching(mine, theirs)) {
        hudBar((std::string(who()) + " trust").c_str(), trust / 100.0f);
        const bool moment = momentUntil && state == With;
        if (ask(Key::E, moment ? (trust >= 40 ? "Hug" : "Fist bump") : state == Waiting ? "Follow me" : "Wait here")) {
            if (moment) hangPick(trust >= 40 ? 5 : 1); else waitOrFollow();
        }
        if (pal && ask(Key::R, covering ? "Relax" : "Cover me")) cover();
    }
}

static Page &trustPage() {
    static Page p;
    if (!p.title.empty()) return p;
    p.title = "Partner / Trust";
    p.open = [](Page &page) {
        page.items.clear();
        const auto row = [&](const char *label, const char *hint, const std::string &tag) { Item i = action(label, hint, [] {}); i.tag = tag; page.items.push_back(i); };
        const auto level = [&](const char *label, int at, const char *hint) { row(label, hint, trust >= at ? "Unlocked" : "At " + std::to_string(at)); };
        row("Trust now", "Higher trust makes them tougher and a better shot.", std::to_string(trust) + " of 100");
        level("Daily cut", 20, "A share of their money once a day.");
        level("Hugs and armor", 40, "A hug, and armor from bumps and hugs.");
        level("Better finds", 60, "Bags they text you about hold more.");
        level("Bigger share", 80, "Jobs for two pay half as much again.");
        row("Time together", "Stay close. Hang out for a bit more.", "+1");
        row("Finish something", "Any job, race or game with them near.", "+2");
        row("Help them up", "Get to them when they're down.", "+2");
        row("Escape or find", "Lose the police, or go to what they found.", "+3");
        row("Hurt them", "Hitting or shooting them.", "-5");
        row("Leave them", "Sending them home while they're in trouble.", "-10");
    };
    p.open(p);
    return p;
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
        static int hangs = 0;
        remember("ModPartnerTalk", &talks, true);
        remember("ModPartnerTexts", &texts, true);
        p.items = {
            action("Call your partner", "They come to you from down the road.", callThem),
            action("Send them home", "Leaving them in trouble costs trust.", sendHome),
            link("Trust", "What raises it and what it unlocks.", &trustPage()),
            action("Job for two", "Fetch a bag together and split the money.", job),
            choice("Hang out", "Stand by them, pick one and press Enter.", &hangs, {"Sit and talk", "Fist bump", "High five", "Dance", "Selfie", "Hug"}, [] { hangPick(hangs); }, true),
            action("Wait or follow", "Hold this spot, or stick with you.", waitOrFollow),
            action("Switch seats", "In a car, trade who is driving.", switchSeats),
            action("Get the car", "They bring your last car to you.", getCar),
            action("Cover me", "They go after anyone fighting you.", cover),
            action("Distract people", "Draws the police or a crowd away.", distract),
            choice("Partner", "Takes effect the next time you call.", &look, names, [] {}),
            choice("Their weapon", "What they carry.", &weapon, {"Pistol", "SMG", "Shotgun", "Rifle", "Bat"}, [] { if (pal && g::DOES_ENTITY_EXIST(pal)) arm(); }),
            toggle("Their comments", "Short remarks about what you're doing.", &talks),
            toggle("Their messages", "Texts you when they find something.", &texts),
        };
    }
    return p;
}
}
const Mod partnerMod = {"Partner", "Someone to ride, rob and fight with you.", In::Six, page, tick, stop};
