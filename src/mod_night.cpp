// Nightlife: party spots, a dance game, arm wrestling, a night out from place to place and a ride home.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {                                    // several of these files use the same names
enum { NONE, DANCE, BATTLE, ARM, DOOR, RIDE };
static constexpr float SPOTS[][3] = {{-1850, -1231, 13}, {-1201, -1570, 4.6f}, {686, 577, 130}, {-1388, -586, 30}, {-565, 276, 83}, {1986, 3053, 47}};
static constexpr float HOMES[][3] = {{-814, 180, 72}, {8, 540, 176}, {1981, 3815, 32}};
static constexpr const char *CROWD[] = {"a_m_y_beach_01", "a_f_y_hipster_01", "a_m_y_hipster_01", "a_f_y_bevhills_01", "a_m_y_vinewood_01", "a_f_y_vinewood_02", "a_m_m_skater_01", "a_f_y_tourist_01"};
static constexpr const char *DANCES[] = {"anim@amb@nightclub@mini@dance@dance_solo@male@var_a@", "anim@amb@nightclub@mini@dance@dance_solo@female@var_a@"};
static constexpr const char *DJ_DICT = "anim@amb@nightclub@djs@dixon@";
static constexpr const char *ARM_DICT = "mini@arm_wrestling";
static constexpr struct { const char *name; int bet; float push; } ARMS[] = {{"Tourist", 100, 0.04f}, {"Dock worker", 250, 0.07f}, {"Biker", 600, 0.1f}, {"Champion", 1500, 0.14f}};
static constexpr const char *STEPS[] = {"Step", "Spin", "Clap"};
static constexpr const char *MOVES[] = {"med_center", "high_left_up", "high_center"};
static constexpr const char *CLIPSET = "move_m@drunk@verydrunk";
static constexpr float BEAT = 1500;            // ms; the bar is pink from 60% to 90% of it, perfect in the middle

static Stuff party, extras, goal, marks;
static bool spotsOn = true, blipsOn, loading, wobbly, warned, pressed, floorNear, faded;
static int gen, here = -1, doing, drinks, beat, want, score, rivalScore, streak, hit, foe, guest, right, listed, tipsy, guestPed, rival, armPick;
static int stage, stops[3], wins, driver, taxi;
static bool offer;
static float arm;
static Vec3 custom, home;
static unsigned long long nextLook, soberAt, started, until, linger, fadeAt;

static Vec3 spotAt(int spot) { return spot == 6 ? custom : vec(SPOTS[spot][0], SPOTS[spot][1], SPOTS[spot][2]); }
static float far(int spot) { return apart(myPlace(), spotAt(spot)); }
static bool vip() { return std::atoi(settingRead("ModNightVip").c_str()) > 0; }

static void unfade() { if (faded) g::DO_SCREEN_FADE_IN(800); faded = false; fadeAt = 0; }
static void quit() {                           // ends the game being played, not the party or the drinks
    ++gen; unfade();
    if (!doing) return;
    if (doing == RIDE) { if (myCar() && myCar() == taxi) g::TASK_LEAVE_VEHICLE(me(), taxi, 0); }
    else if (doing != DOOR) g::CLEAR_PED_TASKS(me());
    posed = false; doing = NONE; extras.clear(); guestPed = rival = driver = taxi = 0; activityEnd();
}
static void endParty() { ++gen; party.clear(); here = -1; }
static void endNight() { stage = 0; offer = false; goal.clear(); }
static void sober() {
    drinks = 0; warned = false;
    if (!wobbly) return;
    wobbly = ::drunk = false;
    g::RESET_PED_MOVEMENT_CLIPSET(me(), 0.0f); g::STOP_GAMEPLAY_CAM_SHAKING(true);
}
static void stop() { quit(); endParty(); endNight(); sober(); extras.clear(); marks.clear(); linger = 0; }

