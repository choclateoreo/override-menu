// Police tactics: warnings, arrests and the ride in, traffic stops, roadblocks, searches and hiding.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>

namespace {                                    // several of these files use the same names
static constexpr struct { const char *label; int price, chance; } BRIBES[] = {{"$200", 200, 3}, {"$1,000", 1000, 6}, {"$3,000", 3000, 9}};
static constexpr struct { const char *name; float x, y, z; } STATIONS[] = {       // front doors, checked with tools/places.py
    {"Mission Row", 428, -984, 30.7f}, {"Davis", 360, -1583, 29.3f}, {"Rockford Hills", -561, -133, 38}, {"Vinewood", 638, 1, 82.8f},
    {"La Mesa", 826, -1290, 28.2f}, {"Sandy Shores", 1855, 3683, 34}, {"Paleto Bay", -447, 6010, 31.7f}};
enum Stop { None, Pull, Walking, Window, Leaving };
static Stuff block_, dogs, party, air, patrol, van;
static std::vector<int> officers;
static bool surrender = true, keepGuns = true, search = true, radio = true, traffic = true, roadblocks, spikes, hounds, hide = true, heli = true, rides = true;
static int bribe = 1, stars, had, gen, cop, ticket, fine, argued, strip, wasCar, searchStars, station, officer, patrolCar;
static bool talked, changed, spiked, shouted, sawGun, station_ride;
static unsigned wasClothes;
static float hidden;
static Vec3 lastSeen, blockAt, stripAt;
static unsigned long long slowAt, cuffUntil, rideUntil, fadeAt, graceUntil, gunAwayAt, hideFrom, ticketUntil, ticketNext, blockNext, heliNext, searchFrom, searchUntil, radioNext, dogNext, blipNext, torchNext;

static float flat(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
static bool isCop(int ped) { const int type = g::GET_PED_TYPE(ped); return type == 6 || type == 27 || type == 29; }
static bool ours(int ped) { return std::find(officers.begin(), officers.end(), ped) != officers.end(); }
static bool night() { const int h = g::GET_CLOCK_HOURS(); return h >= 20 || h < 6; }
static bool armed() { return g::IS_PED_ARMED(me(), 6); }
static int copWithin(float reach) {
    for (int ped : closestPeds(reach)) if (isCop(ped) && alive(ped) && g::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(ped, me(), 17)) return ped;
    return 0;
}
static unsigned clothes() {
    unsigned h = 17;
    for (int part : {3, 4, 6, 8, 11}) h = h * 31 + g::GET_PED_DRAWABLE_VARIATION(me(), part) * 64 + g::GET_PED_TEXTURE_VARIATION(me(), part);
    return h;
}
static const char *colour(int car) {
    int first = 0, second = 0;
    g::GET_VEHICLE_COLOURS(car, &first, &second);
    if (first >= 27 && first <= 35) return "red";
    if (first >= 49 && first <= 59) return "green";
    if (first >= 61 && first <= 74) return "blue";
    if (first == 88 || first == 89) return "yellow";
    if (first == 111 || first == 112) return "white";
    return first >= 0 && first <= 15 ? "dark" : "painted";
}

static void chief(const std::string &line) { if (radio) toast("Chief: " + line); }
// What the chief says now and then, picked from what you're doing.
static void chatter(int car) {
    std::vector<std::string> l = {"Stay on it. I want this one before lunch.", "Somebody tell me you have eyes on them.", "Every unit, keep your radios on.",
        "I've had three calls from the mayor's office.", "Nobody goes home until this is done.", "Check the alleys. They love an alley."};
    if (car) {
        const std::string c = colour(car);
        l = {"We're after a " + c + " car. Call in every plate.", "A " + c + " car, people. How many can there be?", "Suspect drives like they stole it.",
             "Box that " + c + " car in at the next light.", "Don't scratch the cruisers. We're out of money.", "They're in a " + c + " car. Stay on its tail."};
    } else l.insert(l.end(), {"Suspect is on foot. Run, people.", "They can't run forever. Can they?", "Watch the rooftops and the bus stops."});
    if (stars >= 3) l.insert(l.end(), {"Three stars. Wake up the air unit.", "This is now my whole evening.", "Block the roads. All of them."});
    if (night()) l.insert(l.end(), {"It's dark out there. Use your torches.", "Night shift, this one is yours."});
    chief(l[dice(static_cast<int>(l.size()))]);
}

static int count() { std::erase_if(officers, [](int p) { return !g::DOES_ENTITY_EXIST(p); }); return static_cast<int>(officers.size()); }
// A new officer or dog. 0 when the police were stopped while the model loaded, or there are 8 officers already.
static int spawn(Stuff &s, const char *model, Vec3 at, int type) {
    if (type == 6 && count() >= 8) return 0;
    const int was = gen;
    const int ped = s.ped(model, at, 0, type);
    if (was != gen) { s.drop(ped); return 0; }
    if (ped && type == 6) { officers.push_back(ped); g::GIVE_WEAPON_TO_PED(ped, joaat("weapon_pistol"), 200, false, true); }
    return ped;
}
static int cruiser(Stuff &s, Vec3 at, float heading, const char *model = "police") {
    const int was = gen;
    const int c = s.car(model, at, heading);
    if (was != gen) { s.drop(c); return 0; }
    return c;
}

static void endGrace() {
    if (!graceUntil) return;
    graceUntil = 0; g::SET_POLICE_IGNORE_PLAYER(g::PLAYER_ID(), false);
    if (cop && g::DOES_ENTITY_EXIST(cop)) g::CLEAR_PED_TASKS(cop);
}
static void uncuff() {
    if (!cuffUntil) return;
    cuffUntil = 0; posed = false; g::SET_POLICE_IGNORE_PLAYER(g::PLAYER_ID(), false);
    if (rideUntil) g::CLEAR_PED_TASKS_IMMEDIATELY(me()); else g::CLEAR_PED_TASKS(me());   // immediately: out of the back seat
    if (fadeAt) g::DO_SCREEN_FADE_IN(500);
    rideUntil = fadeAt = 0;
    van.clear();
}
static void endBlock() { block_.clear(); strip = 0; spiked = false; }
static void leave(Stuff &s) { for (int e : std::vector<int>(s.things)) s.letGo(e); s.clear(); }      // they walk or drive off, nobody blinks out in front of you
static void endSearch() { leave(party); searchUntil = 0; }
static void endStop() { leave(patrol); ticket = officer = patrolCar = 0; }
static void stop() {
    ++gen;
    endGrace(); uncuff(); endBlock(); endSearch(); endStop(); dogs.clear(); air.clear(); officers.clear();
    had = stars = cop = 0; talked = shouted = sawGun = false; hidden = 0; hideFrom = gunAwayAt = 0;
}
static void letOff(const char *why) { sixCalm(); endGrace(); had = stars = cop = 0; hidden = 0; hideFrom = 0; endBlock(); endSearch(); dogs.clear(); air.clear(); toast(why); }

static void giveUp() {
    const int was = gen;
    const bool anim = loadAnim("mp_arresting"); if (was != gen) return;
    endGrace(); endStop();
    cuffUntil = playMs() + 4000; posed = true; station_ride = rides;
    g::SET_POLICE_IGNORE_PLAYER(g::PLAYER_ID(), true);       // they stop shooting while you give up
    g::TASK_HANDS_UP(me(), 2000, cop, -1, false);
    if (anim) cop = -1;                        // cuffs go on once the hands have been up
}
static void release() {
    const int cost = std::min(fine, std::max(cashNow(), 0));
    const bool drove = rideUntil != 0;
    if (drove) {
        const auto &s = STATIONS[station];
        g::CLEAR_PED_TASKS_IMMEDIATELY(me());
        g::SET_ENTITY_COORDS(me(), s.x, s.y, s.z, false, false, false, false);
    }
    uncuff();
    pay(-cost);
    if (!keepGuns) g::REMOVE_ALL_PED_WEAPONS(me(), true);
    toast("You paid a " + money(cost) + (drove ? " fine and walked out." : " fine."));
}
static void startRide() {
    const Vec3 mine = myPlace();
    station = 0;
    for (int i = 1; i < 7; ++i)
        if (flat(mine, vec(STATIONS[i].x, STATIONS[i].y, 0)) < flat(mine, vec(STATIONS[station].x, STATIONS[station].y, 0))) station = i;
    const auto &s = STATIONS[station];
    const int was = gen;
    const int car = cruiser(van, g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 3, 0, 0), g::GET_ENTITY_HEADING(me())); if (was != gen) return;
    const int driver = car ? spawn(van, "s_m_y_cop_01", mine, 6) : 0; if (was != gen) return;
    if (!driver) return release();             // no car to be had: pay where you stand
    rideUntil = playMs() + 9000;
    g::CLEAR_PED_TASKS_IMMEDIATELY(me());
    g::SET_PED_INTO_VEHICLE(driver, car, -1);
    g::SET_PED_INTO_VEHICLE(me(), car, 2);
    g::SET_VEHICLE_SIREN(car, true);
    g::TASK_VEHICLE_DRIVE_TO_COORD(driver, car, s.x, s.y, s.z, 15.0f, 0, joaat("police"), 786603, 10.0f, 10.0f);
    chief(std::string("Bring them to ") + s.name + ". I'll put the coffee on.");
}
static void cuffed() {
    const auto t = playMs();
    block({21, 22, 23, 24, 25, 30, 31, 59, 75});                     // no walking off in cuffs
    if (rideUntil) {
        hudLine(std::string("On the way to ") + STATIONS[station].name, PINK);
        if (!fadeAt && (t >= rideUntil || ask(Key::G, "Skip the ride"))) { g::DO_SCREEN_FADE_OUT(500); fadeAt = t + 700; }
        if (fadeAt && t >= fadeAt) release();
        return;
    }
    hudLine("You're under arrest", PINK);
    if (cop < 0 && t + 2000 >= cuffUntil) { cop = 0; play(me(), "mp_arresting", "idle", 49, 2000); }
    if (t < cuffUntil) return;
    fine = 500 * std::max(had, 1);
    sixCalm(); had = stars = cop = 0; endBlock(); endSearch(); dogs.clear(); air.clear();
    if (station_ride) startRide(); else release();
}
static void offers() {
    if (ask(Key::E, "Give up")) return giveUp();
    if (stars != 1) return;
    const auto wait = [] { if (graceUntil) graceUntil = playMs() + 7000; };      // they hear you out
    const auto &b = BRIBES[bribe];
    if (!talked) {
        if (!ask(Key::R, "Talk your way out")) return;
        talked = true; wait();
        if (dice(10) < 3) return letOff("The officer lets it go.");
        toast("The officer isn't buying it. Money might help.");
    } else if (argued >= 0 && ask(Key::R, ("Offer " + std::string(b.label)).c_str())) {
        if (cashNow() < b.price) return toast("You can't afford it.");
        argued = -1; pay(-b.price); wait();
        if (dice(10) < b.chance) return letOff("The officer takes the money and walks.");
        crime(2, true); toast("The officer keeps the money and calls it in.");
    }
}
// At 1 or 2 stars an officer who finds you unarmed shouts first, and takes you in if you stay put.
static void grace(int car) {
    const auto t = playMs();
    const float speed = g::GET_ENTITY_SPEED(me());
    if (stars > 2 || !cop || car || armed() || g::IS_PED_SHOOTING(me()) || speed > 2.5f || distanceTo(cop) > 35) { endGrace(); return toast("They're coming for you."); }
    hudBar("Hands up or run", static_cast<float>(graceUntil > t ? graceUntil - t : 0) / 7000);
    if (t >= graceUntil) { endGrace(); return toast("They're done waiting."); }
    offers();
}

static void walkAway() {
    ticket = Leaving; ticketUntil = playMs() + 10000;
    if (officer && g::DOES_ENTITY_EXIST(officer) && patrolCar) g::TASK_ENTER_VEHICLE(officer, patrolCar, -1, -1, 1.0f, 1, nullptr);
}
static void fled(int level, const char *why) { endStop(); ticketNext = playMs() + 60000; crime(level, true); toast(why); }
static void pullOver(int car, bool wrongWay, float speed) {
    const int was = gen;
    ticket = Pull; argued = 0; ticketUntil = playMs() + 25000;
    fine = wrongWay ? 250 : std::clamp(static_cast<int>(speed) * 5, 150, 500);
    patrolCar = cruiser(patrol, g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car, 0, -25, 0), g::GET_ENTITY_HEADING(car)); if (was != gen) return;
    officer = patrolCar ? spawn(patrol, "s_m_y_cop_01", myPlace(), 6) : 0; if (was != gen) return;
    if (officer) {
        g::SET_PED_INTO_VEHICLE(officer, patrolCar, -1);
        g::SET_VEHICLE_SIREN(patrolCar, true);
        g::TASK_VEHICLE_ESCORT(officer, patrolCar, car, -1, 40.0f, 786603, 6.0f, 0, 20.0f);
        say(officer, "STOP_VEHICLE_CAR_MEGAPHONE");
    }
    toast(wrongWay ? "Wrong side of the road. Pull over." : "Too fast. Pull over.");
}
static void ticketTick(int car, float speed) {
    const auto t = playMs();
    if (!ticket) {
        if (!traffic || !car || stars || t < ticketNext || speed < 5) return;
        const int against = g::GET_TIME_SINCE_PLAYER_DROVE_AGAINST_TRAFFIC(g::PLAYER_ID());
        static unsigned long long since = 0;               // three seconds of it: overtaking is fine
        if (against < 0 || against > 500) since = 0; else if (!since) since = t;
        const bool wrong = since && t - since > 3000;
        if (speed < 36 && !wrong) return;                  // 36 is about 80 mph
        ticketNext = t + 1000;
        if (copWithin(45) && mayHappen(90)) pullOver(car, wrong, speed);
        return;
    }
    ticketNext = t + static_cast<unsigned long long>(60000 * pace());
    if (stars) return endStop();
    if (ticket == Leaving) { if (t >= ticketUntil) endStop(); return; }
    hudLine(ticket == Pull ? "Pull over" : "Traffic ticket, " + money(fine), PINK);
    if (ticket == Pull) {
        if (speed < 1 && car) {
            ticket = Walking; ticketUntil = t + 8000;
            if (officer) { g::TASK_LEAVE_VEHICLE(officer, patrolCar, 0); g::TASK_GO_TO_ENTITY(officer, car, -1, 2.0f, 1.0f, 1073741824.0f, 0); }
        } else if (t > ticketUntil || !car) fled(1, "You ran from a traffic stop.");
        return;
    }
    if (!car || speed > 6) return fled(1, "You drove off from a traffic stop.");
    if (armed()) return fled(2, "The officer saw your gun.");
    if (ticket == Walking) {
        if (t >= ticketUntil || (officer && distanceTo(officer) < 3.5f)) {
            ticket = Window; ticketUntil = t + 20000;
            if (officer) { g::TASK_TURN_PED_TO_FACE_ENTITY(officer, me(), -1); say(officer, "CRIMINAL_WARNING"); }
            toast("Officer: Know why I stopped you?");
        }
        return;
    }
    if (t > ticketUntil) return fled(1, "The officer lost patience.");
    if (ask(Key::E, "Pay the ticket")) {
        if (cashNow() < fine) return toast("You can't afford it.");
        pay(-fine); walkAway(); return toast("Ticket paid. Drive safe.");
    }
    if (ask(Key::R, argued ? "Refuse it" : "Argue it")) {
        if (argued++) return fled(1, "You refused the ticket. Now it's a chase.");
        if (dice(10) < 4) { walkAway(); return toast("Officer: Just a warning this time."); }
        fine += 100; ticketUntil = t + 20000; toast("Officer: Now it costs more.");
    }
}

