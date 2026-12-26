// Services: phone someone. They drive over from out of sight, do the job, take the money and leave.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>

namespace {                                    // several of these files use the same names
enum { TAXI, MECHANIC, FOOD, DEALER, GUARD, GETAWAY, MEDIC, TOW, LIMO, LAWYER, CLEANER, CRATE, HELI, STYLIST, COUNT };
enum { IDLE, COMING, WAITING, WORKING, RIDING, FADING, LEAVING };
static constexpr struct { const char *label, *hint, *who, *car, *ped; int price; } KINDS[COUNT] = {
    {"Taxi ride", "$40 plus $80 a mile. Skipping the ride is $100.", "Marlo", "taxi", "a_m_m_socenlat_01", 40},
    {"Mechanic", "$500. Repairs your car under the hood.", "Dutch", "utillitruck", "s_m_m_autoshop_01", 500},
    {"Food delivery", "$60. A hot meal by scooter. Heals you.", "Pip", "faggio", "a_m_y_hipster_01", 60},
    {"Weapon dealer", "Free visit. Ammo $300, armor $500.", "Kostya", "burrito3", "g_m_m_chigoon_01", 0},
    {"Bodyguard", "$2,000. Hired muscle at your side for 5 minutes.", "Tank", "baller", "s_m_m_bouncer_01", 2000},
    {"Getaway driver", "$1,500. Waits, then loses the police for you.", "Nines", "kuruma", "g_m_y_mexgoon_01", 1500},
    {"Medic visit", "$300. Patches you up completely.", "Rosa", "ambulance", "s_m_m_paramedic_01", 300},
    {"Tow truck", "$200. Hauls off the empty car you stand next to.", "Hank", "flatbed", "s_m_m_trucker_01", 200},
    {"Limo tour", "$1,000. A slow ride past five famous places.", "Winston", "stretch", "s_m_m_highsec_01", 1000},
    {"Lawyer", "Drops your stars. $1,000 a star.", "Ms. Vale", "schafter2", "a_m_m_business_01", 1000},
    {"Clean-up crew", "$400. Washes your car, clothes and cars nearby.", "Moss", "rumpo", "s_m_y_dockwork_01", 400},
    {"Gun crate", "$5,000. Three guns and ammo, by van.", "Kostya", "burrito3", "g_m_m_chigoon_01", 5000},
    {"Helicopter pickup", "$10,000. Flies you to your map marker.", "Skye", "frogger", "s_m_m_pilot_02", 10000},
    {"Stylist", "$750. New looks for your clothes, curbside.", "Juno", "schafter2", "a_f_y_hipster_02", 750}};
static constexpr const char *TALK[] = {"Busy day out here.", "You from around here?", "My cousin swears this car is lucky.", "Traffic gets worse every year.",
    "I had a guy pay me in coins once.", "Nice night for it.", "You can tip, you know. Just saying."};
static constexpr struct { float x, y, z; const char *line; } TOUR[] = {
    {295, 180, 104, "The boulevard. Every star on the pavement wanted a second one."},
    {-425, 1123, 326, "The observatory. Best view of the smog in town."},
    {-1604, -1048, 13, "The pier. The wheel turns, the prices only go up."},
    {-75, -818, 43, "The tallest tower. Somebody up there owns your bank."},
    {686, 578, 130, "The big outdoor stage. Bring a blanket and earplugs."}};

static Stuff stuff, muscle;                    // the call, and the hired guard who outlives it
static int phase, kind, driver, van, lastCar, wreck, paid, gen, stop_, strikes;
static bool loading, hurried, faded, wandering, walked, tipped, styled;
static Vec3 dest, stuckAt, jumpTo;
static int after, worker, crate, job, jobPay, look[3][2];
static Stuff errand;                           // the fixer's job, apart from any call
static unsigned long long fixerAt, jobEnd, talkAt, workAt, loseAt;
static Vec3 drop_;
static unsigned long long since, check, guardEnd, lawyerAt, fadeAt;

static float flat(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
static Vec3 where(int e) { return g::GET_ENTITY_COORDS(e, true); }
static void heal() { g::SET_ENTITY_HEALTH(me(), g::GET_ENTITY_MAX_HEALTH(me()), 0, 0); }

// Tips make a service cheaper and quicker, up to three times. One digit for each.
static int favour(int k) {
    const std::string s = settingRead("ModServicesFavor");
    return k < static_cast<int>(s.size()) ? std::clamp(s[k] - '0', 0, 3) : 0;
}
static void addFavour(int k) {
    std::string s = settingRead("ModServicesFavor");
    s.resize(COUNT, '0');
    s[k] = static_cast<char>('0' + std::min(favour(k) + 1, 3));
    settingWrite("ModServicesFavor", s);
}
static std::string who() { return KINDS[kind].who; }
static float speed() { return (hurried ? 32.0f : 18.0f) + 2.0f * favour(kind); }
static void closeHood() { if (worker && g::DOES_ENTITY_EXIST(worker)) g::SET_VEHICLE_DOOR_SHUT(worker, 4, false); worker = 0; }

static void endCall() {
    ++gen;
    closeHood();
    if (styled) { for (int i = 0; i < 3; ++i) g::SET_PED_COMPONENT_VARIATION(me(), i == 0 ? 3 : i == 1 ? 4 : 6, look[i][0], look[i][1], 0); styled = false; }
    if (faded) { faded = false; g::DO_SCREEN_FADE_IN(500); }
    if (wreck && phase != LEAVING && g::DOES_ENTITY_EXIST(wreck)) g::DETACH_ENTITY(wreck, true, true);
    const bool was = phase || loading;
    if (van && myCar() == van && driver) stuff.letGo(driver);      // whoever is flying or driving you keeps doing it
    phase = IDLE; loading = false; wreck = driver = van = crate = 0;
    stuff.clear();
    if (was) activityEnd();
}
static void endJob() { if (job == 2) activityEnd(); job = 0; errand.clear(); }
static void stop() { endCall(); endJob(); muscle.clear(); guardEnd = 0; }

static void drive(Vec3 to, float speed) {
    dest = to;
    g::TASK_VEHICLE_DRIVE_TO_COORD(driver, van, to.x, to.y, to.z, speed, 0, g::GET_ENTITY_MODEL(van), speed > 25 ? 786468 : 786603, 8, -1);
    stuckAt = where(van); check = playMs() + 5000;
}
static void refund(const char *why) {
    if (paid) pay(paid);
    paid = 0; toast(why); endCall();
}
static void leave(const char *said) {
    if (said) toast(said);
    phase = LEAVING; since = playMs(); paid = 0; wandering = false;
}

static void fly(Vec3 to) {
    dest = to;
    g::TASK_HELI_MISSION(driver, van, 0, 0, to.x, to.y, to.z + 60, 4, 45, 10, -1, 80, 40, -1, 0);
}
static Vec3 roadByMe(int nth) {                // where they pull up: the road, not on top of you
    const Vec3 mine = myPlace();
    Vec3 road; float heading = 0; int lanes = 0;
    return g::GET_NTH_CLOSEST_VEHICLE_NODE_WITH_HEADING(mine.x, mine.y, mine.z, nth, &road, &heading, &lanes, 1, 3.0f, 0) && flat(road, mine) < 120 ? road : mine;
}
static void call(int k) {
    if (!needSix()) return;
    if (phase || loading) return toast("Someone is already on the way.");
    const int stars = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
    if (k == LAWYER && !stars) return toast("You have no stars to drop.");
    if (k == LAWYER && playMs() < lawyerAt) return toast("The lawyer is busy. Try again in " + clockOf(static_cast<int>((lawyerAt - playMs()) / 1000)) + ".");
    if (k == GUARD && guardEnd) return toast("You already have a bodyguard.");
    const int price = (k == LAWYER ? KINDS[k].price * stars : KINDS[k].price) * (10 - favour(k)) / 10;
    if (cashNow() < price) return toast("You can't afford it.");
    const int mine = g::GET_VEHICLE_PED_IS_IN(me(), true);
    int target = 0;
    if (k == TOW) {
        for (int c : nearbyCars(10)) if (g::IS_VEHICLE_SEAT_FREE(c, -1, false)) { target = c; break; }
        if (!target) return toast("Stand next to an empty car first.");
    }
    if (!activityStart(KINDS[k].label, endCall)) return;
    if (job == 1) job = 0;
    const int was = gen;
    loading = true;
    Vec3 at = spotAway(90.0f - 15 * favour(k), 160.0f - 30 * favour(k));
    if (k == HELI) at.z += 70;
    const int car = stuff.car(KINDS[k].car, at);
    if (was != gen) return stuff.drop(car);
    const int ped = car ? stuff.ped(KINDS[k].ped, at) : 0;
    if (was != gen) { stuff.drop(ped); return; }
    if (!ped || !pay(-price)) { toast("Nobody could make it. You were not charged."); return endCall(); }
    loading = false; phase = COMING; kind = k; paid = price; van = car; driver = ped; lastCar = mine; wreck = target;
    strikes = stop_ = 0; hurried = walked = tipped = false; since = playMs();
    g::SET_PED_INTO_VEHICLE(driver, van, -1);
    g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(driver, true);
    g::SET_VEHICLE_ENGINE_ON(van, true, true, false);
    stuff.blipOn(van, 1, 3, KINDS[k].label);
    if (k == HELI) {
        g::SET_ENTITY_COORDS(van, at.x, at.y, at.z, false, false, false, false);
        g::SET_HELI_BLADES_FULL_SPEED(van);
        dest = myPlace();
        fly(dest);
    } else drive(roadByMe(1), speed() + 4);
    toast(who() + " is on the way" + (price ? ". " + money(price) + "." : "."));
}

static int carByMe() {                         // the car you stand by, else the one you last drove
    if (myCar()) return myCar();
    for (int c : closestCars(8)) if (c != van) return c;
    return g::DOES_ENTITY_EXIST(lastCar) ? lastCar : 0;
}
static void arrived() {
    phase = WAITING; since = playMs();
    if (kind != HELI) g::TASK_VEHICLE_DRIVE_TO_COORD(driver, van, where(van).x, where(van).y, where(van).z, 0, 0, g::GET_ENTITY_MODEL(van), 786603, 100, -1);
    else g::CLEAR_PED_TASKS(driver);                    // so they don't take off without you
    if (kind == MECHANIC) {
        const int car = carByMe();
        if (!car) return refund("Dutch found no car. You got your money back.");
        if (distanceTo(car) > 15) {
            const Vec3 at = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 0, 5, 0);
            g::SET_ENTITY_COORDS(car, at.x, at.y, at.z, false, false, false, false);
            g::SET_VEHICLE_ON_GROUND_PROPERLY(car, 5);
        }
        worker = car; workAt = 0; walked = true; phase = WORKING;
        const Vec3 hood = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car, 0, 2.8f, 0);
        g::TASK_GO_TO_COORD_ANY_MEANS(driver, hood.x, hood.y, hood.z, 1.0f, 0, false, 786603, -1);
        return toast("Dutch is walking over to your hood.");
    }
    if (kind == MEDIC) { heal(); return leave("Rosa patched you up."); }
    if (kind == LAWYER) {
        sixCalm(); lawyerAt = playMs() + 600000;
        return leave("Ms. Vale made your stars go away.");
    }
    if (kind == CLEANER) {
        if (const int car = carByMe()) g::SET_VEHICLE_DIRT_LEVEL(car, 0);
        for (int c : nearbyCars(20)) g::SET_VEHICLE_DIRT_LEVEL(c, 0);
        g::CLEAR_PED_BLOOD_DAMAGE(me());
        return leave("Everything is washed.");
    }
    if (kind == TOW) {
        if (!g::DOES_ENTITY_EXIST(wreck) || !g::IS_VEHICLE_SEAT_FREE(wreck, -1, false)) { wreck = 0; return refund("That car is gone. You got your money back."); }
        g::ATTACH_ENTITY_TO_ENTITY(wreck, van, 0, 0, -2.5f, 1.1f, 0, 0, 0, false, false, false, false, 2, true, 0);
        return leave("The wreck is on the truck.");
    }
    if (kind == GUARD) {
        const int was = gen;
        const int man = stuff.ped(KINDS[GUARD].ped, where(van));
        if (was != gen) return stuff.drop(man);
        if (!man) return refund("Tank never showed. You got your money back.");
        stuff.things.erase(std::remove(stuff.things.begin(), stuff.things.end(), man), stuff.things.end());
        muscle.things.push_back(man);
        g::GIVE_WEAPON_TO_PED(man, joaat("weapon_smg"), 500, false, false);
        g::SET_PED_AS_GROUP_MEMBER(man, g::GET_PED_GROUP_INDEX(me()));
        muscle.blipOn(man, 1, 3, "Bodyguard");
        guardEnd = playMs() + 300000;
        return leave("Tank has your back for 5 minutes.");
    }
    if (kind == CRATE) {
        const int was = gen;
        const Vec3 v = where(van);
        const int box = stuff.prop("prop_box_ammo03a", vec(v.x + 2, v.y, v.z), false);
        if (was != gen) return stuff.drop(box);
        if (!box) return refund("The crate got lost. You got your money back.");
        g::PLACE_OBJECT_ON_GROUND_PROPERLY(box);
        crate = box; stuff.blipOn(box, 1, 8, "Gun crate");
    }
    toast(who() + (kind == FOOD ? " is here with your food." : kind == CRATE ? " dropped your crate by the van." : kind == STYLIST ? " is here with a rack of clothes." : " is here. Get in."));
}

