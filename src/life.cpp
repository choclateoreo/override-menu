// Realistic people: everyone nearby gets a personality and reacts to you, to trouble and to each other.
// Thinks about one person per frame, so a full street costs no more than an empty one.
#include "features.h"
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <map>

enum Kind { Shy, Calm, Nosy, Tough, Nice };
enum Doing { Nothing, Busy, GoFilm, GoHelp, HandsUp, GotOut, Arguing, Calling };
struct Person {
    Kind kind; Doing doing = Nothing; unsigned long long until = 0, idleAt = 0, calmAt = 0;
    int saw = 0, car = 0; bool walk = false, drove = false, back = false;
    int step = 0; unsigned long long gunAt = 0, honkAt = 0; bool sawCar = false, hurry = false;    // step: how far your staring got, they remember
};
static bool real;
static std::map<int, Person> people;
static std::vector<int> order_;
static struct { int id = 0; Vec3 at; unsigned long long until = 0; int body = 0, helpers = 0; } trouble;
static constexpr size_t MOST = 28;
static constexpr int MOST_BUSY = 9;            // the street should keep moving
static bool wet, flashy;                       // looked at once a second: rain, and you're in a sports car
static unsigned long long stareRest = 0;       // nobody new minds your eyes until then

bool peopleAreReal() { return real; }
float apart(Vec3 a, Vec3 b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }

// Pedestrian voices don't all have the same lines, and the game can't tell us which. So when a line doesn't start,
// play one that nearly every voice has. The share of voices with each line comes from the game's own files.
struct Spoken { int ped; const char *backup, *how; unsigned long long until; };
static std::vector<Spoken> spoken;
void say(int ped, const char *line, const char *backup, const char *how) {
    if (g::IS_ANY_SPEECH_PLAYING(ped)) return;
    g::PLAY_PED_AMBIENT_SPEECH_NATIVE(ped, line, how, 1);
    if (backup && spoken.size() < 8) spoken.push_back({ped, backup, how, nowMs() + 700});
}
static void backUps() {
    std::erase_if(spoken, [](const Spoken &s) {
        if (!g::DOES_ENTITY_EXIST(s.ped) || g::IS_ANY_SPEECH_PLAYING(s.ped)) return true;
        if (nowMs() < s.until) return false;
        g::PLAY_PED_AMBIENT_SPEECH_NATIVE(s.ped, s.backup, s.how, 1);
        return true;
    });
}
static constexpr const char *SHOUT = "SPEECH_PARAMS_FORCE_SHOUTED";
void gesture(int ped, const char *name) {
    const char *dict = g::IS_PED_MALE(ped) ? "gestures@m@standing@casual" : "gestures@f@standing@casual";
    if (!g::HAS_ANIM_DICT_LOADED(dict)) return g::REQUEST_ANIM_DICT(dict);
    g::TASK_PLAY_ANIM(ped, dict, name, 8, -8, -1, 48, 0, false, false, false);     // 48: arms only, on top of what they're doing
}
static void act(int ped, const char *scenario) { g::TASK_START_SCENARIO_IN_PLACE(ped, scenario, 0, true); }
static void now(Person &p, Doing what, int ms) { p.doing = what; p.until = nowMs() + ms; }
static void done(int ped, Person &p) { p.doing = Nothing; p.idleAt = nowMs() + 20000 + dice(40000); g::CLEAR_PED_TASKS(ped); }

static void walkStyle(int ped, Person &p) {
    static const char *const MEN[] = {"move_m@casual@a", "move_m@casual@d", "move_m@confident", "move_m@brave", "move_m@hurry@a"};
    static const char *const WOMEN[] = {"move_f@sassy", "move_f@posh@", "move_f@femme@", "move_f@hurry@a", "move_f@sad@a"};
    const char *style = (g::IS_PED_MALE(ped) ? MEN : WOMEN)[wet ? 4 - (g::IS_PED_MALE(ped) ? 0 : 1) : ped % 5];    // in the rain: the hurrying one
    if (!g::HAS_CLIP_SET_LOADED(style)) return g::REQUEST_CLIP_SET(style);
    g::SET_PED_MOVEMENT_CLIPSET(ped, style, 0.5f);
    p.walk = true;
}
static bool onPavement(Vec3 at) { Vec3 safe; return g::GET_SAFE_COORD_FOR_PED(at.x, at.y, at.z, true, &safe, 0) && apart(at, safe) < 3; }
bool watching(Vec3 mine, Vec3 theirs) {
    const float yaw = g::GET_GAMEPLAY_CAM_ROT(2).z * 0.0174533f, far = std::max(0.1f, apart(mine, theirs));
    return (-std::sin(yaw) * (theirs.x - mine.x) + std::cos(yaw) * (theirs.y - mine.y)) / far > 0.93f;
}