static void roadblock(int car) {
    const Vec3 mine = myPlace(), ahead = g::GET_ENTITY_FORWARD_VECTOR(car);
    Vec3 road; float heading = 0;
    if (!roadNear(vec(mine.x + ahead.x * 160, mine.y + ahead.y * 160, mine.z), &road, &heading)) return;
    if (flat(mine, road) < 90 || (road.x - mine.x) * ahead.x + (road.y - mine.y) * ahead.y < 0) return;
    const float turn = heading * 0.01745f, ax = std::cos(turn), ay = std::sin(turn);        // across the road
    if (std::abs(-ay * ahead.x + ax * ahead.y) < 0.7f) return;                              // a side road, not the one you're on
    const int was = gen;
    blockAt = road;
    for (float side : {-3.0f, 3.0f}) {
        const int c = cruiser(block_, vec(road.x + ax * side, road.y + ay * side, road.z), heading + 90); if (was != gen) return;
        if (c) g::SET_VEHICLE_SIREN(c, true);
    }
    for (int i = -1; i <= 1; ++i)
        if (const int p = spawn(block_, "s_m_y_cop_01", vec(road.x + ax * i * 3 + ahead.x * 3, road.y + ay * i * 3 + ahead.y * 3, road.z), 6)) g::TASK_COMBAT_PED(p, me(), 0, 16);
        else if (was != gen) return;
    if (spikes && stars >= 4) {
        stripAt = vec(road.x - ahead.x * 14, road.y - ahead.y * 14, road.z);
        const int s = block_.prop("p_ld_stinger_s", stripAt, false); if (was != gen) return block_.drop(s);
        if ((strip = s) != 0) { g::SET_ENTITY_HEADING(s, heading + 90); g::PLACE_OBJECT_ON_GROUND_PROPERLY(s); g::FREEZE_ENTITY_POSITION(s, true); }
    }
    chief(strip ? "Roadblock is up ahead of them, spikes too." : "Roadblock is up ahead of them.");
}
static void blockTick(int car) {
    if (block_.things.empty()) {
        if (roadblocks && car && stars >= 3 && playMs() >= blockNext) { blockNext = playMs() + 5000; roadblock(car); }
        return;
    }
    const Vec3 mine = myPlace(), ahead = g::GET_ENTITY_FORWARD_VECTOR(car ? car : me());
    const float far = flat(mine, blockAt);
    if (stars < 3 || far > 260 || (far > 60 && (blockAt.x - mine.x) * ahead.x + (blockAt.y - mine.y) * ahead.y < 0)) { endBlock(); blockNext = playMs() + 20000; }
}