static void mechanic() {
    if (!g::DOES_ENTITY_EXIST(worker)) { worker = 0; return refund("That car is gone. You got your money back."); }
    const Vec3 hood = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(worker, 0, 2.8f, 0);
    const int length = 12000 - 2000 * favour(MECHANIC);
    if (!workAt) {
        hudLine("Dutch is heading to the hood", GREY);
        if (flat(where(driver), hood) > 1.8f && playMs() - since < 9000) return;
        const int was = gen;
        const bool anim = loadAnim("mini@repair");
        if (was != gen) return;
        g::SET_ENTITY_HEADING(driver, g::GET_ENTITY_HEADING(worker) + 180);
        g::SET_VEHICLE_DOOR_OPEN(worker, 4, false, false);
        if (anim) play(driver, "mini@repair", "fixing_a_ped", 1, -1);
        workAt = playMs();
        return;
    }
    const float done = (playMs() - workAt) / static_cast<float>(length);
    hudBar("Repairs", done);
    if (myCar() == worker && g::GET_ENTITY_SPEED(worker) > 3) return leave("You drove off before Dutch was done.");
    g::SET_VEHICLE_ENGINE_HEALTH(worker, std::max(g::GET_VEHICLE_ENGINE_HEALTH(worker), 1000 * done));
    if (done < 1) return;
    g::SET_VEHICLE_FIXED(worker); g::SET_VEHICLE_ENGINE_HEALTH(worker, 1000);
    g::CLEAR_PED_TASKS(driver);
    g::TASK_ENTER_VEHICLE(driver, van, 20000, -1, 1.0f, 1, nullptr);
    leave("Dutch is done. Your car is as good as new.");
}

