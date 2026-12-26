// Street talk: eavesdropping, tips, car window arguments, people on the street, friends and grudges.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {                                    // several of these files use the same names
enum Role { Nobody, Beggar, Preacher, Tourist, Owner, Drink, Warn, Tail, Grudge };
struct Known { int ped, feeling; unsigned long long again; };
// Overheard in parts. tip: what the last part leads to (0 nothing).
struct Talk { int tip; const char *part[3]; };
static constexpr Talk TALKS[] = {
    {1, {"My cousin bought a supercar and can't park it.", "So where is it now?", "Just sitting there. Keys in it. I marked it."}}, {0, {"My neighbor irons his socks.", "All of them?", "Both of them. He only has the one pair."}},
    {0, {"I paid for a gym for a year.", "Are you going?", "I drive past it. That counts for something."}}, {2, {"You hide money in the worst places.", "It was a good place.", "A bag behind some bins is not a bank."}},
    {0, {"A seagull stole my whole hot dog.", "Did you chase it?", "It looked at me like I owed it money."}}, {0, {"I'm on a new diet.", "What can you eat?", "Cake. Just on smaller plates."}},
    {3, {"Those two have been arguing for an hour.", "About what?", "Who saw the bench first. It's getting loud."}}, {0, {"Our landlord named the boiler Kevin.", "Why?", "Because it only works when you beg."}},
    {0, {"What does Gary actually do at work?", "Nobody knows.", "I asked Gary. He doesn't know either."}}, {4, {"Have you heard the guy playing by the road?", "Is he good?", "He knows one song. He plays it beautifully."}},
    {0, {"My fish learned a trick.", "What trick?", "He floats very still and scares everyone."}}, {0, {"I tried to return a candle.", "What was wrong with it?", "It smelled like a candle. Not like the label."}},
    {1, {"A guy left a fancy car and walked off.", "Just like that?", "Said it was the wrong shade of red."}}, {0, {"I've been learning to cook.", "How is it going?", "The smoke alarm and I are on first name terms."}},
    {0, {"My phone says I walked nine miles.", "Did you?", "I sat down all day. The dog had it."}}, {2, {"I counted my savings twice.", "And?", "Then I left the bag on the sidewalk to tie my shoe."}},
    {0, {"I'm writing a book.", "What's it about?", "Mostly about how I should be writing it."}}, {0, {"The pigeon on my sill is back.", "Same one?", "Same one. He knows what time I make toast."}},
    {0, {"I joined a book club.", "What did you read?", "The snack table. Very carefully."}}, {3, {"Uh oh, look who parked in whose spot.", "Is that bad?", "Last time they threw a whole sandwich."}},
    {0, {"My uncle sells umbrellas here.", "In this weather?", "He calls it a long term plan."}}, {0, {"I got a plant.", "How's it doing?", "It's plastic and it still looks disappointed."}},
    {0, {"I waved at someone who wasn't waving at me.", "What did you do?", "Kept waving. I live like this now."}}, {4, {"There's a street show on again.", "The good one?", "The one where nobody knows when to clap."}},
    {0, {"My alarm clock and I had words.", "Who won?", "It did. It has a snooze and I don't."}}, {0, {"I tried sleeping earlier.", "How early?", "So early I was still up from the night before."}},
    {0, {"The vending machine took my dollar.", "Did you shake it?", "We're in talks."}}, {0, {"I bought shoes that make me faster.", "Do they work?", "I arrive at the same time, but proud."}}};
static constexpr int TALKS_N = static_cast<int>(sizeof TALKS / sizeof *TALKS);
static_assert(TALKS_N >= 25);

static bool prompts = true, remembers = true, crowds = true, listens = true, locals = true;
static Stuff tipped, cast;                     // what a tip put out, and whoever came to you
static std::vector<Known> known;
static std::vector<int> around;
static int friends, grudges;                   // kept between sessions, so someone can turn up later
static int gen, seen, target, targetCar, pairA, pairB;
static unsigned long long scanAt, since, quietUntil, nextVisit;
static int tip, tipBlip, tipThing, tipOther; static Vec3 tipAt; static unsigned long long tipUntil;
static int talk = -1, part, talkA, talkB; static unsigned long long partAt;
static Role role; static int who, pet, ride, mark, step, lines; static Vec3 goal; static unsigned long long roleUntil, lineAt;
static int foe, foeCar, argue, finish; static unsigned long long argueAt; static bool racing, warned;
static Vec3 finishAt;