static void searchTick(int car) {
    const auto t = playMs();
    if (t >= searchUntil) { endSearch(); return chief("Call it off. They're long gone."); }
    const float left = static_cast<float>(searchUntil - t) / (searchUntil - searchFrom), reach = 20 + 100 * left;
    if (t >= blipNext) {
        blipNext = t + 5000;
        while (!party.blips.empty()) { const int b = party.blips.back(); party.unblip(b); }
        if (const int b = g::ADD_BLIP_FOR_RADIUS(lastSeen.x, lastSeen.y, lastSeen.z, reach)) { g::SET_BLIP_COLOUR(b, 8); g::SET_BLIP_ALPHA(b, 90); party.blips.push_back(b); }
    }
    if (t >= torchNext && night()) {          // torches only light while they aim, so they stop and sweep, then walk on
        torchNext = t + 4000;
        static bool sweep; sweep = !sweep;
        for (int p : party.things)
            if (!alive(p)) continue;
            else if (sweep) g::TASK_AIM_GUN_AT_COORD(p, lastSeen.x + dice(30) - 15, lastSeen.y + dice(30) - 15, lastSeen.z, 4000, false, false);
            else g::TASK_WANDER_IN_AREA(p, lastSeen.x, lastSeen.y, lastSeen.z, 40, 3, 2);
    }
    hudBar("Last seen", left);
    const bool now = wasCar ? car != wasCar : clothes() != wasClothes;
    if (now && !changed) toast("You look different. They can't pick you out.");
    changed = now;
    if (changed || flat(myPlace(), lastSeen) > reach) return;
    const float spot = 3 + 14 * (1 - (hide ? hidden : 0));       // the better you hide, the closer they have to come
    for (int ped : party.things)
        if (alive(ped) && distanceTo(ped) < spot && g::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(ped, me(), 17)) {
            endSearch(); crime(searchStars, true); return chief("There they are. All units, move.");
        }
}
static void startSearch() {
    if (!search || had < 2 || activityOn() || nowMs() - calmedAt < 1000) return;
    const int was = gen;
    searchStars = std::min(had, 3); searchFrom = playMs(); searchUntil = searchFrom + 60000; blipNext = torchNext = 0; changed = false;
    toast("Search party out. Change your clothes or car, or hide.");
    for (int i = 0; i < 3; ++i) {
        const float turn = i * 2.1f;
        const int p = spawn(party, "s_m_y_cop_01", vec(lastSeen.x + std::sin(turn) * 25, lastSeen.y + std::cos(turn) * 25, lastSeen.z), 6); if (was != gen) return;
        if (!p) continue;
        g::GIVE_WEAPON_COMPONENT_TO_PED(p, joaat("weapon_pistol"), 0x359B7AAE);   // the pistol flashlight
        g::TASK_WANDER_IN_AREA(p, lastSeen.x, lastSeen.y, lastSeen.z, 40, 3, 2);
    }
}

