// Nightlife: party spots after dark, drinks, dancing, arm wrestling, dares and door work.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {                                    // several of these files use the same names
enum { NONE, DANCE, ARM, DARE, DOOR };
static constexpr float SPOTS[][3] = {{-1850, -1231, 13}, {-1201, -1570, 4.6f}, {686, 577, 130}, {-1388, -586, 30}, {-565, 276, 83}, {1986, 3053, 47}};
static constexpr const char *CROWD[] = {"a_m_y_beach_01", "a_f_y_hipster_01", "a_m_y_hipster_01", "a_f_y_bevhills_01", "a_m_y_vinewood_01", "a_f_y_vinewood_02", "a_m_m_skater_01", "a_f_y_tourist_01"};
static constexpr const char *DOING[] = {"WORLD_HUMAN_PARTYING", "WORLD_HUMAN_PARTYING", "WORLD_HUMAN_DRINKING", "WORLD_HUMAN_PARTYING", "WORLD_HUMAN_DRINKING", "WORLD_HUMAN_MUSICIAN", "WORLD_HUMAN_HANG_OUT_STREET", "WORLD_HUMAN_PARTYING"};
static constexpr struct { const char *name; int bet; float push; } ARMS[] = {{"Tourist", 100, 0.04f}, {"Dock worker", 250, 0.07f}, {"Biker", 600, 0.1f}, {"Champion", 1500, 0.14f}};
static constexpr const char *STATIONS[] = {"RADIO_01_CLASS_ROCK", "RADIO_02_POP", "RADIO_03_HIPHOP_NEW", "RADIO_07_DANCE_01"};
static constexpr const char *STEPS[] = {"Step", "Spin", "Clap"};
static constexpr const char *CLIPSET = "move_m@drunk@verydrunk";

static Stuff party, extras, marks;
static bool spotsOn = true, blipsOn, loading, wobbly, warned, jumped;
static int gen, here = -1, doing, drinks, beat, want, score, streak, foe, dare, count, guest, right, listed, tipsy, guestPed, armPick, song;
static float arm;
static Vec3 custom, from;
static unsigned long long nextLook, soberAt, started, until;

static void quit() {                           // ends the game being played, not the party or the drinks
    ++gen;
    if (!doing) return;
    if (doing == DANCE || doing == ARM) { g::CLEAR_PED_TASKS(me()); posed = false; }
    doing = NONE; extras.clear(); guestPed = 0; activityEnd();
}
static void endParty() { ++gen; party.clear(); here = -1; }
static void sober() {
    drinks = 0; warned = false;
    if (!wobbly) return;
    wobbly = ::drunk = false;
    g::RESET_PED_MOVEMENT_CLIPSET(me(), 0.0f); g::STOP_GAMEPLAY_CAM_SHAKING(true);
}
static void stop() { quit(); endParty(); sober(); marks.clear(); }

static void gather(int spot) {
    endParty(); here = spot; loading = true;
    const int was = gen;
    const Vec3 at = spot == 6 ? custom : vec(SPOTS[spot][0], SPOTS[spot][1], SPOTS[spot][2]);
    for (int i = 0; i < 8 && was == gen; ++i) {
        const float a = i * 0.785f, d = 2.5f + i % 2;
        const int p = party.ped(CROWD[i], vec(at.x + std::sin(a) * d, at.y + std::cos(a) * d, at.z), 180 - a * 57.3f);
        if (was != gen) { party.drop(p); break; }
        if (!p) continue;
        g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, true);
        g::TASK_START_SCENARIO_IN_PLACE(p, DOING[i], 0, true);
    }
    loading = false;
}
static float far(int spot) {
    const Vec3 at = spot == 6 ? custom : vec(SPOTS[spot][0], SPOTS[spot][1], SPOTS[spot][2]);
    return apart(myPlace(), at);
}
static void look() {
    if (here == 6) { if (far(6) > 90) endParty(); return; }
    const int hour = g::GET_CLOCK_HOURS();
    int near = -1;
    if (spotsOn && (hour >= 20 || hour < 4)) for (int i = 0; i < 6; ++i) if (far(i) < 70) near = i;
    if (near == here) return;
    if (near < 0) endParty(); else gather(near);
}

static void drink(bool beer) {
    if (!needSix()) return;
    if (!pay(beer ? -12 : -5)) return toast("You can't afford it.");
    if (!beer) return toast("A cold soda. $5.");
    ++drinks; soberAt = playMs() + 90000;
    toast(drinks > 2 ? "That was one too many. The street is moving." : "A cold beer. $12.");
}