static void react(int ped, Person &p, Vec3 at) {
    const float d = apart(at, trouble.at);
    const auto face = [&](int ms) { g::TASK_TURN_PED_TO_FACE_COORD(ped, trouble.at.x, trouble.at.y, trouble.at.z, ms); };
    switch (p.kind) {
    case Shy:
        say(ped, "GENERIC_FRIGHTENED_HIGH", "GENERIC_SHOCKED_HIGH", SHOUT);
        g::TASK_SMART_FLEE_COORD(ped, trouble.at.x, trouble.at.y, trouble.at.z, 80, 15000, false, false);
        return now(p, Busy, 15000);
    case Nice:
        if (trouble.body && trouble.helpers < 2) {
            ++trouble.helpers;
            say(ped, "GENERIC_SHOCKED_HIGH", nullptr, SHOUT);
            g::TASK_FOLLOW_NAV_MESH_TO_COORD(ped, trouble.at.x, trouble.at.y, trouble.at.z, 2.0f, 12000, 1.2f, 0, 40000.0f);
            return now(p, GoHelp, 12000);
        }
        [[fallthrough]];
    case Nosy:
        if (d < 4) return;                      // too close to film; the game lets them back off
        face(1200);
        return now(p, GoFilm, 1200);
    case Calm: case Tough:
        say(ped, p.kind == Calm ? "GENERIC_SHOCKED_MED" : "GENERIC_CURSE_MED");
        face(5000); g::TASK_LOOK_AT_COORD(ped, trouble.at.x, trouble.at.y, trouble.at.z, 6000, 0, 2);
        return now(p, Busy, 5000);
    }
}
static void finish(int ped, Person &p, Vec3 at) {
    switch (p.doing) {
    case GoFilm: act(ped, "WORLD_HUMAN_MOBILE_FILM_SHOCKING"); return now(p, Busy, 12000 + dice(10000));
    case GoHelp:
        if (apart(at, trouble.at) > 4) break;
        act(ped, "CODE_HUMAN_MEDIC_TEND_TO_DEAD"); return now(p, Busy, 14000);
    case Calling:                               // still waving it about when the call goes through
        if (!myCar() && g::IS_PED_ARMED(me(), 4) && apart(at, g::GET_ENTITY_COORDS(me(), false)) < 30) crime(1, false);
        break;
    case HandsUp: g::TASK_SMART_FLEE_PED(ped, me(), 100, 15000, false, false); return now(p, Busy, 12000);
    case GotOut:
        g::TASK_TURN_PED_TO_FACE_ENTITY(ped, me(), 3000);
        if (p.kind == Tough) { say(ped, "PROVOKE_HIT_CAR", "GENERIC_INSULT_HIGH", SHOUT); g::TASK_COMBAT_PED(ped, me(), 0, 16); return now(p, Busy, 20000); }
        say(ped, "CRASH_GENERIC", p.kind == Nice ? "GENERIC_SHOCKED_HIGH" : "GENERIC_CURSE_HIGH", SHOUT); gesture(ped, "gesture_what_hard");
        return now(p, Arguing, 3000);
    case Arguing:
        if (p.car) {                            // one phone call about it, then back in and off
            act(ped, "WORLD_HUMAN_STAND_MOBILE");
            p.car = -p.car;                     // minus: ready to go back to it
            return now(p, Busy, 9000);
        }
        break;
    default: break;
    }
    if (p.car < 0 && g::DOES_ENTITY_EXIST(-p.car)) {
        const int car = -p.car;
        p.car = 0; p.back = true;
        g::CLEAR_PED_TASKS(ped); g::TASK_ENTER_VEHICLE(ped, car, 15000, -1, 1.0f, 1, nullptr);
        return now(p, Busy, 15000);
    }
    p.car = 0;
    done(ped, p);
}
// Staring: they stop, face you and speak, and it gets worse every few seconds until you look away.
struct Line { const char *say, *backup, *gesture; };
static constexpr int STEPS = 4;
static constexpr Line LINES[][STEPS] = {
    /* Shy   */ {{"GENERIC_FRIGHTENED_MED", "GENERIC_SHOCKED_MED", "gesture_easy_now"}, {"APOLOGY_NO_TROUBLE", "GENERIC_FRIGHTENED_MED", "gesture_easy_now"},
                 {"GENERIC_FRIGHTENED_HIGH", "GENERIC_SHOCKED_HIGH", "gesture_no_way"}, {"GENERIC_FRIGHTENED_HIGH", "GENERIC_SHOCKED_HIGH", nullptr}},
    /* Calm  */ {{"GENERIC_HOWS_IT_GOING", "GENERIC_HI", "gesture_what_soft"}, {"SEE_WEIRDO", "GENERIC_WHATEVER", "gesture_why"},
                 {"PROVOKE_GENERIC", "GENERIC_INSULT_MED", "gesture_displeased"}, {"GENERIC_CURSE_MED", "GENERIC_WHATEVER", "gesture_no_way"}},
    /* Nosy  */ {{"GENERIC_HI", "GENERIC_WHATEVER", "gesture_what_soft"}, {"PROVOKE_STARING", "GENERIC_INSULT_MED", "gesture_what_hard"},
                 {"SEE_WEIRDO", "GENERIC_INSULT_MED", "gesture_you_hard"}, {"SEE_WEIRDO_PHONE", "GENERIC_SHOCKED_MED", nullptr}},
    /* Tough */ {{"PROVOKE_STARING", "GENERIC_INSULT_MED", "gesture_what_hard"}, {"PROVOKE_GENERIC", "GENERIC_INSULT_HIGH", "gesture_you_hard"},
                 {"CHALLENGE_THREATEN", "GENERIC_CURSE_HIGH", "gesture_bring_it_on"}, {"FIGHT", "GENERIC_CURSE_HIGH", nullptr}},
    /* Nice  */ {{"GENERIC_HI", "GENERIC_HOWS_IT_GOING", "gesture_hello"}, {"GENERIC_HOWS_IT_GOING", "GENERIC_HI", "gesture_what_soft"},
                 {"GENERIC_WHATEVER", "GENERIC_SHOCKED_MED", "gesture_shrug_soft"}, {"GENERIC_BYE", "GENERIC_WHATEVER", "gesture_bye_soft"}}};