static void count(int feeling) {
    int &n = feeling > 0 ? friends : grudges;
    n = std::min(n + 1, 99);
    settingWrite(feeling > 0 ? "ModChatterFriends" : "ModChatterGrudges", std::to_string(n));
}
static Known *find(int ped) { for (Known &k : known) if (k.ped == ped) return &k; return nullptr; }
static void memorize(int ped, int feeling) {
    if (!remembers) return;
    Known *k = find(ped);
    if (!k || k->feeling != feeling) count(feeling);
    if (k) { k->feeling = feeling; k->again = playMs() + 30000; return; }
    if (known.size() >= 12) known.erase(known.begin());
    known.push_back({ped, feeling, playMs() + 30000});
}
static bool exists(int e) { return e && g::DOES_ENTITY_EXIST(e); }

static void clearTip() { tipped.clear(); tip = tipBlip = tipThing = tipOther = 0; tipUntil = 0; }
static void clearRole() {
    for (int e : std::vector<int>(cast.things)) cast.letGo(e);    // they walk off like anyone else
    cast.clear(); role = Nobody; who = pet = ride = mark = step = lines = 0;
}
static void endArgue() {
    if (racing) { racing = false; activityEnd(); }
    if (finish) cast.unblip(finish);
    argue = finish = foe = foeCar = 0;
}
static void stop() { ++gen; endArgue(); clearTip(); cast.clear(); clearRole(); warned = false; nextVisit = 0; around.clear(); seen = target = targetCar = pairA = pairB = 0; talk = -1; }

// Tips: 1 a car, 2 a bag of cash, 3 a fight, 4 a street show. Made once you get close.
static void giveTip(int kind) {
    clearTip();
    static constexpr const char *NAME[] = {"", "Fancy car", "Stashed cash", "Argument", "Street show"};
    tip = kind; tipAt = spotAway(120, 350); tipUntil = playMs() + 240000;
    tipBlip = tipped.blip(tipAt, 1, 8, NAME[kind], false);      // your own route stays
}
static void tipTick() {
    if (!tip) return;
    const float d = apart(myPlace(), tipAt);
    if (tip == 1 && tipThing && myCar() == tipThing) { toast("The tip was good. It's yours now."); return clearTip(); }
    if (playMs() > tipUntil) { if (!tipThing || d > 60) { toast("That tip has gone cold."); clearTip(); } return; }
    if (!tipThing) {
        if (d > 120) return;
        const int was = gen, kind = tip;
        int a = 0, b = 0;
        tipThing = -1;                         // busy: making things takes frames
        if (kind == 1) a = tipped.car("adder", tipAt);
        else if (kind == 2) a = tipped.prop("prop_money_bag_01", vec(tipAt.x, tipAt.y, tipAt.z));
        else { a = tipped.ped("a_m_y_downtown_01", tipAt); if (was == gen) b = tipped.ped("a_m_m_skater_01", vec(tipAt.x + 1.2f, tipAt.y, tipAt.z)); }
        if (was != gen || tip != kind) { tipped.drop(a); tipped.drop(b); return; }
        if (!a) { toast("The tip was a dud."); return clearTip(); }
        tipThing = a; tipOther = b;
        if (kind == 2) g::PLACE_OBJECT_ON_GROUND_PROPERLY(a);
        if (kind == 3 && b) { g::TASK_COMBAT_PED(a, b, 0, 16); g::TASK_COMBAT_PED(b, a, 0, 16); }
        if (kind == 4) { g::TASK_START_SCENARIO_IN_PLACE(a, "WORLD_HUMAN_MUSICIAN", 0, true); if (b) g::TASK_START_SCENARIO_IN_PLACE(b, "WORLD_HUMAN_CHEERING", 0, true); }
        return;
    }
    if (tipThing < 0 || tip == 1) return;
    if (tip == 2) {
        if (d < 2.5f && !myCar() && ask(Key::E, "Take the cash")) {
            const int cash = 300 + dice(17) * 100;
            if (pay(cash)) toast("You found " + money(cash) + "."); else toast("The bag is empty.");
            clearTip();
        }
    } else if (d < 20) {                       // you made it: it stays a while, then it's just the street
        toast(tip == 3 ? "There they are, still going at it." : "There's the show.");
        for (int e : std::vector<int>(tipped.things)) tipped.letGo(e);
        clearTip();
    }
}