static void newBeat() { want = dice(3); until = playMs() + 1600; }
static void dance() {
    if (!needSix()) return;
    if (myCar()) return toast("Get out of the car first.");
    if (!activityStart("Dance", quit)) return;
    doing = DANCE; beat = score = streak = 0; posed = true; newBeat();
    g::TASK_START_SCENARIO_IN_PLACE(me(), "WORLD_HUMAN_PARTYING", 0, true);
}
static void wrestle() {
    if (!needSix()) return;
    if (myCar()) return toast("Get out of the car first.");
    if (cashNow() < ARMS[armPick].bet) return toast("You can't afford it.");
    if (!activityStart("Arm wrestling", quit)) return;
    if (!pay(-ARMS[armPick].bet)) return quit();
    doing = ARM; foe = armPick; arm = 0.5f; posed = true; started = playMs(); until = started + 30000;
}
static int stranger(const char *model) {
    const int was = gen;
    const int p = extras.ped(model, g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 0, 2.5f, 0), g::GET_ENTITY_HEADING(me()) + 180);
    if (was != gen) { extras.drop(p); return -1; }
    if (p) g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, true);
    return p;
}
static void takeDare() {
    if (!needSix()) return;
    if (myCar()) return toast("Get out of the car first.");
    if (!activityStart("Dare", quit)) return;
    loading = true;
    const int p = stranger("a_m_y_hipster_01");
    loading = false;
    if (p < 0) return;
    doing = DARE; dare = dice(3); count = 0; jumped = true; from = myPlace(); started = playMs();
    until = started + (dare == 2 ? 12000 : 20000);
}
static void newGuest() {
    listed = dice(2); tipsy = dice(4) == 0;
    loading = true;
    const int p = stranger(CROWD[guest % 8]);
    loading = false;
    if (p >= 0) guestPed = p;
}
static void door() {
    if (!needSix()) return;
    if (myCar()) return toast("Get out of the car first.");
    if (!activityStart("Door work", quit)) return;
    doing = DOOR; guest = right = 0; newGuest();
}

static void keep(const char *key, int value) { if (value > std::atoi(settingRead(key).c_str())) settingWrite(key, std::to_string(value)); }
static void reward(int cash, const char *what) {
    if (!pay(cash)) cash = 0;
    bigText(what, "You made " + money(cash));
}

static void play() {
    if (ask(Key::G, "Quit the game")) return quit();
    const auto now = playMs();
    if (doing == DANCE) {
        int got = -1;
        for (int i = 0; i < 3; ++i) if (ask(static_cast<Key>(i), STEPS[i])) got = i;
        hudLine("Now " + std::string(STEPS[want]), PINK);
        hudLine("Score " + std::to_string(score) + ", beat " + std::to_string(beat + 1) + " of 12");
        hudBar("Beat", (until - std::min(now, until)) / 1600.0f);
        if (got < 0 && now < until) return;
        if (got == want) { score += 100 + 10 * streak++; click("SELECT"); }
        else streak = 0;
        if (++beat < 12) return newBeat();
        keep("ModNightDance", score);
        const char *cheer = score >= 1500 ? "The crowd loves it" : score >= 700 ? "The crowd cheers" : "A few people clap";
        const int got_ = score;
        quit();
        return bigText(cheer, "Score " + std::to_string(got_));
    }
    if (doing == ARM) {
        const float phase = (now - started) % 1400 / 700.0f, mark = phase > 1 ? 2 - phase : phase;
        const bool sweet = mark > 0.7f;
        if (ask(Key::E, "Push")) arm += sweet ? 0.12f : -0.06f;
        arm -= ARMS[foe].push * std::min(g::GET_FRAME_TIME(), 0.1f);
        hudLine(std::string(ARMS[foe].name) + ". Push when the bar turns pink.");
        hudBar("Timing", mark, sweet ? PINK : GREY);
        hudBar("Your arm", arm, WHITE);
        if (arm >= 1) {
            const int bet = ARMS[foe].bet;
            keep("ModNightWins", std::atoi(settingRead("ModNightWins").c_str()) + 1);
            quit(); return reward(bet * 2, "You win");
        }
        if (arm <= 0 || now >= until) { quit(); toast("You lost the bet."); }
        return;
    }
    if (doing == DARE) {
        static constexpr const char *ASKED[] = {"Jump three times.", "Run 50 meters from here.", "Stand still until time is up."};
        hudLine(ASKED[dare], PINK);
        hudLine("Time " + clockOf(static_cast<int>((until - std::min(now, until)) / 1000)));
        const bool jump = held(22);
        if (jump && !jumped) ++count;
        jumped = jump;
        const float moved = apart(from, myPlace());
        const bool won = dare == 0 ? count >= 3 : dare == 1 ? moved >= 50 : now >= until && moved < 2;
        if (won) { const int cash = 200 + dare * 100; quit(); return reward(cash, "Dare done"); }
        if (now >= until || (dare == 2 && moved >= 2)) { quit(); toast("Dare failed."); }
        return;
    }
    if (guest < 5) {
        hudLine(listed ? "On the guest list." : "Not on the guest list.", PINK);
        hudLine(tipsy ? "Can barely stand." : "Seems fine.");
        hudLine("Guest " + std::to_string(guest + 1) + " of 5", GREY);
        const bool in = ask(Key::E, "Let in"), away = ask(Key::R, "Turn away");
        if (!in && !away) return;
        right += in == (listed && !tipsy);
        extras.drop(guestPed); guestPed = 0; ++guest;
        if (guest < 5) return newGuest();
        loading = true;
        const int p = stranger("a_m_m_skater_01");
        loading = false;
        if (p >= 0) { guestPed = p; if (p) g::TASK_START_SCENARIO_IN_PLACE(p, "WORLD_HUMAN_DRINKING", 0, true); }
        return;
    }
    hudLine("Throw out the troublemaker.", PINK);
    if (guestPed && g::DOES_ENTITY_EXIST(guestPed) && distanceTo(guestPed) > 4) return;
    if (ask(Key::T, "Throw out")) {
        const int cash = 200 + right * 150;
        quit(); reward(cash, "Shift done");
    }
}