static struct { int ped = 0, step = 0; unsigned long long next = 0, seen = 0; bool begun = false; } stared;

static void lookedAway(Person *p) {
    if (p && stared.begun) { p->calmAt = nowMs() + 12000; stareRest = nowMs() + 6000; done(stared.ped, *p); }
    stared.ped = 0;
}
static void stareTick() {                      // every frame, for the one person you're looking at
    const int ped = stared.ped;
    const auto it = people.find(ped);
    if (it == people.end() || !g::DOES_ENTITY_EXIST(ped)) return lookedAway(nullptr);
    Person &p = it->second;
    if (g::IS_PED_DEAD_OR_DYING(ped, true) || g::IS_PED_RAGDOLL(ped) || g::IS_PED_FLEEING(ped) || g::IS_PED_IN_COMBAT(ped, 0) || p.doing) return lookedAway(nullptr);
    const Vec3 at = g::GET_ENTITY_COORDS(ped, false), mine = g::GET_ENTITY_COORDS(me(), false);
    const auto t = nowMs();
    if (apart(at, mine) < 8 && !myCar() && watching(mine, at)) stared.seen = t;
    if (t - stared.seen > 1500) return lookedAway(&p);
    if (t < stared.next) return;
    const Line &line = LINES[p.kind][stared.step];
    if (!stared.begun) { stared.begun = true;
        g::CLEAR_PED_TASKS(ped);
        g::TASK_TURN_PED_TO_FACE_ENTITY(ped, me(), -1); g::TASK_LOOK_AT_ENTITY(ped, me(), -1, 0, 2);
    }
    say(ped, line.say, line.backup);
    if (line.gesture) gesture(ped, line.gesture);
    stared.next = t + 3500 + dice(1000);
    p.step = std::min(++stared.step, 2);
    if (stared.step < STEPS && !(p.kind == Shy && stared.step == 3)) return;
    stared.ped = 0; p.calmAt = t + 30000; stareRest = t + 6000;      // that was the last straw
    if (p.kind == Tough) { g::TASK_COMBAT_PED(ped, me(), 0, 16); now(p, Busy, 25000); }
    else if (p.kind == Shy) { g::TASK_SMART_FLEE_PED(ped, me(), 40, 9000, false, false); now(p, Busy, 9000); }
    else if (p.kind == Nosy) { g::CLEAR_PED_TASKS(ped); act(ped, "WORLD_HUMAN_MOBILE_FILM_SHOCKING"); now(p, Busy, 12000); }
    else now(p, Busy, 2500);                   // finishes the gesture, then walks off
}
static void passTime(int ped, Person &p, Vec3 at, int busy) {
    if (!p.idleAt) { p.idleAt = nowMs() + 4000 + dice(40000); return; }
    if (nowMs() < p.idleAt) return;
    p.idleAt = nowMs() + static_cast<int>((15000 + dice(40000)) * pace());
    if (busy >= MOST_BUSY || wet || !onPavement(at)) return;      // nobody stops in the road or in the rain
    if (!dice(3) && g::DOES_SCENARIO_EXIST_IN_AREA(at.x, at.y, at.z, 12, true)) {          // a bench or a seat nearby
        g::TASK_USE_NEAREST_SCENARIO_TO_COORD(ped, at.x, at.y, at.z, 12, 30000);
        return now(p, Busy, 35000);
    }
    for (auto &[other, o] : people) {
        if (other == ped || o.doing || o.kind == Shy || !g::DOES_ENTITY_EXIST(other) || g::IS_PED_IN_ANY_VEHICLE(other, false) || g::IS_PED_USING_ANY_SCENARIO(other)) continue;
        if (apart(at, g::GET_ENTITY_COORDS(other, false)) > 4) continue;
        const int ms = 9000 + dice(9000);
        g::TASK_CHAT_TO_PED(ped, other, 16, 0, 0, 0, 0, 0); g::TASK_CHAT_TO_PED(other, ped, 16, 0, 0, 0, 0, 0);
        say(ped, "CHAT_STATE", "GENERIC_HI");
        now(p, Busy, ms); now(o, Busy, ms + 500);
        return;
    }
    static const char *const IDLE[] = {"WORLD_HUMAN_TOURIST_MAP", "WORLD_HUMAN_JOG_STANDING", "WORLD_HUMAN_STAND_MOBILE", "WORLD_HUMAN_STAND_MOBILE", "WORLD_HUMAN_SMOKING", "WORLD_HUMAN_AA_COFFEE", "WORLD_HUMAN_STAND_IMPATIENT", "WORLD_HUMAN_HANG_OUT_STREET"};
    act(ped, IDLE[dice(static_cast<int>(std::size(IDLE)))]);
    now(p, Busy, 8000 + dice(14000));
}
// You're on foot in front of a car that had to stop: nice ones let you cross, the rest lean on the horn.
static void inTheWay(int ped, Person &p) {
    const Vec3 mine = g::GET_ENTITY_COORDS(me(), false);
    if (apart(mine, g::GET_ENTITY_COORDS(ped, false)) > 9) return;
    const int car = g::GET_VEHICLE_PED_IS_IN(ped, false);
    if (!car || g::GET_PED_IN_VEHICLE_SEAT(car, -1, false) != ped || g::GET_ENTITY_SPEED(car) > 2) return;
    const Vec3 off = g::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(car, mine.x, mine.y, mine.z);
    if (off.y < 1.5f || std::abs(off.x) > 2.5f) return;
    p.honkAt = nowMs() + 12000;
    if (p.kind == Nice || p.kind == Nosy) { g::TASK_VEHICLE_TEMP_ACTION(ped, car, 1, 5000); say(ped, "GENERIC_HI", "GENERIC_HOWS_IT_GOING"); return; }
    g::START_VEHICLE_HORN(car, p.kind == Tough ? 1500 : 500, 0, false);
    say(ped, "BLOCKED_GENERIC", "GENERIC_INSULT_MED", SHOUT);
}
// A gun in your hand, not pointed at anyone yet.
static void seeGun(int ped, Person &p, bool someoneCalling) {
    p.gunAt = nowMs() + 45000;
    g::CLEAR_PED_TASKS(ped);
    if (p.kind == Shy) {
        say(ped, "GENERIC_FRIGHTENED_MED", "GENERIC_SHOCKED_MED", SHOUT);
        g::TASK_SMART_FLEE_PED(ped, me(), 40, 9000, false, false);
        return now(p, Busy, 9000);
    }
    g::TASK_TURN_PED_TO_FACE_ENTITY(ped, me(), 3000);
    if (p.kind == Tough) { say(ped, "DRAW_GUN", "GENERIC_INSULT_MED"); gesture(ped, "gesture_what_hard"); return now(p, Busy, 4000); }
    if (p.kind != Calm && !someoneCalling && !g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID())) {
        say(ped, "PHONE_CALL_COPS", "GENERIC_SHOCKED_HIGH");
        g::TASK_USE_MOBILE_PHONE_TIMED(ped, 9000);
        toast("Someone is calling about your gun. Put it away.");
        return now(p, Calling, 9000);
    }
    say(ped, "GUN_COOL", "GENERIC_SHOCKED_MED"); gesture(ped, "gesture_easy_now");
    now(p, Busy, 4000);
}
static void seeCar(int ped, Person &p) {
    p.sawCar = true;
    g::TASK_LOOK_AT_ENTITY(ped, myCar(), 5000, 0, 2);
    if (p.kind == Shy || p.kind == Tough) return;
    say(ped, "NICE_CAR", "GENERIC_HI");
    if (p.kind != Nosy) return;
    g::TASK_TURN_PED_TO_FACE_ENTITY(ped, myCar(), 1500);
    now(p, GoFilm, 1500);
}
static void think(int ped, Person &p, int busy) {
    if (g::IS_PED_RAGDOLL(ped) || g::IS_PED_FLEEING(ped) || (g::IS_PED_IN_COMBAT(ped, 0) && !p.doing)) return;    // the game has this one
    const bool driving = g::IS_PED_IN_ANY_VEHICLE(ped, false);
    if (driving && p.doing != GotOut) {
        if (!p.drove) {
            static constexpr float TEMPER[] = {0.0f, 0.25f, 0.4f, 1.0f, 0.1f}, SKILL[] = {0.4f, 0.9f, 0.6f, 0.8f, 1.0f};
            g::SET_DRIVER_AGGRESSIVENESS(ped, TEMPER[p.kind]); g::SET_DRIVER_ABILITY(ped, SKILL[p.kind]);
            p.drove = true;
        }
        if (p.back) { p.back = false; g::TASK_VEHICLE_DRIVE_WANDER(ped, g::GET_VEHICLE_PED_IS_IN(ped, false), 15, 786603); }
        p.doing = Nothing; p.car = 0;
        if (nowMs() > p.honkAt && !myCar()) inTheWay(ped, p);
        return;
    }
    const Vec3 at = g::GET_ENTITY_COORDS(ped, false), mine = g::GET_ENTITY_COORDS(me(), false);
    const float d = apart(at, mine);
    if (d < 15 && p.doing != HandsUp && nowMs() > p.calmAt && g::IS_PLAYER_FREE_AIMING_AT_ENTITY(g::PLAYER_ID(), ped) && g::IS_PED_ARMED(me(), 6)) {
        p.calmAt = nowMs() + 25000;
        say(ped, "GUN_BEG", "GENERIC_FRIGHTENED_HIGH", SHOUT);
        if (p.kind == Tough && dice(2)) { g::TASK_COMBAT_PED(ped, me(), 0, 16); return now(p, Busy, 20000); }
        if (p.kind == Shy) { g::TASK_COWER(ped, 9000); return now(p, Busy, 9000); }
        g::TASK_HANDS_UP(ped, 5000, me(), -1, false);
        return now(p, HandsUp, 5000);
    }
    if (p.doing == Calling && (myCar() || !g::IS_PED_ARMED(me(), 4))) {       // you put it away, so they drop the call
        say(ped, "GENERIC_THANKS", "GENERIC_WHATEVER"); toast("They put their phone down."); return done(ped, p);
    }
    if (p.doing) { if (nowMs() >= p.until) finish(ped, p, at); return; }
    if (d < 9 && nowMs() > p.gunAt && !myCar() && !activityOn() && g::IS_PED_ARMED(me(), 4))
        return seeGun(ped, p, std::any_of(people.begin(), people.end(), [](const auto &e) { return e.second.doing == Calling; }));
    if (nowMs() < trouble.until && p.saw != trouble.id && apart(at, trouble.at) < 35) { p.saw = trouble.id; return react(ped, p, at); }
    // Only when you stopped to look: walking past someone isn't staring.
    if (d < 6 && !stared.ped && nowMs() > p.calmAt && nowMs() > stareRest && !myCar() && watching(mine, at) && g::GET_ENTITY_SPEED(me()) < 1) {
        stared = {ped, p.step, nowMs() + 900, nowMs()}; return;
    }
    if (stared.ped == ped) return;
    if (g::IS_PED_USING_ANY_SCENARIO(ped)) return;                             // already sitting, working or smoking
    if (flashy && d < 12 && !p.sawCar) return seeCar(ped, p);
    if (p.hurry != wet) { p.walk = false; p.hurry = wet; }
    if (!p.walk) walkStyle(ped, p);
    passTime(ped, p, at, busy);
}