static void wait() {                           // food, the crate and the stylist need you there
    const bool near = !myCar() && distanceTo(kind == CRATE ? crate : van) < (kind == CRATE ? 4.0f : 8.0f);
    const int left = 120 - static_cast<int>((playMs() - since) / 1000);
    if (left <= 0) return styled ? (styled = false, leave("Juno packs up. Keep the look.")) : refund("Nobody showed up. You got your money back.");
    if (!near) hudLine(who() + " is waiting, " + howFar(distanceTo(van)) + " away", PINK);
    if (left <= 30) hudLine(who() + " leaves in " + clockOf(left), GREY);
    if (!near) return;
    if (kind == FOOD && ask(Key::E, "Eat the meal")) {
        const int was = gen;
        const bool anim = loadAnim("mp_player_inteat@burger");
        if (was != gen) return;
        if (anim) play(me(), "mp_player_inteat@burger", "mp_player_int_eat_burger", 49, 4000);
        heal(); leave("A hot meal. You feel much better.");
    } else if (kind == CRATE && ask(Key::E, "Open the crate")) {
        for (const char *gun : {"weapon_carbinerifle", "weapon_pumpshotgun", "weapon_smg"}) g::GIVE_WEAPON_TO_PED(me(), joaat(gun), 200, false, false);
        stuff.drop(crate); crate = 0;
        leave(oneLongGun() ? "A rifle, a shotgun and an SMG. What you can't carry is in your trunk." : "A rifle, a shotgun and an SMG. All yours.");
    } else if (kind == STYLIST) {
        const bool next = ask(Key::E, "Try another look"), done = ask(Key::R, "Keep this one");
        if (next) {
            for (int i = 0; i < 3; ++i) {
                const int part = i == 0 ? 3 : i == 1 ? 4 : 6;
                if (!styled) { look[i][0] = g::GET_PED_DRAWABLE_VARIATION(me(), part); look[i][1] = g::GET_PED_TEXTURE_VARIATION(me(), part); }
                if (const int many = g::GET_NUMBER_OF_PED_DRAWABLE_VARIATIONS(me(), part); many > 0) g::SET_PED_COMPONENT_VARIATION(me(), part, dice(many), 0, 0);
            }
            styled = true; since = playMs();
        } else if (done) { styled = false; leave("Looking sharp."); }
    }
}