// How well you're hidden, 0..1, from what you're doing right now.
static float cover(int car) {
    const float speed = g::GET_ENTITY_SPEED(car ? car : me());
    float h = speed < 0.5f ? 0.2f : 0.0f;
    if (car && speed < 0.5f && !g::GET_IS_VEHICLE_ENGINE_RUNNING(car)) h += 0.6f;
    if (!car && g::GET_PED_STEALTH_MOVEMENT(me())) h += 0.35f;
    if (!car && speed < 2) { int crowd = 0; for (int p : closestPeds(8)) crowd += alive(p) && !isCop(p); if (crowd >= 3) h += 0.45f; }
    if (night()) h += 0.2f;
    return std::min(h, 1.0f);
}
static void airTick() {
    if (air.things.empty()) {
        if (!heli || stars < 3 || playMs() < heliNext || !night()) return;
        heliNext = playMs() + 30000;
        const Vec3 m = myPlace();
        const int was = gen;
        const int h = cruiser(air, vec(m.x - 60, m.y - 60, m.z + 50), 0, "polmav");
        if (was != gen || !h) return;
        const int pilot = spawn(air, "s_m_y_cop_01", vec(m.x, m.y, m.z + 60), 6); if (was != gen) return;
        if (!pilot) return air.clear();
        g::SET_PED_INTO_VEHICLE(pilot, h, -1);
        g::SET_HELI_BLADES_FULL_SPEED(h);
        g::TASK_HELI_MISSION(pilot, h, 0, me(), 0, 0, 0, 7, 30.0f, 25.0f, -1.0f, 50, 30, -1.0f, 0);
        g::SET_VEHICLE_SEARCHLIGHT(h, true, true);
        chief("Air unit is up. Put a light on them.");
    } else if (stars < 3 || distanceTo(air.things[0]) > 400) air.clear();
}