static void groove(int ped, int i, const char *move) { play(ped, DANCES[i % 2], move, 1, -1); }
static void gather(int spot) {
    endParty(); here = spot; loading = true;
    const int was = gen;
    const Vec3 at = spotAt(spot);
    loadAnim(DANCES[0]); loadAnim(DANCES[1]); loadAnim(DJ_DICT);
    const auto person = [&](const char *model, float x, float y, float heading) {
        if (was != gen) return 0;
        const int p = party.ped(model, vec(at.x + x, at.y + y, at.z), heading);
        if (was != gen) { party.drop(p); return 0; }
        if (p) g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, true);
        return p;
    };
    const auto thing = [&](const char *model, float x, float y) {
        if (was != gen) return;
        const int e = party.prop(model, vec(at.x + x, at.y + y, at.z - 1));
        if (was != gen) return party.drop(e);
        if (e) g::PLACE_OBJECT_ON_GROUND_PROPERLY(e);
    };
    for (int i = 0; i < 6; ++i) {                                    // a circle of dancers, facing in
        const float a = i * 1.047f;
        const int p = person(CROWD[i], std::sin(a) * 2.6f, std::cos(a) * 2.6f, 180 - a * 57.3f);
        if (p) groove(p, i, MOVES[i % 3]);
    }
    if (const int p = person("a_m_y_hipster_01", 0, 5, 180)) play(p, DJ_DICT, "dixn_dance_cntr_b_headphones", 1, -1);
    thing("prop_dj_deck_01", 0, 4.2f); thing("prop_speaker_06", -1.6f, 4.6f); thing("prop_speaker_06", 1.6f, 4.6f);
    if (const int p = person("s_m_m_bouncer_01", -6, 0, 270)) g::TASK_START_SCENARIO_IN_PLACE(p, "WORLD_HUMAN_GUARD_STAND", 0, true);
    for (int i = 0; i < 2; ++i) if (const int p = person(CROWD[6 + i], -6.5f, -1.4f - i * 1.3f, 0)) g::TASK_START_SCENARIO_IN_PLACE(p, "WORLD_HUMAN_STAND_MOBILE", 0, true);
    static constexpr float PARK[][2] = {{8, -2}, {0, -9}, {-10, 5}};
    for (const auto &o : PARK) {                                     // one nice car, only where it's well off the road
        const Vec3 p = vec(at.x + o[0], at.y + o[1], at.z);
        Vec3 road; float heading = 0;
        if (was != gen || (roadNear(p, &road, &heading) && apart(p, road) < 5)) continue;
        const int c = party.car("carbonizzare", p, heading);
        if (was != gen) party.drop(c);
        break;
    }
    loading = false;
}
static void look() {
    const Vec3 mine = myPlace();
    const auto from = [&](int s) { return apart(mine, spotAt(s)); };
    floorNear = here >= 0 && from(here) < 40;
    if (here == 6) { if (from(6) > 90) endParty(); return; }
    const int hour = g::GET_CLOCK_HOURS();
    int near = -1;
    if (stage && from(stops[stage - 1]) < 70) near = stops[stage - 1];
    else if (spotsOn && (hour >= 22 || hour < 4)) for (int i = 0; i < 6; ++i) if (from(i) < 70) near = i;
    if (near == here) return;
    if (near < 0) return endParty();
    if ((stage && near == stops[stage - 1]) || mayHappen(30)) gather(near);
}
static void lights(unsigned long long now) {
    const Vec3 at = spotAt(here);
    const bool flip = now / 500 % 2;
    for (int i = 0; i < 2; ++i) {
        const Tint c = (i == 0) == flip ? PINK : WHITE;
        g::DRAW_LIGHT_WITH_RANGE(at.x + (i ? 3.0f : -3.0f), at.y, at.z + 2, c.r, c.g, c.b, 9, 2);
    }
}