static void listenTick() {
    if (talk < 0) return;
    if (!alive(talkA) || !alive(talkB) || distanceTo(talkA) > 9 || g::IS_PED_FLEEING(talkA) || g::IS_PED_IN_COMBAT(talkA, me())) { talk = -1; return toast("You missed the rest."); }
    if (playMs() < partAt) return;
    if (part == 3) {
        const int leads = TALKS[talk].tip;
        talk = -1; quietUntil = playMs() + 20000;
        if (leads && !tip) giveTip(leads);
        return;
    }
    say(part == 1 ? talkB : talkA, part == 1 ? "CHAT_RESP" : "CHAT_STATE", "GENERIC_WHATEVER");
    gesture(part == 1 ? talkB : talkA, "gesture_shrug_soft");
    toast(std::string("\"") + TALKS[talk].part[part] + "\"");
    ++part; partAt = playMs() + 3500;
}
static void startListen() {
    static int next = -1;
    next = next < 0 ? dice(TALKS_N) : (next + 1) % TALKS_N;
    talk = next; part = 0; partAt = playMs(); talkA = pairA; talkB = pairB;
    g::TASK_TURN_PED_TO_FACE_ENTITY(talkA, talkB, 4000); g::TASK_TURN_PED_TO_FACE_ENTITY(talkB, talkA, 4000);
}

static Vec3 near_(float far) {
    const Vec3 mine = myPlace(); const float turn = dice(360) * 0.01745f;
    Vec3 at = vec(mine.x + std::sin(turn) * far, mine.y + std::cos(turn) * far, mine.z), safe;
    return g::GET_SAFE_COORD_FOR_PED(at.x, at.y, at.z, true, &safe, 16) ? safe : at;
}
static void walkTo(int ped) { g::TASK_GO_TO_ENTITY(ped, me(), -1, 2.0f, 1.2f, 0, 0); }
// Somebody comes into your day. One at a time.
static void arrive(Role r) {
    static constexpr const char *MODEL[] = {"", "a_m_o_tramp_01", "ig_priest", "a_m_m_tourist_01", "a_f_y_hipster_01", "a_m_y_downtown_01", "a_m_y_downtown_01", "a_m_y_downtown_01", "a_m_y_mexthug_01"};
    const bool driving = myCar() != 0, wheels = driving && (r == Tail || r == Grudge);
    const int was = gen;
    role = r;                                  // taken while it loads
    Vec3 at = wheels ? spotAway(40, 70) : near_(28);
    for (int i = 0; i < 6 && !wheels && g::IS_SPHERE_VISIBLE(at.x, at.y, at.z, 1.5f); ++i) at = near_(28);       // from around a corner
    const int ped = cast.ped(MODEL[r], at);
    int other = 0;
    if (was == gen && ped && wheels) other = cast.car("sultan", at);
    else if (was == gen && ped && r == Owner) other = cast.ped("a_c_retriever", near_(45), 0, 28);
    if (was != gen) { cast.drop(ped); cast.drop(other); return; }
    if (!ped || ((wheels || r == Owner) && !other)) return clearRole();
    if (r == Grudge && grudges) settingWrite("ModChatterGrudges", std::to_string(--grudges));      // settled one way or the other
    who = ped; step = 0; lines = 0; lineAt = playMs() + 1500; roleUntil = playMs() + 90000;
    if (wheels) {
        ride = other; g::SET_PED_INTO_VEHICLE(who, ride, -1); g::TASK_VEHICLE_CHASE(who, me());
        mark = cast.blipOn(ride, 1, r == Grudge ? 1 : 3, r == Grudge ? "Someone with a grudge" : "A friend");
        roleUntil = playMs() + 30000;
        return toast(r == Grudge ? "A car is following you. You know why." : "A car is following you. A friendly horn.");
    }
    mark = cast.blipOn(who, 1, r == Grudge ? 1 : 3, r == Grudge ? "Someone with a grudge" : "Someone on the street");
    if (r == Preacher) g::TASK_START_SCENARIO_IN_PLACE(who, "WORLD_HUMAN_HANG_OUT_STREET", 0, true);
    else if (r == Beggar) g::TASK_START_SCENARIO_IN_PLACE(who, "WORLD_HUMAN_BUM_FREEWAY", 0, true);
    else walkTo(who);
    if (r == Owner) { pet = other; g::TASK_WANDER_STANDARD(pet, 10, 10); }
    if (r == Warn) toast("A friendly face is coming your way.");
    else if (r == Grudge) toast("Someone you crossed is coming over.");
}
static void visits() {
    if (!nextVisit) nextVisit = playMs() + static_cast<unsigned long long>(60000 * pace());      // nobody the moment you switch on
    if (playMs() < nextVisit) return;
    nextVisit = playMs() + static_cast<unsigned long long>(120000 * pace());
    if (role || tip || argue || talk >= 0 || activityOn() || (!remembers && !locals)) return;
    const bool driving = myCar() != 0;
    Role r = Nobody;
    if (warned && !driving) r = Grudge;
    else if (remembers && grudges && dice(3) == 0) r = friends && dice(2) == 0 ? Warn : Grudge;
    else if (remembers && friends && dice(3) == 0) r = driving ? Tail : Drink;
    else if (locals && !driving) r = static_cast<Role>(Beggar + dice(4));
    if (r && mayHappen(240)) { warned = false; arrive(r); }
}
static void done(const char *what) { if (what) toast(what); clearRole(); quietUntil = playMs() + 5000; }
static void reward(int cash, const char *what) { pay(cash); done(nullptr); toast(std::string(what) + " " + money(cash) + "."); }