// Four times a second: what the police know.
static void look(int car) {
    const auto t = playMs();
    stars = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
    cop = 0;
    if (!stars) {
        talked = shouted = sawGun = false; argued = 0; hideFrom = gunAwayAt = 0; endGrace(); dogs.clear(); air.clear();
        if (had) { startSearch(); had = 0; }
        hidden = searchUntil && hide ? cover(car) : 0;
        return;
    }
    if (searchUntil) endSearch();
    const bool fresh = !had;
    cop = copWithin(12);
    const int seen = cop ? cop : copWithin(60);
    if (fresh || seen) { lastSeen = myPlace(); wasCar = car; wasClothes = clothes(); }
    had = stars;
    if (radio && (fresh || t >= radioNext)) {
        radioNext = t + 60000;
        if (fresh) chief(car ? std::string("We want a ") + colour(car) + " car. Go get it." : std::string("We want someone on foot. Go get them.")); else chatter(car);
    }
    hidden = hide && !seen ? cover(car) : 0;
    if (hidden < 0.6f) hideFrom = 0;
    else if (!hideFrom) hideFrom = t + 15000 * stars;
    else if (t >= hideFrom) return letOff("You stayed out of sight. They gave up.");
    // At 1 or 2 stars: a warning first, and putting the gun away calms them down.
    if (surrender && stars <= 2 && !car && !posed) {
        const bool gun = armed();
        sawGun |= gun;
        if (!shouted && !gun && !handsBusy() && !activityOn() && !graceUntil) if (const int near = cop ? cop : copWithin(25); near && !ours(near)) {
            shouted = true; cop = near; graceUntil = t + 7000;
            g::SET_POLICE_IGNORE_PLAYER(g::PLAYER_ID(), true);
            g::TASK_AIM_GUN_AT_ENTITY(near, me(), 7000, false);
            say(near, "STOP_ON_FOOT_MEGAPHONE", "DRAW_GUN");
            toast("Officer: Stop right there. Hands where I can see them.");
        }
        if (stars == 2 && sawGun && !gun && seen && g::GET_ENTITY_SPEED(me()) < 2) {
            if (!gunAwayAt) gunAwayAt = t + 8000;
            else if (t >= gunAwayAt) {
                gunAwayAt = 0; sawGun = false;
                g::SET_PLAYER_WANTED_LEVEL(g::PLAYER_ID(), 1, false); g::SET_PLAYER_WANTED_LEVEL_NOW(g::PLAYER_ID(), false);
                toast("The gun is away. They ease off.");
            }
        } else gunAwayAt = 0;
    }
    if (graceUntil && cop == 0) cop = copWithin(35);
    for (int i = static_cast<int>(dogs.things.size()) - 1; i >= 0; --i)
        if (const int d = dogs.things[i]; !alive(d) || distanceTo(d) > 150) dogs.drop(d);
    if (hounds && stars >= 3 && !car && dogs.things.empty() && t >= dogNext) {
        dogNext = t + 60000;
        const int was = gen;
        for (int i = 0; i < 2; ++i) {
            const int d = spawn(dogs, "a_c_shepherd", g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), i * 4.0f - 2, -35, 0), 28); if (was != gen) return;
            if (d) g::TASK_COMBAT_PED(d, me(), 0, 16);
        }
        if (!dogs.things.empty()) chief("Let the dogs out. They like this part.");
    }
    airTick();
}