static void skip(Vec3 to, int then) {          // fade, move them, fade back
    jumpTo = to; after = then;
    phase = FADING; faded = true; fadeAt = playMs() + 700;
    g::DO_SCREEN_FADE_OUT(500);
}
static void nextStop() {
    if (++stop_ >= 5) return leave("That was the tour. Get out when you like.");
    drive(vec(TOUR[stop_].x, TOUR[stop_].y, TOUR[stop_].z), 14);
}
static bool marker(Vec3 *to) {
    const int b = g::GET_FIRST_BLIP_INFO_ID(8);
    if (!g::DOES_BLIP_EXIST(b)) return false;
    *to = g::GET_BLIP_INFO_ID_COORD(b);
    return true;
}
static void stuck() {
    if (playMs() < check) return;
    check = playMs() + 5000;
    const Vec3 now = where(van);
    Vec3 to = dest;
    if (flat(now, stuckAt) > 4) {
        strikes = 0; stuckAt = now;
        if (phase != COMING || flat(roadByMe(1), dest) <= 25) return;          // you moved: aim at your road again
        to = roadByMe(1);
    } else if (phase == COMING) {
        if (++strikes >= 3) {
            const Vec3 near = spotAway(35, 60);
            g::SET_ENTITY_COORDS(van, near.x, near.y, near.z, false, false, false, false);
            g::SET_VEHICLE_ON_GROUND_PROPERLY(van, 5);
            strikes = 0;
        }
        to = roadByMe(1 + strikes);           // try another road
    }
    drive(to, phase == COMING ? speed() + 4 : kind == LIMO ? 14.0f : speed());
}