static void tick() {
    const bool tooMany = drinks > 2;
    if (!spotsOn && !blipsOn && !doing && !drinks && here < 0 && marks.blips.empty()) return;
    if (loading) return;
    const auto now = playMs();
    if (drinks) {
        if (now >= soberAt) sober();
        else if (tooMany) {
            if (!wobbly) {
                g::REQUEST_ANIM_SET(CLIPSET);
                if (g::HAS_ANIM_SET_LOADED(CLIPSET)) {
                    wobbly = ::drunk = true;
                    g::SET_PED_MOVEMENT_CLIPSET(me(), CLIPSET, 1.0f); g::SHAKE_GAMEPLAY_CAM("DRUNK_SHAKE", 1.0f);
                }
            }
            if (!warned && myCar()) { warned = true; toast("You have had a few. Call a taxi."); }
        }
    }
    if (blipsOn && marks.blips.empty()) for (const auto &s : SPOTS) marks.blip(vec(s[0], s[1], s[2]), 93, 8, "Party spot");
    else if (!blipsOn && !marks.blips.empty()) marks.clear();
    if (now >= nextLook) { nextLook = now + 1000; look(); }
    if (doing) return play();
    if (here >= 0 && !activityOn() && !myCar() && far(here) < 12 && g::GET_ENTITY_SPEED(me()) < 1) {
        if (ask(Key::E, "Dance")) return dance();
        if (ask(Key::R, "Buy a beer")) return drink(true);
        if (ask(Key::T, "Take a dare")) return takeDare();
    }
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        remember("ModNightSpots", &spotsOn, true);
        remember("ModNightBlips", &blipsOn);
        p.title = "Nightlife";
        p.items = {
            toggle("Party spots", "Crowds gather at night, 8 pm to 4 am.", &spotsOn, [] { nextLook = 0; if (!spotsOn && here != 6) endParty(); }),
            toggle("Party blips", "Show the six party spots on the map.", &blipsOn, [] { if (!blipsOn) marks.clear(); }),
            action("Start a party", "Bring a crowd to where you stand outside.", [] {
                if (!needSix()) return;
                if (g::GET_INTERIOR_FROM_ENTITY(me())) return toast("Go outside first.");
                if (loading) return;
                custom = myPlace(); gather(6);
            }),
            action("End the party", "Send your crowd home.", [] { if (here < 0) return toast("No party is on."); endParty(); nextLook = playMs() + 60000; }),
            action("Dance", "Hit the shown step before the beat ends.", dance),
            choice("Arm wrestling", "Pick a rival and bet. Win double.", &armPick, {"Tourist $100", "Dock worker $250", "Biker $600", "Champion $1,500"}, wrestle, true),
            action("Take a dare", "A stranger pays for a small challenge.", takeDare),
            action("Work the door", "Check guests and throw out trouble.", door),
            choice("Request a song", "The DJ changes the radio station.", &song, {"Rock", "Pop", "Hip hop", "Dance"}, [] {
                if (!needSix()) return;
                g::SET_RADIO_TO_STATION_NAME(STATIONS[song]); toast("The DJ puts it on. Listen in a car.");
            }, true),
            action("Buy a soda", "Costs $5. Keeps your head clear.", [] { drink(false); }),
            action("Buy a beer", "Costs $12. More than two make you wobble.", [] { drink(true); }),
            action("Sober up", "Clear your head at once.", [] { sober(); toast("Your head is clear."); }),
            action("Quit the game", "Leave the dance, match, dare or shift.", [] { if (!doing) return toast("No game is running."); quit(); }),
            action("Best scores", "Your top dance score and arm wins.", [] {
                toast("Dance " + std::to_string(std::atoi(settingRead("ModNightDance").c_str())) + ", arm wrestling wins " + std::to_string(std::atoi(settingRead("ModNightWins").c_str())) + ".");
            }),
        };
    }
    return p;
}
}
const Mod nightMod = {"Nightlife", "Bars, dancing, drinks and dares.", In::Six, page, tick, stop};