static void stopDone(bool won) {               // one stop of the night out is over
    if (!stage || here != stops[stage - 1]) return;
    wins += won; goal.clear();
    if (++stage <= 3) {
        goal.blip(spotAt(stops[stage - 1]), 93, 8, "Next stop", true);
        return toast(stage == 2 ? "Next stop, arm wrestling. Follow the pink route." : "Last stop, a dance battle. Follow the pink route.");
    }
    endNight(); offer = true;
    int cash = (500 + wins * 1000) * (vip() ? 2 : 1);
    if (!pay(cash)) cash = 0;
    bigText("A night to remember", "You made " + money(cash), 5000);
}
static void nightOut() {
    if (!needSix()) return;
    if (stage) { endNight(); return toast("Your night out is off."); }
    int first = 0;
    for (int i = 1; i < 6; ++i) if (far(i) < far(first)) first = i;
    stops[0] = first; stops[1] = (first + 1 + dice(2)) % 6; stops[2] = (first + 3 + dice(3)) % 6;
    stage = 1; wins = 0; offer = false; nextLook = 0;
    goal.clear(); goal.blip(spotAt(first), 93, 8, "First stop", true);
    toast("Three stops tonight. First, dance. Follow the pink route.");
}

static void drink(bool beer) {
    if (!needSix()) return;
    if (!pay(beer ? -12 : -5)) return toast("You can't afford it.");
    if (!beer) return toast("A cold soda. $5.");
    ++drinks; soberAt = playMs() + 45000;
    toast(drinks > 2 ? "The street is moving. Your legs have their own plan." : drinks == 2 ? "You are sure you dance very well now." : "A cold beer. $12.");
}

static void newBeat() { want = dice(3); started = playMs(); pressed = false; }
static bool onFoot() { if (!myCar()) return true; toast("Get out of the car first."); return false; }
static int stranger(const char *model, float ahead = 2.5f) {
    const int was = gen;
    const int p = extras.ped(model, g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 0, ahead, 0), g::GET_ENTITY_HEADING(me()) + 180);
    if (was != gen) { extras.drop(p); return -1; }
    if (p) g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, true);
    return p;
}
static bool begin(const char *name, int game) {
    if (!needSix() || !onFoot() || !activityStart(name, quit)) return false;
    extras.clear(); linger = 0; rival = 0; doing = game;
    return true;
}
static void startDance(bool battle) {
    if (!begin(battle ? "Dance battle" : "Dance", battle ? BATTLE : DANCE)) return;
    posed = true; beat = score = rivalScore = streak = hit = 0;
    loading = true;
    const int was = gen;
    loadAnim(DANCES[0]); loadAnim(DANCES[1]);
    if (battle && was == gen) { const int p = stranger("a_f_y_hipster_01"); rival = std::max(p, 0); }
    loading = false;
    if (!doing) return;
    if (rival) groove(rival, 1, "med_center");
    groove(me(), 0, "med_center"); newBeat();
}
static void dance() { startDance(false); }  static void battle() { startDance(true); }
static void wrestle() {
    if (!needSix() || !onFoot()) return;
    const int bet = ARMS[armPick].bet;
    if (cashNow() < bet) return toast("You can't afford it.");
    if (!begin("Arm wrestling", ARM)) return;
    loading = true;
    const int was = gen;
    loadAnim(ARM_DICT);
    int p = -1;
    if (was == gen) p = stranger("a_m_y_beach_01", 1.1f);
    loading = false;
    if (p < 0 || was != gen) return;
    if (!pay(-bet)) return quit();
    rival = p; foe = armPick; arm = 0.5f; posed = true; started = playMs(); until = started + 30000;
    const Vec3 t = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 0, 0.55f, -1);
    extras.prop("prop_arm_wrestle_01", t);
    if (was != gen) return;
    play(me(), ARM_DICT, "nuetral_idle_a", 1, -1);
    if (rival) play(rival, ARM_DICT, "nuetral_idle_b", 1, -1);
}
static void wrestled(bool won) {               // the arm slams down and the rival stays a moment
    play(me(), ARM_DICT, won ? "win_a_ped_a" : "win_b_ped_a", 0, 3000);
    if (rival) play(rival, ARM_DICT, won ? "win_a_ped_b" : "win_b_ped_b", 0, 3000);
    doing = NONE; posed = false; linger = playMs() + 3500; activityEnd();
    if (won) {
        settingWrite("ModNightWins", std::to_string(std::atoi(settingRead("ModNightWins").c_str()) + 1));
        const int cash = pay(ARMS[foe].bet * 2) ? ARMS[foe].bet * 2 : 0;
        bigText("You win", "You made " + money(cash));
    } else toast("You lost the bet.");
    stopDone(won);
}
static void newGuest() {
    listed = dice(2); tipsy = dice(4) == 0;
    loading = true;
    const int p = stranger(CROWD[guest % 8]);
    loading = false;
    if (p >= 0) guestPed = p;
}
static void door() {
    if (!begin("Door work", DOOR)) return;
    guest = right = 0; newGuest();
}
static void ride() {
    if (!needSix() || !onFoot() || loading) return;
    if (cashNow() < 25) return toast("You can't afford it.");
    if (!begin("Taxi home", RIDE)) return;
    loading = true;
    const int was = gen;
    const unsigned model = g::GET_ENTITY_MODEL(me());
    const int who = model == joaat("player_one") ? 1 : model == joaat("player_two") ? 2 : 0;
    home = vec(HOMES[who][0], HOMES[who][1], HOMES[who][2]);
    Vec3 road = myPlace(); float heading = 0;
    roadNear(road, &road, &heading);
    const int c = extras.car("taxi", road, heading);
    const int d = was == gen && c ? extras.ped("a_m_m_socenlat_01", road) : 0;
    loading = false;
    if (was != gen) { extras.drop(c); extras.drop(d); return; }
    if (!c || !d) { quit(); return toast("No taxi could come."); }
    pay(-25); offer = false; endParty(); nextLook = playMs() + 60000;
    taxi = c; driver = d; started = playMs();
    g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(d, true);
    g::SET_PED_INTO_VEHICLE(d, c, -1); g::SET_PED_INTO_VEHICLE(me(), c, 2);
    g::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(d, c, home.x, home.y, home.z, 18, 786603, 15);
}
static void arrive() {                         // the screen is black here
    const int hour = g::GET_CLOCK_HOURS();
    const bool night = drinks || hour >= 20 || hour < 5;
    g::SET_ENTITY_COORDS(me(), home.x, home.y, home.z + 0.5f, false, false, false, false);     // the feet, so you don't end up in the floor
    sober();
    faded = false; quit(); g::DO_SCREEN_FADE_IN(1200);
    if (!night) return toast("You are home.");
    g::ADD_TO_CLOCK_TIME((34 - hour) % 24, 0, 0);
    static constexpr const char *AFTER[] = {"You slept in your shoes.", "Your phone has 40 blurry photos.", "Someone drew a star on your hand.", "Your legs still think it is a dance floor."};
    bigText("The morning after", AFTER[dice(4)], 5000);
}