static void ride() {
    const bool in = myCar() == van;
    if (phase == WAITING) {
        if (!in) {
            if (distanceTo(van) < 8) { if (ask(Key::E, "Get in the back")) g::TASK_ENTER_VEHICLE(me(), van, 10000, 2, 1.0f, 1, nullptr); }
            else hudLine(who() + " is waiting, " + howFar(distanceTo(van)) + " away", PINK);
            const int left = 90 - static_cast<int>((playMs() - since) / 1000);
            if (left <= 30) hudLine(who() + " leaves in " + clockOf(std::max(left, 0)), GREY);
            if (left <= 0) leave("The driver got tired of waiting.");
            return;
        }
        if (kind == TAXI || kind == HELI) {
            Vec3 to;
            if (!marker(&to)) return hudLine("Set a marker on your map", PINK);
            if (kind == HELI) fly(to);
            else {
                const int fare = static_cast<int>(flat(myPlace(), to) * 0.05f) * (10 - favour(TAXI)) / 10;
                if (!pay(-fare)) return leave("You can't afford that trip.");
                if (fare) toast("The fare is " + money(fare) + ".");
                drive(to, speed());
            }
        } else if (kind == GETAWAY) {
            g::SET_DRIVER_ABILITY(driver, 1.0f);
            g::SET_DRIVER_AGGRESSIVENESS(driver, 1.0f);
            hurried = true; loseAt = 0;
            drive(spotAway(600, 900), speed() + 8);
        } else drive(vec(TOUR[0].x, TOUR[0].y, TOUR[0].z), 14);
        phase = RIDING; talkAt = playMs() + static_cast<unsigned long long>(8000 * pace());
        return;
    }
    if (!in) return leave("You got out. The driver heads off.");
    if (kind != HELI) stuck();
    const int far = static_cast<int>(flat(where(van), dest));
    if (playMs() >= talkAt) {
        talkAt = playMs() + static_cast<unsigned long long>(25000 * pace());
        say(driver, "GENERIC_HOWS_IT_GOING", "GENERIC_HI");
        toast(who() + " says \"" + TALK[dice(static_cast<int>(std::size(TALK)))] + "\"");
    }
    if (kind == TAXI || kind == HELI) {
        hudLine("To your marker, " + howFar(static_cast<float>(far)), PINK);
        if (Vec3 to; marker(&to) && flat(to, dest) > 30) { if (kind == HELI) fly(to); else drive(to, speed()); }
        if (kind == TAXI && ask(Key::R, hurried ? "Take it easy" : "Step on it")) { hurried = !hurried; drive(dest, speed()); }
        if (ask(Key::T, kind == TAXI ? "Skip the ride, $100" : "Skip the flight")) {
            if (kind == TAXI && !pay(-100)) return toast("You can't afford it.");
            return skip(dest, RIDING);
        }
    } else if (kind == LIMO) {
        hudLine("Tour stop " + std::to_string(stop_ + 1) + " of 5", PINK);
        if (ask(Key::T, "Next stop")) return skip(dest, RIDING);
    } else if (g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID())) {
        const int need = 40000 - 7000 * favour(GETAWAY);
        if (!loseAt) loseAt = playMs();
        hudBar("Losing them", (playMs() - loseAt) / static_cast<float>(need));
        if (playMs() - loseAt >= static_cast<unsigned long long>(need)) sixCalm();
    } else hudLine("Clear. Dropping you off", PINK);
    if (flat(where(van), dest) < (kind == HELI ? 60 : 30)) {
        if (kind == HELI) return skip(dest, LEAVING);                        // set down on the road there
        if (kind == LIMO) { toast(TOUR[stop_].line); return nextStop(); }
        if (kind == GETAWAY && g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID())) return drive(spotAway(600, 900), speed() + 8);
        g::TASK_LEAVE_VEHICLE(me(), van, 0);
        leave(kind == TAXI ? "You are there. Enjoy your day." : "You're clear. Nice doing business.");
    }
}

