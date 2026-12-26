// Street talk: Flip people off, yell from the car, listen in.
#include "mods.h"
#include "natives.h"
#include <algorithm>

namespace {                                    // several of these files use the same names
enum Act { NoAct, Ask, Listen, Tip, Flip, Yell, Compliment };
struct Known { int ped, feeling; unsigned long long again; };
static constexpr const char *GOSSIP[] = {"\"My neighbor irons his socks. Every single one.\"", "\"She paid for a gym and only uses the parking.\"",
    "\"I saw a seagull steal a whole hot dog. Calm as anything.\"", "\"He says it's a diet. It's just smaller plates of cake.\"",
    "\"Our landlord named the boiler Kevin.\"", "\"Nobody at work knows what Gary does. Not even Gary.\""};
static constexpr struct { const char *name; float x, y, z; } PLACES[] = {{"the pier", -1850, -1230, 13}, {"the observatory", -430, 1180, 325},
    {"the airport", -1035, -2730, 20}, {"the beach", -1220, -1500, 4}, {"Sandy Shores", 1850, 3700, 34}};
static constexpr float STORES[][3] = {{25.7f, -1347.3f, 29.5f}, {-47.5f, -1757.5f, 29.4f}, {1163.4f, -323.8f, 69.2f}, {-707.4f, -914.6f, 19.2f}, {1961.5f, 3740.7f, 32.3f}};

static bool prompts = true, remembers = true, crowds = true;
static Stuff stuff;
static std::vector<Known> known;
static std::vector<int> around;
static int target, targetCar, tipBlip, tipCar, gen;
static bool pair_, musician, wantCar, coming;
static Vec3 carAt;
static unsigned long long scanAt, quietUntil, tipUntil;

static void clearTip() { stuff.clear(); tipBlip = tipCar = 0; wantCar = false; tipUntil = 0; }
static void stop() { ++gen; clearTip(); around.clear(); target = targetCar = 0; }

static Known *find(int ped) { for (Known &k : known) if (k.ped == ped) return &k; return nullptr; }
static void memorize(int ped, int feeling) {
    if (!remembers) return;
    if (Known *k = find(ped)) { k->feeling = feeling; k->again = playMs() + 30000; return; }
    if (known.size() >= 12) known.erase(known.begin());
    known.push_back({ped, feeling, playMs() + 30000});
}
static void crowd(int but) {
    if (!crowds) return;
    int n = 0;
    for (int p : around) {
        if (p == but || !alive(p) || distanceTo(p) > 10) continue;
        g::TASK_LOOK_AT_ENTITY(p, me(), 3000, 0, 2);
        say(p, "GENERIC_SHOCKED_MED", "GENERIC_WHATEVER");
        if (++n == 3) break;
    }
}
static void gestureAt(const char *dict) { if (loadAnim(dict)) play(me(), dict, "idle_a", 49, 1800); }

static void flip(int ped, int car, bool finger = true) {
    if (finger) gestureAt(car ? "anim@mp_player_intincarfingerstd@ds@" : "anim@mp_player_intupperfinger");
    say(me(), "GENERIC_INSULT_HIGH", "GENERIC_INSULT_MED");
    if (!alive(ped)) return;                   // the animation may have taken a moment
    memorize(ped, -1);
    g::TASK_LOOK_AT_ENTITY(ped, me(), 4000, 0, 2);
    say(ped, "GENERIC_INSULT_HIGH", "GENERIC_CURSE_HIGH");
    const int how = dice(4);
    if (car && g::DOES_ENTITY_EXIST(car)) {
        if (how == 0) { g::START_VEHICLE_HORN(car, 2500, joaat("HELDDOWN"), false); toast("They lean on the horn."); }
        else if (how == 1) { g::TASK_VEHICLE_DRIVE_WANDER(ped, car, 30, 786468); toast("They drive off."); }
        else if (how == 2) { g::TASK_COMBAT_PED(ped, me(), 0, 16); toast("They're getting out. Watch yourself."); }
        else toast("They yell right back.");
    } else {
        if (how == 0) { g::TASK_COMBAT_PED(ped, me(), 0, 16); toast("They want a fight."); }
        else if (how == 1) { g::TASK_SMART_FLEE_PED(ped, me(), 40, 8000, false, false); toast("They hurry away."); }
        else { g::TASK_TURN_PED_TO_FACE_ENTITY(ped, me(), 3000); toast("They yell right back."); }
        crowd(ped);
    }
}
static void compliment(int ped) {
    say(me(), "GENERIC_HOWS_IT_GOING", "GENERIC_HI");
    gesture(me(), "gesture_hello");
    g::TASK_LOOK_AT_ENTITY(ped, me(), 4000, 0, 2);
    say(ped, "GENERIC_THANKS", "GENERIC_HI");
    memorize(ped, 1);
    toast("They liked that.");
}
static void directions(int ped) {
    const auto &to = PLACES[dice(5)];
    say(me(), "GENERIC_HI");
    g::TASK_TURN_PED_TO_FACE_ENTITY(ped, me(), 3000);
    gesture(ped, "gesture_point");
    clearTip(); tipUntil = playMs() + 180000; tipBlip = stuff.blip(vec(to.x, to.y, to.z), 1, 8, to.name, true);
    memorize(ped, 1);
    toast(std::string("They point the way to ") + to.name + ". Follow the pink route.");
}
static void listen() {
    const int what = dice(4);
    if (what > 1) return toast(GOSSIP[dice(6)]);
    clearTip();
    tipUntil = playMs() + 180000;
    if (what == 0) {
        const auto &s = STORES[dice(5)];
        tipBlip = stuff.blip(vec(s[0], s[1], s[2]), 1, 8, "Store with a safe");
        toast("\"That store keeps a safe out back.\"");
    } else {
        carAt = spotAway(150, 400); wantCar = true;
        tipBlip = stuff.blip(carAt, 1, 8, "Fancy car");
        toast("\"Someone left a fancy car parked, just sitting there.\"");
    }
}
static void tipMusician(int ped) {
    if (cashNow() < 20 || !pay(-20)) return toast("You can't afford it.");
    say(ped, "GENERIC_THANKS", "GENERIC_HI");
    memorize(ped, 1);
    toast("You tipped $20.");
}

static void tips() {
    if (!tipUntil) return;
    if (playMs() > tipUntil || (tipCar && myCar() == tipCar)) return clearTip();
    if (wantCar && !coming && apart(myPlace(), carAt) < 150) {
        coming = true;
        const int was = gen;
        const int car = stuff.car("adder", carAt);
        coming = false;
        if (was != gen) return stuff.drop(car);
        wantCar = false; tipCar = car;
    }
}

// A quarter of a second apart: who's there, and who you're looking at.
static void look() {
    around = nearbyPeds(12);
    target = targetCar = 0; pair_ = musician = false;
    const Vec3 mine = myPlace();
    const bool driving = myCar() != 0;
    float best = driving ? 7.0f : 8.0f;
    for (int p : around) {
        if (!alive(p) || isMine(p) || !g::IS_PED_HUMAN(p)) continue;
        const Vec3 at = g::GET_ENTITY_COORDS(p, false);
        const float d = apart(mine, at);
        if (Known *k = find(p); k && d < 8 && playMs() > k->again) {
            k->again = playMs() + 60000;
            g::TASK_LOOK_AT_ENTITY(p, me(), 3000, 0, 2);
            if (k->feeling > 0) { say(p, "GENERIC_HI"); gesture(p, "gesture_hello"); toast("Someone you were nice to waves."); }
            else { say(p, "GENERIC_INSULT_MED"); toast("Someone remembers you, and not fondly."); }
        }
        const bool seated = g::IS_PED_IN_ANY_VEHICLE(p, false);
        // on foot the walk-up talk has everyone closer than 2.6 m
        if (d >= best || (driving ? !seated : seated || d < 2.6f || !watching(mine, at))) continue;
        best = d; target = p;
    }
    if (!target) return;
    if (driving) {
        const int car = g::GET_VEHICLE_PED_IS_IN(target, false);
        if (car && g::GET_PED_IN_VEHICLE_SEAT(car, -1, false) == target) targetCar = car;
        else target = 0;
        return;
    }
    musician = g::IS_PED_USING_SCENARIO(target, "WORLD_HUMAN_MUSICIAN");
    const Vec3 at = g::GET_ENTITY_COORDS(target, false);
    for (int p : around) if (p != target && alive(p) && apart(at, g::GET_ENTITY_COORDS(p, false)) < 2 && g::IS_PED_STILL(p) && g::IS_PED_STILL(target)) pair_ = true;
}

static void tick() {
    tips();
    if (!prompts) return;
    if (posed || handsBusy() || playMs() < quietUntil) return;
    const int car = myCar();
    if (g::GET_ENTITY_SPEED(car ? car : me()) > (car ? 3.0f : 0.5f) || g::IS_PED_ARMED(me(), 4) || g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) > 0 || activityOn()) return;
    if (playMs() >= scanAt) { scanAt = playMs() + 250; look(); }
    static int seen; static unsigned long long since;      // only once you stay with someone, and not forever: look away or do something and it starts over
    if (!alive(target)) { seen = 0; return; }
    if (target != seen) { seen = target; since = playMs(); }
    if (playMs() - since < 1200 || playMs() - since > 8000) return;
    Act act = NoAct;
    if (car) {
        if (targetCar && ask(Key::R, "Flip off the driver")) act = Flip;
        if (targetCar && ask(Key::T, "Yell at them")) act = Yell;
    } else {
        if (ask(Key::E, musician ? "Tip $20" : pair_ ? "Listen in" : "Ask directions")) act = musician ? Tip : pair_ ? Listen : Ask;
        if (ask(Key::R, "Flip them off")) act = Flip;
        if (ask(Key::T, "Compliment them")) act = Compliment;
    }
    if (act == NoAct) return;
    seen = 0;
    quietUntil = playMs() + 3000;
    const int ped = target;
    target = 0;
    if (act == Flip || act == Yell) flip(ped, targetCar, act == Flip);
    else if (act == Compliment) compliment(ped);
    else if (act == Ask) directions(ped);
    else if (act == Listen) listen();
    else tipMusician(ped);
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Street talk";
        remember("ModChatterPrompts", &prompts, true);
        remember("ModChatterRemember", &remembers, true);
        remember("ModChatterCrowd", &crowds, true);
        p.items = {
            toggle("Talk prompts", "Look at someone a few steps away, or a driver.", &prompts),
            toggle("People remember you", "The last 12 wave at you or hold a grudge.", &remembers),
            toggle("Crowds react", "People nearby notice when you're rude.", &crowds),
            action("Who remembers you", "Count your friends and grudges.", [] {
                const auto nice = std::count_if(known.begin(), known.end(), [](const Known &k) { return k.feeling > 0; });
                toast(std::to_string(nice) + " like you. " + std::to_string(known.size() - nice) + " hold a grudge.");
            }),
            action("Forget everyone", "Start with a clean name.", [] { known.clear(); toast("Nobody remembers you."); }),
            action("Drop the tip", "Remove the tip you overheard from the map.", [] { clearTip(); toast("Tip forgotten."); })};
    }
    return p;
}
}
const Mod chatterMod = {"Street talk", "Flip people off, yell from the car, listen in.", In::Six, page, tick, stop};