static void happened(Vec3 at, int body) {
    if (nowMs() < trouble.until && apart(at, trouble.at) < 12) return;         // the same one
    trouble = {trouble.id + 1, at, nowMs() + 25000, body, 0};
}
void driverCrashed(int car) {
    if (!real) return;
    happened(g::GET_ENTITY_COORDS(car, false), 0);
    const int ped = g::GET_PED_IN_VEHICLE_SEAT(car, -1, false);
    if (!ped || !g::DOES_ENTITY_EXIST(ped) || g::IS_PED_DEAD_OR_DYING(ped, true)) return;
    const auto it = people.find(ped);
    if (it == people.end() || it->second.doing) return;
    Person &p = it->second;
    p.saw = trouble.id;
    if (p.kind == Shy) { g::TASK_VEHICLE_DRIVE_WANDER(ped, car, 28, 786468); return; }      // panics and drives off
    g::TASK_LEAVE_VEHICLE(ped, car, 256);
    p.car = car;
    now(p, GotOut, 3000);
}
static void lookAround() {
    for (const auto &[ped, p] : people)         // someone who was fine a second ago
        if (g::DOES_ENTITY_EXIST(ped) && g::IS_PED_DEAD_OR_DYING(ped, true)) { happened(g::GET_ENTITY_COORDS(ped, false), ped); break; }
    wet = g::GET_RAIN_LEVEL() > 0.15f;
    const int car = myCar();
    flashy = false;
    if (car && g::GET_ENTITY_SPEED(car) < 5) { const int type = g::GET_VEHICLE_CLASS_FROM_NAME(g::GET_ENTITY_MODEL(car)); flashy = type == 6 || type == 7; }
    const auto near_ = closestPeds(45);
    std::erase_if(people, [&](const auto &e) { return std::find(near_.begin(), near_.end(), e.first) == near_.end(); });
    for (int ped : near_) {
        if (people.size() >= MOST) break;
        if (people.count(ped) || !g::IS_PED_HUMAN(ped)) continue;
        const int type = g::GET_PED_TYPE(ped);
        if (type == 6 || type == 20 || type == 21 || type == 27 || type == 29) continue;    // police, medics, firefighters and soldiers have a job to do
        static constexpr Kind MIX[] = {Shy, Shy, Calm, Calm, Calm, Nosy, Nosy, Tough, Nice, Nice};
        people[ped] = Person{MIX[dice(10)]};
    }
    order_.clear();
    for (const auto &e : people) order_.push_back(e.first);
}
static void letGo() {
    for (auto &[ped, p] : people) {
        if (!g::DOES_ENTITY_EXIST(ped)) continue;
        if (p.doing) g::CLEAR_PED_TASKS(ped);
        if (p.walk) g::RESET_PED_MOVEMENT_CLIPSET(ped, 0.5f);
    }
    people.clear(); order_.clear(); spoken.clear(); trouble.until = 0; stared.ped = 0; stareRest = 0;
}
void lifeTick() {
    static unsigned long long next = 0;
    static size_t turn = 0;
    backUps();
    if (!real || peopleAreFighting() || chaosLeft() || g::GET_MISSION_FLAG()) { if (!people.empty()) letGo(); return; }
    for (const char *dict : {"gestures@m@standing@casual", "gestures@f@standing@casual"}) if (!g::HAS_ANIM_DICT_LOADED(dict)) g::REQUEST_ANIM_DICT(dict);
    if (stared.ped) stareTick();
    if (nowMs() >= next) { next = nowMs() + 1000; return lookAround(); }        // never in the same frame as thinking
    if (order_.empty()) return;
    const auto it = people.find(order_[++turn % order_.size()]);
    if (it == people.end() || !g::DOES_ENTITY_EXIST(it->first) || g::IS_PED_DEAD_OR_DYING(it->first, true)) return;
    think(it->first, it->second, static_cast<int>(std::count_if(people.begin(), people.end(), [](const auto &e) { return e.second.doing != Nothing; })));
}
void lifeItems(Page &page) {
    remember("RealPeople", &real);
    page.items.insert(page.items.begin(), toggle("Realistic people", "They chat, film, help, argue and mind being stared at.", &real));
}