static void deal() {
    hudLine("Weapon dealer", PINK);
    if (distanceTo(van) > 10) hudLine("Walk up to the van");
    else {
        const bool ammo = ask(Key::E, "Ammo, $300"), armor = ask(Key::R, "Armor, $500");
        if (ammo || armor) {
            if (!pay(ammo ? -300 : -500)) toast("You can't afford it.");
            else if (armor) { g::SET_PED_ARMOUR(me(), 100); toast("Armor on."); }
            else { for (unsigned gun : gunsOwned()) g::ADD_AMMO_TO_PED(me(), gun, 120); toast("Your guns are stocked up."); }
        }
    }
    if (playMs() - since > 90000) leave("The dealer drives off.");
}

// The fixer calls on their own now and then with an envelope to run across town.
static void fixer() {
    if (!job) {
        if (!fixerAt) fixerAt = playMs() + static_cast<unsigned long long>(480000 * pace());
        if (phase || loading || playMs() < fixerAt) return;
        fixerAt = playMs() + 5000;
        if ((myCar() && g::GET_ENTITY_SPEED(myCar()) > 2) || !mayHappen(120)) return;
        job = 1; jobEnd = playMs() + 20000; jobPay = 500 + 100 * dice(11);
        fixerAt = playMs() + static_cast<unsigned long long>(720000 * pace());
        return toast("Rook, your fixer, has a small job for " + money(jobPay) + ".");
    }
    if (job == 1) {
        if (playMs() >= jobEnd) { job = 0; return; }
        const bool yes = ask(Key::E, "Take Rook's job"), no = ask(Key::G, "Not now");
        if (no) job = 0;
        if (!yes || !activityStart("Fixer job", endJob)) return;
        drop_ = spotAway(350, 700);
        errand.blip(drop_, 1, 8, "Drop the envelope", true);
        job = 2; jobEnd = playMs() + 150000;
        return;
    }
    const Vec3 mine = myPlace();
    const float far = flat(mine, drop_);
    hudLine("Drop the envelope, " + howFar(far) + ", " + clockOf(static_cast<int>((jobEnd - std::min(jobEnd, playMs())) / 1000)), PINK);
    if (far < 80) g::DRAW_MARKER(1, drop_.x, drop_.y, drop_.z - 1, 0, 0, 0, 0, 0, 0, 3, 3, 1, PINK.r, PINK.g, PINK.b, 120, false, false, 2, false, nullptr, nullptr, false);
    if (far < 6) { pay(jobPay); toast("Envelope dropped. Rook paid " + money(jobPay) + "."); return endJob(); }
    if (playMs() >= jobEnd) { toast("Too slow. Rook gave the job to someone else."); endJob(); }
}