static void tick() {
    if (cuffUntil) return cuffed();
    const auto t = playMs();
    const bool busy = had || ticket || searchUntil || !block_.things.empty();
    if (!busy && t < slowAt) return;
    const int car = myCar();
    if (t >= slowAt) {
        slowAt = t + 250;
        const int was = gen;
        look(car); if (was != gen) return;
    }
    if (graceUntil) return grace(car);
    const float speed = car && (ticket || traffic) ? g::GET_ENTITY_SPEED(car) : 0;
    ticketTick(car, speed);
    if (stars || !block_.things.empty()) blockTick(car);
    if (strip && car && !spiked && flat(myPlace(), stripAt) < 4) {
        spiked = true;
        for (int wheel : {0, 1, 4, 5}) g::SET_VEHICLE_TYRE_BURST(car, wheel, false, 1000.0f);
        toast("Your tires hit the spikes.");
    }
    if (hidden > 0) hudBar("Hidden", hidden, hidden >= 0.6f ? PINK : WHITE);
    if (searchUntil) searchTick(car);
    if (surrender && (stars == 1 || stars == 2) && cop && !ours(cop) && !car && !handsBusy() && g::GET_ENTITY_SPEED(me()) < 2) offers();
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Police tactics";
        remember("ModPoliceGiveUp", &surrender, true);
        remember("ModPoliceGuns", &keepGuns, true);
        remember("ModPoliceRide", &rides, true);
        remember("ModPoliceSearch", &search, true);
        remember("ModPoliceHide", &hide, true);
        remember("ModPoliceRadio", &radio, true);
        remember("ModPoliceTraffic", &traffic, true);
        remember("ModPoliceHeli", &heli, true);
        remember("ModPoliceBlocks", &roadblocks);
        remember("ModPoliceSpikes", &spikes);
        remember("ModPoliceDogs", &hounds);
        rememberNumber("ModPoliceBribe", &bribe, 3);
        p.items = {
            toggle("Give up", "Officers warn you first at 1 or 2 stars.", &surrender, [] { if (!surrender) endGrace(); }),
            toggle("Station ride", "An arrest ends with a drive to the station.", &rides),
            toggle("Keep your guns", "You get your guns back after an arrest.", &keepGuns),
            choice("Bribe offer", "More money works more often.", &bribe, {BRIBES[0].label, BRIBES[1].label, BRIBES[2].label}, [] {}),
            toggle("Traffic stops", "Officers who see you speeding pull you over.", &traffic, [] { if (!traffic) endStop(); }),
            toggle("Roadblocks", "At 3 stars, cars block the road ahead.", &roadblocks, [] { if (!roadblocks) endBlock(); }),
            toggle("Spike strips", "At 4 stars, roadblocks lay spikes.", &spikes),
            toggle("Search parties", "Officers comb the area, with torches at night.", &search, [] { if (!search) endSearch(); }),
            toggle("Hiding", "Hide in crowds or a parked car with engine off.", &hide, [] { if (!hide) hidden = 0; }),
            toggle("Night helicopter", "At 3 stars after dark, a searchlight finds you.", &heli, [] { if (!heli) air.clear(); }),
            toggle("Police dogs", "At 3 stars on foot, dogs come after you.", &hounds, [] { if (!hounds) dogs.clear(); }),
            toggle("Police radio", "Hear the police chief talk about you.", &radio)};
    }
    return p;
}
}
const Mod policeMod = {"Police tactics", "Surrender, bribes, roadblocks and search parties.", In::Six, page, tick, stop};