static void roleTick() {
    if (!who || !role) return;
    if (!alive(who)) return done(nullptr);
    const Vec3 at = g::GET_ENTITY_COORDS(who, false);
    const float d = apart(myPlace(), at);
    const unsigned long long t = playMs();
    const bool stood = !myCar() && g::GET_ENTITY_SPEED(me()) < 1.0f && d < 3.5f;
    if (d > 180 || (t > roleUntil && !(role == Tail || role == Grudge))) return done(role == Grudge ? "You lost them." : nullptr);
    if (ride) {
        if (!exists(ride)) return done(nullptr);
        if (step == 0 && t > lineAt) { lineAt = t + 6000; g::START_VEHICLE_HORN(ride, 900, joaat("HELDDOWN"), false); }
        if (role == Tail) { if (t > roleUntil) done("Your friend honks and turns off."); return; }
        if (step == 0 && d < 15 && (t > roleUntil || g::GET_ENTITY_SPEED(myCar() ? myCar() : me()) < 2)) {
            step = 1; roleUntil = t + 40000; say(who, "GENERIC_INSULT_HIGH", "GENERIC_CURSE_HIGH");
            g::TASK_COMBAT_PED(who, me(), 0, 16); toast("They're getting out. Watch yourself.");
        } else if (t > roleUntil) done("They give up and turn off.");
        return;
    }
    switch (role) {
    case Grudge:
        if (step == 0 && d < 4) { step = 1; say(who, "GENERIC_INSULT_HIGH", "GENERIC_CURSE_HIGH"); g::TASK_COMBAT_PED(who, me(), 0, 16); toast("They want a word with their fists."); }
        break;
    case Warn:
        if (d < 4) {
            say(who, "GENERIC_HOWS_IT_GOING", "GENERIC_HI"); gesture(who, "gesture_point");
            done("Heads up. Someone you crossed is looking for you.");
            warned = true; nextVisit = t + 20000;      // and then they do turn up
        }
        break;
    case Drink:
        if (stood) {
            say(who, "GENERIC_HI"); gesture(who, "gesture_hello");
            g::SET_ENTITY_HEALTH(me(), g::GET_ENTITY_MAX_HEALTH(me()), 0, 0);
            done("They remember you and buy you a drink. You feel better.");
        }
        break;
    case Beggar:
        if (stood && ask(Key::E, "Give $20")) {
            if (cashNow() < 20 || !pay(-20)) return toast("You can't afford it.");
            say(who, "GENERIC_THANKS", "GENERIC_HI"); count(1);
            done("Bless you. Listen, I saw something.");
            giveTip(dice(2) == 0 ? 2 : 1);
        }
        break;
    case Preacher: {
        static constexpr const char *SERMON[] = {"Friends, the end is near. Probably after lunch.", "Return your shopping carts while there is time.",
            "I have seen the light. Somebody left it on.", "Use your blinker and be saved.", "Thank you. I'm here until my feet hurt."};
        if (d < 12 && t > lineAt) {
            if (lines == 5) return done("The preacher packs it in.");
            say(who, "PED_RANT", "CHAT_STATE"); toast(std::string("\"") + SERMON[lines++] + "\""); lineAt = t + 4500;
        }
        break; }
    case Tourist:
        if (step == 0) {
            if (stood && ask(Key::E, "Show them the way")) {
                step = 1; goal = spotAway(80, 180); roleUntil = t + 180000; say(who, "GENERIC_THANKS", "GENERIC_HI");
                g::TASK_FOLLOW_TO_OFFSET_OF_ENTITY(who, me(), 0, -1.5f, 0, 2.0f, -1, 2.0f, true);
                cast.unblip(mark); mark = cast.blip(goal, 1, 8, "Their hotel", true);
                toast("Walk or drive them there. Stay close.");
            } else if (d < 6 && t > lineAt) { lineAt = t + 15000; say(who, "GENERIC_HI"); toast("\"Excuse me, I'm so lost. Can you help?\""); }
        } else {
            if (myCar() && step == 1) { step = 2; g::TASK_ENTER_VEHICLE(who, myCar(), 15000, 0, 2.0f, 1, nullptr); }
            else if (!myCar() && step == 2) { step = 1; g::TASK_FOLLOW_TO_OFFSET_OF_ENTITY(who, me(), 0, -1.5f, 0, 2.0f, -1, 2.0f, true); }
            if (apart(at, goal) < 20) { say(who, "GENERIC_THANKS", "GENERIC_BYE"); count(1); if (myCar()) g::TASK_LEAVE_VEHICLE(who, myCar(), 0); reward(200 + dice(5) * 100, "They found their hotel. You get"); }
        }
        break;
    case Owner: {
        if (!alive(pet)) return done("The dog is gone.");
        const Vec3 dog = g::GET_ENTITY_COORDS(pet, false);
        if (step == 0) {
            if (stood && ask(Key::E, "Find the dog")) {
                step = 1; roleUntil = t + 180000; say(who, "GENERIC_THANKS", "GENERIC_HI"); g::CLEAR_PED_TASKS(who);
                cast.unblip(mark); mark = cast.blipOn(pet, 1, 8, "Lost dog");
                toast("Go and get the dog. It's on your map.");
            } else if (d < 6 && t > lineAt) { lineAt = t + 15000; say(who, "GENERIC_HI"); toast("\"My dog slipped the leash. Have you seen him?\""); }
        } else if (step == 1) {
            if (!myCar() && apart(myPlace(), dog) < 2.5f && ask(Key::E, "Call the dog")) {
                step = 2; g::TASK_FOLLOW_TO_OFFSET_OF_ENTITY(pet, me(), 0, -1.0f, 0, 3.0f, -1, 1.5f, true);
                cast.unblip(mark); mark = cast.blipOn(who, 1, 8, "Dog owner"); toast("He likes you. Take him back.");
            }
        } else if (apart(dog, at) < 4 && d < 8) { say(who, "GENERIC_THANKS", "GENERIC_HI"); gesture(who, "gesture_hello"); count(1); reward(300 + dice(5) * 100, "Good as new. They give you"); }
        break; }
    default: break;
    }
}