static void quit() {
    if (!phase && !loading) {
        if (!guardEnd) return toast("Nobody is on a call.");
        muscle.clear(); guardEnd = 0; return toast("Your bodyguard went home.");
    }
    if (phase == COMING && paid) return refund("Call canceled. You got your money back.");
    toast("Call ended."); endCall();
}

static void tick() {
    if (guardEnd && (playMs() >= guardEnd || !alive(muscle.things.empty() ? 0 : muscle.things[0]))) {
        for (int m : std::vector<int>(muscle.things)) { g::REMOVE_PED_FROM_GROUP(m); muscle.letGo(m); }
        muscle.clear(); guardEnd = 0; toast("Your bodyguard's shift is over.");
    }
    if (job || !phase) fixer();
    if (!phase) return;
    if (phase == LEAVING) {
        const bool offer = !tipped && kind != LAWYER && favour(kind) < 3 && playMs() - since < 6000 && !myCar() && g::DOES_ENTITY_EXIST(driver) && distanceTo(driver) < 12;
        if (offer && ask(Key::E, "Tip $50")) {
            if (pay(-50)) { tipped = true; addFavour(kind); toast(who() + " will be quicker and cheaper next time."); } else toast("You can't afford it.");
        }
        if (!wandering && (!offer || tipped) && (!walked || g::GET_VEHICLE_PED_IS_IN(driver, false) == van) && myCar() != van && g::DOES_ENTITY_EXIST(driver) && g::DOES_ENTITY_EXIST(van)) { wandering = true; if (kind == HELI) fly(spotAway(600, 900)); else g::TASK_VEHICLE_DRIVE_WANDER(driver, van, 18, 786603); }   // not while you climb out
        if (playMs() - since > 15000 || !g::DOES_ENTITY_EXIST(van) || (myCar() != van && distanceTo(van) > 90)) {
            for (int e : std::vector<int>(stuff.things)) if (e != myCar()) stuff.letGo(e);
            endCall();
        }
        return;
    }
    if (!alive(driver) || !g::DOES_ENTITY_EXIST(van)) return refund("Your call fell through. You got your money back.");
    if (phase == COMING) {
        if (ask(Key::G, "Quit the call")) return quit();
        const float far = distanceTo(van);
        hudLine(who() + " is on the way, " + howFar(far), PINK);
        if (kind == HELI) {
            if (far > 90 && playMs() - since < 25000) return;
            Vec3 pad = roadByMe(1);
            return skip(pad, WAITING);
        }
        if (far < 12 || (far < 60 && g::GET_ENTITY_SPEED(van) < 1 && flat(where(van), dest) < 12)) return arrived();
        if (playMs() - since > 90000) return refund("They couldn't reach you. You got your money back.");
        return stuck();
    }
    if (phase == FADING) {
        if (playMs() < fadeAt) return;
        Vec3 to = jumpTo; float heading = 0;
        if (Vec3 road; roadNear(jumpTo, &road, &heading)) to = road;
        g::SET_ENTITY_COORDS(van, to.x, to.y, to.z, false, false, false, false);
        g::SET_VEHICLE_ON_GROUND_PROPERLY(van, 5);
        faded = false; g::DO_SCREEN_FADE_IN(500);
        phase = after;
        if (after == WAITING) arrived();
        else if (after == LEAVING) { g::TASK_LEAVE_VEHICLE(me(), van, 0); leave("Skye set you down. Safe travels."); }
        return;
    }
    if (phase == WORKING) return mechanic();
    if (phase == WAITING && (kind == FOOD || kind == CRATE || kind == STYLIST)) return wait();
    if (kind == DEALER) return deal();
    ride();
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Services";
        for (int i = 0; i < COUNT; ++i) p.items.push_back(action(KINDS[i].label, KINDS[i].hint, [i] { call(i); }));
        p.items.push_back(action("Quit the call", "Send them away. Full refund before they arrive.", quit));
    }
    return p;
}
}
const Mod servicesMod = {"Services", "Call a taxi, a mechanic, food or backup.", In::Six, page, tick, stop};