static void keep(const char *key, int value) { if (value > std::atoi(settingRead(key).c_str())) settingWrite(key, std::to_string(value)); }

static void dancing(unsigned long long now) {
    const float at = (now - started) / BEAT;
    const bool window = at >= 0.6f && at <= 0.9f;
    int got = -1;
    for (int i = 0; i < 3; ++i) if (ask(static_cast<Key>(i), STEPS[i])) got = i;
    if (got >= 0 && !pressed) {
        pressed = true;
        if (got == want && window) {
            const bool perfect = std::abs(at - 0.75f) < 0.07f;
            ++streak; hit = perfect ? 2 : 1;
            score += (perfect ? 150 : 100) * std::min(streak, 4);
            click("SELECT"); groove(me(), 0, MOVES[got]);
            if (streak == 4) {
                toast("The crowd cheers for you.");
                for (int i = 0; i < static_cast<int>(party.things.size()) && i < 6; ++i) if (g::DOES_ENTITY_EXIST(party.things[i])) groove(party.things[i], i, "high_center_up");
            }
        } else { streak = 0; hit = -1; groove(me(), 0, "low_center"); }
    }
    hudLine(std::string(window && !pressed ? "Press " : "Get ready, ") + STEPS[want] + (window && !pressed ? " now" : ""), window && !pressed ? PINK : WHITE);
    hudBar("Beat", std::min(at, 1.0f), window ? PINK : GREY);
    hudLine("Score " + std::to_string(score) + (streak > 1 ? ", combo x" + std::to_string(std::min(streak, 4)) : std::string()));
    if (hit) hudLine(hit == 2 ? "Perfect" : hit == 1 ? "Good" : "Missed", hit > 0 ? PINK : GREY);
    if (doing == BATTLE) hudLine("Rival " + std::to_string(rivalScore), GREY);
    hudLine("Beat " + std::to_string(beat + 1) + " of 12", GREY);
    if (at < 1) return;
    if (!pressed) { streak = 0; hit = -1; }
    if (doing == BATTLE) {
        const int r = dice(10);
        rivalScore += r < 3 ? 0 : r < 7 ? 150 : 250;
        if (rival && g::DOES_ENTITY_EXIST(rival)) groove(rival, 1, MOVES[dice(3)]);
    }
    if (++beat < 12) return newBeat();
    keep("ModNightDance", score);
    const int mine = score, theirs = rivalScore;
    const bool fight = doing == BATTLE;
    quit();
    if (!fight) {
        bigText(mine >= 3000 ? "The crowd loves it" : mine >= 1200 ? "The crowd cheers" : "A few people clap", "Score " + std::to_string(mine));
        return stopDone(mine >= 1200);
    }
    const bool won = mine > theirs;
    const int prize = won && pay(vip() ? 1000 : 500) ? (vip() ? 1000 : 500) : 0;
    bigText(won ? "You win the battle" : "Your rival wins", won ? "You made " + money(prize) : std::to_string(mine) + " to " + std::to_string(theirs));
    stopDone(won);
}