static void gestureAt(const char *dict) { if (loadAnim(dict)) play(me(), dict, "idle_a", 49, 1800); }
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
static void endRace() { racing = false; endArgue(); }
// Window to window: you yell, they yell back, then race, keep at it, or let it go.
static void yell(int ped, int car, bool finger) {
    if (finger) gestureAt("anim@mp_player_intincarfingerstd@ds@");
    say(me(), "GENERIC_INSULT_HIGH", "GENERIC_INSULT_MED");
    if (!alive(ped) || !exists(car)) return;   // the animation may have taken a moment
    memorize(ped, -1);
    g::TASK_LOOK_AT_ENTITY(ped, me(), 6000, 0, 2);
    foe = ped; foeCar = car; argue = 1; argueAt = playMs() + 1500;
}
static void argueTick() {
    if (!argue) return;
    if (!alive(foe) || !exists(foeCar) || distanceTo(foe) > (racing ? 600 : 30)) { if (racing) toast("The other driver gave up."); return endArgue(); }
    const unsigned long long t = playMs();
    const int car = myCar();
    if (argue == 1 && t >= argueAt) {
        say(foe, "GENERIC_INSULT_HIGH", "GENERIC_CURSE_HIGH");
        g::START_VEHICLE_HORN(foeCar, 1500, joaat("HELDDOWN"), false);
        argue = 2; argueAt = t + 7000; toast("\"Say that again. Or put your foot down.\"");
    } else if (argue == 2) {
        if (car && ask(Key::E, "Race them")) {
            if (!activityStart("Street race", endRace)) return;
            argue = 3; racing = true; argueAt = t + 150000; finishAt = spotAway(400, 800);
            finish = cast.blip(finishAt, 1, 8, "Finish line", true);
            g::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(foe, foeCar, finishAt.x, finishAt.y, finishAt.z, 35, 786468, 15);
            return toast("First to the pink mark takes the pot.");
        }
        if (car && ask(Key::R, "Yell again")) {
            say(me(), "GENERIC_INSULT_HIGH", "GENERIC_INSULT_MED");
            if (dice(2) == 0) { g::TASK_COMBAT_PED(foe, me(), 0, 16); toast("They're getting out. Watch yourself."); crowd(foe); }
            else { g::TASK_VEHICLE_DRIVE_WANDER(foe, foeCar, 30, 786468); toast("They've had enough and drive off."); }
            return endArgue();
        }
        if (t >= argueAt || !car) { g::TASK_VEHICLE_DRIVE_WANDER(foe, foeCar, 20, 786468); toast("They drive off shaking their head."); endArgue(); }
    } else if (argue == 3) {
        hudLine("Street race  " + clockOf(static_cast<int>((argueAt - std::min(argueAt, t)) / 1000)), PINK);
        const bool quit = ask(Key::G, "Quit the race");
        if (quit || t >= argueAt) { toast("The race is off."); return endArgue(); }
        if (car && apart(myPlace(), finishAt) < 25) { pay(750); toast("You win. They hand over " + money(750) + "."); endArgue(); }
        else if (apart(g::GET_ENTITY_COORDS(foeCar, false), finishAt) < 25) { toast("They got there first."); endArgue(); }
    }
}
static void flip(int ped) {
    gestureAt("anim@mp_player_intupperfinger");
    say(me(), "GENERIC_INSULT_HIGH", "GENERIC_INSULT_MED");
    if (!alive(ped)) return;
    memorize(ped, -1);
    g::TASK_LOOK_AT_ENTITY(ped, me(), 4000, 0, 2);
    say(ped, "GENERIC_INSULT_HIGH", "GENERIC_CURSE_HIGH");
    const int how = dice(4);
    if (how == 0) { g::TASK_COMBAT_PED(ped, me(), 0, 16); toast("They want a fight."); }
    else if (how == 1) { g::TASK_SMART_FLEE_PED(ped, me(), 40, 8000, false, false); toast("They hurry away."); }
    else { g::TASK_TURN_PED_TO_FACE_ENTITY(ped, me(), 3000); toast("They yell right back."); }
    crowd(ped);
}
static void compliment(int ped) {
    say(me(), "GENERIC_HOWS_IT_GOING", "GENERIC_HI");
    gesture(me(), "gesture_hello");
    g::TASK_LOOK_AT_ENTITY(ped, me(), 4000, 0, 2);
    say(ped, "GENERIC_THANKS", "GENERIC_HI");
    memorize(ped, 1);
    toast("They liked that.");
}

// A quarter of a second apart: who's there, who you're looking at, and two people chatting.
static void look() {
    around = closestPeds(12);
    target = targetCar = pairA = pairB = 0;
    const Vec3 mine = myPlace();
    const bool driving = myCar() != 0;
    float best = driving ? 7.0f : 8.0f;
    std::vector<std::pair<int, Vec3>> standing;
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
        if (!driving && !seated && d < 7 && d > 2.5f && !pairA && g::IS_PED_STILL(p) && !g::IS_PED_IN_COMBAT(p, me()) && !g::IS_PED_FLEEING(p)) {
            for (const auto &[q, there] : standing) if (apart(at, there) < 2.2f) { pairA = q; pairB = p; break; }
            standing.push_back({p, at});
        }
        // on foot the walk-up talk has everyone closer than 2.6 m
        if (d >= best || (driving ? !seated : seated || d < 2.6f || !watching(mine, at))) continue;
        best = d; target = p;
    }
    if (!target || !driving) return;
    const int car = g::GET_VEHICLE_PED_IS_IN(target, false);
    if (car && g::GET_PED_IN_VEHICLE_SEAT(car, -1, false) == target && g::GET_ENTITY_SPEED(car) < 3) targetCar = car;
    else target = 0;
}

static void tick() {
    tipTick(); roleTick(); argueTick(); listenTick();
    visits();
    if (posed || handsBusy() || argue || playMs() < quietUntil) return;
    if (!prompts && !listens) return;
    const int car = myCar();
    static unsigned long long pairSince;
    if (g::GET_ENTITY_SPEED(car ? car : me()) > (car ? 3.0f : 0.5f) || g::IS_PED_ARMED(me(), 4) || g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) > 0 || activityOn()) { pairSince = 0; seen = 0; return; }
    if (playMs() >= scanAt) { scanAt = playMs() + 250; look(); }
    // Stand by two people and you simply hear them: no button.
    if (listens && !car && pairA && talk < 0 && !role) {
        if (!pairSince) pairSince = playMs();
        if (playMs() - pairSince > 1200) { pairSince = 0; startListen(); }
    } else pairSince = 0;
    // only once you stay with someone, and not forever: look away or do something and it starts over
    if (!prompts || talk >= 0 || pairA || !alive(target)) { seen = 0; return; }
    if (target != seen) { seen = target; since = playMs(); }
    if (playMs() - since < 1500 || playMs() - since > 8000) return;
    const bool a = (!car || targetCar) && ask(Key::R, car ? "Flip off the driver" : "Flip them off");
    const bool b = (!car || targetCar) && ask(Key::T, car ? "Yell at them" : "Compliment them");
    if (!a && !b) return;
    seen = 0;
    quietUntil = playMs() + 3000;
    const int ped = target;
    target = 0;
    if (car) yell(ped, targetCar, a);
    else if (a) flip(ped);
    else compliment(ped);
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Street talk";
        remember("ModChatterPrompts", &prompts, true);
        remember("ModChatterRemember", &remembers, true);
        remember("ModChatterCrowd", &crowds, true);
        remember("ModChatterListen", &listens, true);
        remember("ModChatterLocals", &locals, true);
        friends = std::atoi(settingRead("ModChatterFriends").c_str());
        grudges = std::atoi(settingRead("ModChatterGrudges").c_str());
        p.items = {
            toggle("Talk prompts", "Look at someone a few steps away, or a driver.", &prompts),
            toggle("Overhear people", "Stand near two people talking. Some give tips.", &listens),
            toggle("Street characters", "Lost visitors, dog owners, a preacher and more.", &locals),
            toggle("People remember you", "Friends and grudges find you again later.", &remembers),
            toggle("Crowds react", "People nearby notice when you're rude.", &crowds),
            action("Who remembers you", "Count your friends and grudges.", [] {
                toast("Friends " + std::to_string(friends) + ". Grudges " + std::to_string(grudges) + ".");
            }),
            action("Forget everyone", "Start with a clean name.", [] {
                known.clear(); friends = grudges = 0; settingWrite("ModChatterFriends", "0"); settingWrite("ModChatterGrudges", "0"); toast("Nobody remembers you.");
            }),
            action("Drop the tip", "Remove the tip you were given from the map.", [] { clearTip(); toast("Tip forgotten."); })};
    }
    return p;
}
}
const Mod chatterMod = {"Street talk", "Flip people off, yell from the car, listen in.", In::Six, page, tick, stop};