static void play() {
    const auto now = playMs();
    if (doing == RIDE) {
        if (fadeAt) { if (now >= fadeAt) arrive(); return; }
        if (ask(Key::G, "Leave the taxi")) return quit();
        hudLine("Taxi home", PINK);
        const bool there = apart(myPlace(), home) < 30 || (now - started > 3000 && !myCar());
        if (there && myCar() != taxi) return quit();
        if (ask(Key::E, "Skip the ride") || there) { g::DO_SCREEN_FADE_OUT(500); faded = true; fadeAt = now + 700; }
        return;
    }
    if (ask(Key::G, "Quit the game")) return quit();
    if (doing == DANCE || doing == BATTLE) return dancing(now);
    if (doing == ARM) {
        const float phase = (now - started) % 1400 / 700.0f, mark = phase > 1 ? 2 - phase : phase;
        const bool sweet = mark > 0.7f;
        if (ask(Key::E, "Push")) arm += sweet ? 0.12f : -0.06f;
        arm -= ARMS[foe].push * std::min(g::GET_FRAME_TIME(), 0.1f);
        hudLine(std::string(ARMS[foe].name) + ". Push when the bar turns pink");
        hudBar("Timing", mark, sweet ? PINK : GREY);
        hudBar("Your arm", arm, WHITE);
        if (arm >= 1) return wrestled(true);
        if (arm <= 0 || now >= until) wrestled(false);
        return;
    }
    if (guest < 5) {
        hudLine(listed ? "On the guest list" : "Not on the guest list", PINK);
        hudLine(tipsy ? "Can barely stand" : "Seems fine");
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
    hudLine("Throw out the troublemaker", PINK);
    if (guestPed && g::DOES_ENTITY_EXIST(guestPed) && distanceTo(guestPed) > 4) return;
    if (ask(Key::T, "Throw out")) {
        const int cash = 200 + right * 150;
        quit(); bigText("Shift done", "You made " + money(pay(cash) ? cash : 0));
    }
}

static void tick() {
    if (!spotsOn && !blipsOn && !doing && !drinks && !stage && !offer && !linger && here < 0 && marks.blips.empty()) return;
    if (loading) return;
    const auto now = playMs();
    if (linger && now >= linger) { extras.clear(); linger = 0; rival = 0; }
    if (drinks) {
        if (now >= soberAt) sober();
        else if (drinks > 2) {
            if (!wobbly) {
                g::REQUEST_ANIM_SET(CLIPSET);
                if (g::HAS_ANIM_SET_LOADED(CLIPSET)) {
                    wobbly = ::drunk = true;
                    g::SET_PED_MOVEMENT_CLIPSET(me(), CLIPSET, 1.0f); g::SHAKE_GAMEPLAY_CAM("DRUNK_SHAKE", 1.0f);
                }
            }
            if (!warned && myCar() && doing != RIDE) { warned = true; toast("You have had a few. Take a taxi home."); }
        }
    }
    if (blipsOn && marks.blips.empty()) for (const auto &s : SPOTS) marks.blip(vec(s[0], s[1], s[2]), 93, 8, "Party spot");
    else if (!blipsOn && !marks.blips.empty()) marks.clear();
    if (now >= nextLook) { nextLook = now + 1000; look(); }
    if (here >= 0 && floorNear) lights(now);
    if (doing) return play();
    if (activityOn() || myCar() || (here < 0 && !offer) || g::GET_ENTITY_SPEED(me()) >= 1) return;
    if (offer) { if (ask(Key::E, "Taxi home")) ride(); return; }
    if (far(here) >= 12) return;
    const bool planned = stage && here == stops[stage - 1];
    if (planned) {
        if (ask(Key::E, stage == 1 ? "Dance" : stage == 2 ? "Arm wrestle" : "Dance battle")) { if (stage == 1) dance(); else if (stage == 2) wrestle(); else battle(); }
        return;
    }
    if (ask(Key::E, "Dance")) return dance();
    if (ask(Key::R, "Arm wrestle")) wrestle();
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        remember("ModNightSpots", &spotsOn, true);
        remember("ModNightBlips", &blipsOn);
        p.title = "Nightlife";
        p.items = {
            action("Night out", "Three stops, then a taxi home. Again to cancel.", nightOut),
            toggle("Party spots", "Parties appear at night, 10 pm to 4 am.", &spotsOn, [] { nextLook = 0; if (!spotsOn && here != 6) endParty(); }),
            toggle("Party blips", "Show the six party spots on the map.", &blipsOn, [] { if (!blipsOn) marks.clear(); }),
            action("Start a party", "Bring a party to where you stand outside.", [] {
                if (!needSix()) return;
                if (g::GET_INTERIOR_FROM_ENTITY(me())) return toast("Go outside first.");
                if (loading) return;
                custom = myPlace(); gather(6); nextLook = 0;
            }),
            action("End the party", "Send your crowd home.", [] { if (here < 0) return toast("No party is on."); endParty(); nextLook = playMs() + 60000; }),
            action("Dance", "Press the step while the beat bar is pink.", dance),
            action("Dance battle", "Outscore a rival dancer to win money.", battle),
            choice("Arm wrestling", "Pick a rival and bet. Win double.", &armPick, {"Tourist $100", "Dock worker $250", "Biker $600", "Champion $1,500"}, wrestle, true),
            action("VIP pass", "$2,000, or free with 5,000 followers.", [] {
                if (!needSix()) return;
                if (vip()) return toast("You already have the VIP pass.");
                if (std::atoi(settingRead("ModSocialFollowers").c_str()) < 5000 && !pay(-2000)) return toast("You can't afford it.");
                settingWrite("ModNightVip", "1");
                bigText("VIP", "Battle and night out prizes are doubled.");
            }),
            action("Work the door", "Check guests and throw out trouble.", door),
            action("Ride home", "A taxi takes you home for $25.", ride),
            action("Buy a soda", "Costs $5. Keeps your head clear.", [] { drink(false); }),
            action("Buy a beer", "Costs $12. More than two make you wobble.", [] { drink(true); }),
            action("Quit the game", "Leave the dance, match, shift or taxi.", [] { if (!doing) return toast("No game is running."); quit(); }),
            action("Best scores", "Your top dance score and arm wins.", [] {
                toast("Dance " + std::to_string(std::atoi(settingRead("ModNightDance").c_str())) + ", arm wrestling wins " + std::to_string(std::atoi(settingRead("ModNightWins").c_str())) + ".");
            }),
        };
    }
    return p;
}
}
const Mod nightMod = {"Nightlife", "Bars, dancing, drinks and dares.", In::Six, page, tick, stop};
