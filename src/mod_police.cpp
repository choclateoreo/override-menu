// Police tactics: Surrender, bribes, roadblocks and search parties.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>

namespace {                                    // several of these files use the same names
static constexpr struct { const char *label; int price, chance; } BRIBES[] = {{"$200", 200, 3}, {"$1,000", 1000, 6}, {"$3,000", 3000, 9}};
static Stuff block_, dogs, party;              // at most 3 officers, 2 dogs and 3 searchers
static bool surrender = true, keepGuns = true, search = true, radio = true, traffic, roadblocks, spikes, hounds;
static int bribe = 1, stars, had, gen, cop, ticket, strip, wasCar, searchStars;
static bool talked, changed, spiked;
static unsigned wasClothes;
static Vec3 lastSeen, blockAt, stripAt, ticketAt;
static unsigned long long slowAt, cuffUntil, ticketUntil, ticketNext, blockNext, searchFrom, searchUntil, radioNext, dogNext, blipNext;

static float flat(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
static bool isCop(int ped) { const int type = g::GET_PED_TYPE(ped); return type == 6 || type == 27 || type == 29; }
static bool ours(int ped) { for (const Stuff *s : {&block_, &party, &dogs}) if (std::find(s->things.begin(), s->things.end(), ped) != s->things.end()) return true; return false; }
static int copWithin(float reach) {
    for (int ped : closestPeds(reach)) if (isCop(ped) && alive(ped) && g::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(ped, me(), 17)) return ped;
    return 0;
}
static unsigned clothes() {
    unsigned h = 17;
    for (int part : {3, 4, 6, 8, 11}) h = h * 31 + g::GET_PED_DRAWABLE_VARIATION(me(), part) * 64 + g::GET_PED_TEXTURE_VARIATION(me(), part);
    return h;
}
static void uncuff() {
    if (!cuffUntil) return;
    cuffUntil = 0; posed = false; g::CLEAR_PED_TASKS(me()); g::SET_POLICE_IGNORE_PLAYER(g::PLAYER_ID(), false);
}
static void endBlock() { block_.clear(); strip = 0; spiked = false; }
static void endSearch() { party.clear(); searchUntil = 0; }
static void stop() {
    ++gen;
    uncuff(); endBlock(); endSearch(); dogs.clear();
    ticket = had = stars = cop = 0; talked = false;
}

// A new officer or dog. 0 when the police were stopped while the model loaded.
static int spawn(Stuff &s, const char *model, Vec3 at, int type) {
    const int was = gen;
    const int ped = s.ped(model, at, 0, type);
    if (was != gen) { s.drop(ped); return 0; }
    if (ped && type == 6) g::GIVE_WEAPON_TO_PED(ped, joaat("weapon_pistol"), 200, false, true);
    return ped;
}
static void letOff(const char *why) { sixCalm(); had = stars = cop = 0; endBlock(); endSearch(); dogs.clear(); toast(why); }

static void giveUp() {
    const int was = gen;
    const bool anim = loadAnim("mp_arresting");
    if (was != gen) return;
    cuffUntil = playMs() + 4000; posed = true; ticket = 0;
    g::SET_POLICE_IGNORE_PLAYER(g::PLAYER_ID(), true);       // they stop shooting while you give up
    g::TASK_HANDS_UP(me(), 2000, cop, -1, false);
    if (anim) cop = -1;                        // cuffs go on once the hands have been up
}
static void cuffed() {
    const auto t = playMs();
    hudLine("You're under arrest.", PINK);
    block({21, 22, 23, 24, 25, 30, 31});                     // no walking off in cuffs
    if (cop < 0 && t + 2000 >= cuffUntil) { cop = 0; play(me(), "mp_arresting", "idle", 49, 2000); }
    if (t < cuffUntil) return;
    const int fine = std::min(500 * std::max(had, 1), std::max(cashNow(), 0));
    pay(-fine);
    uncuff();
    if (!keepGuns) g::REMOVE_ALL_PED_WEAPONS(me(), true);
    letOff(("You paid a " + money(fine) + " fine.").c_str());
}
static void offers() {
    if (ask(Key::E, "Give up")) return giveUp();
    if (stars != 1 || talked) return;
    if (ask(Key::R, "Talk your way out")) {
        talked = true;
        if (dice(10) < 3) return letOff("The officer lets it go.");
        toast("The officer isn't buying it.");
    } else if (ask(Key::T, "Offer a bribe")) {
        const auto &b = BRIBES[bribe];
        if (cashNow() < b.price) return toast("You can't afford it.");
        talked = true; pay(-b.price);
        if (dice(10) < b.chance) return letOff("The officer takes the money and walks.");
        crime(2, true); toast("The officer keeps the money and calls it in.");
    }
}

static void ticketTick(int car, float speed) {
    const auto t = playMs();
    if (!ticket) {
        if (!traffic || !car || stars || t < ticketNext || speed < 5) return;
        const int against = g::GET_TIME_SINCE_PLAYER_DROVE_AGAINST_TRAFFIC(g::PLAYER_ID());
        if (speed < 36 && (against < 0 || against > 500)) return;      // 36 is about 80 mph
        ticketNext = t + 1000;
        if (!copWithin(45)) return;
        ticket = 1; ticketUntil = t + 20000; ticketAt = myPlace();
        toast(speed < 36 ? "Wrong side of the road. Pull over." : "Too fast. Pull over.");
        return;
    }
    ticketNext = t + 60000;
    if (stars) { ticket = 0; return; }
    if (ticket == 1 && speed < 1) { ticket = 2; ticketAt = myPlace(); ticketUntil = t + 20000; }
    hudLine(ticket == 1 ? "Pull over" : "Traffic ticket, $250", PINK);
    bool ran = flat(myPlace(), ticketAt) > (ticket == 1 ? 300 : 30) || t > ticketUntil;
    if (ticket == 2 && !ran) {
        if (ask(Key::E, "Pay the ticket")) {
            if (cashNow() < 250) return toast("You can't afford it.");
            pay(-std::min(250, cashNow())); ticket = 0; return toast("Ticket paid. Drive safe.");
        }
        ran = ask(Key::R, "Refuse it");
    }
    if (ran) { ticket = 0; crime(1, true); toast("You ran from a traffic stop."); }
}

static void roadblock(int car) {
    const Vec3 mine = myPlace(), ahead = g::GET_ENTITY_FORWARD_VECTOR(car);
    Vec3 road; float heading = 0;
    if (!roadNear(vec(mine.x + ahead.x * 160, mine.y + ahead.y * 160, mine.z), &road, &heading)) return;
    if (flat(mine, road) < 90 || (road.x - mine.x) * ahead.x + (road.y - mine.y) * ahead.y < 0) return;
    const float turn = heading * 0.01745f, ax = std::cos(turn), ay = std::sin(turn);        // across the road
    const int was = gen;
    blockAt = road;
    for (float side : {-3.0f, 3.0f}) {
        const int c = block_.car("police", vec(road.x + ax * side, road.y + ay * side, road.z), heading + 90);
        if (was != gen) return block_.drop(c);
        if (c) g::SET_VEHICLE_SIREN(c, true);
    }
    for (int i = -1; i <= 1; ++i)
        if (const int p = spawn(block_, "s_m_y_cop_01", vec(road.x + ax * i * 3 + ahead.x * 3, road.y + ay * i * 3 + ahead.y * 3, road.z), 6)) g::TASK_COMBAT_PED(p, me(), 0, 16);
        else if (was != gen) return;
    if (spikes && stars >= 4) {
        stripAt = vec(road.x - ahead.x * 14, road.y - ahead.y * 14, road.z);
        const int s = block_.prop("p_ld_stinger_s", stripAt, false);
        if (was != gen) return block_.drop(s);
        if ((strip = s) != 0) { g::SET_ENTITY_HEADING(s, heading + 90); g::PLACE_OBJECT_ON_GROUND_PROPERLY(s); g::FREEZE_ENTITY_POSITION(s, true); }
    }
    toast(strip ? "Roadblock ahead, with spikes." : "Roadblock ahead.");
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

static void searchTick(int car) {
    const auto t = playMs();
    if (t >= searchUntil) { endSearch(); return toast("The search party gave up."); }
    const float left = static_cast<float>(searchUntil - t) / (searchUntil - searchFrom), reach = 20 + 100 * left;
    if (t >= blipNext) {
        blipNext = t + 5000;
        while (!party.blips.empty()) { const int b = party.blips.back(); party.unblip(b); }
        if (const int b = g::ADD_BLIP_FOR_RADIUS(lastSeen.x, lastSeen.y, lastSeen.z, reach)) { g::SET_BLIP_COLOUR(b, 8); g::SET_BLIP_ALPHA(b, 90); party.blips.push_back(b); }
    }
    hudBar("Last seen", left);
    const bool now = wasCar ? car != wasCar : clothes() != wasClothes;
    if (now && !changed) toast("You look different. They can't pick you out.");
    changed = now;
    if (changed || flat(myPlace(), lastSeen) > reach) return;
    for (int ped : party.things)
        if (alive(ped) && distanceTo(ped) < 15 && g::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(ped, me(), 17)) {
            endSearch(); crime(searchStars, true); return toast("The search party found you.");
        }
}
static void startSearch() {
    if (!search || had < 2 || activityOn() || nowMs() - calmedAt < 1000) return;
    const int was = gen;
    searchStars = std::min(had, 3); searchFrom = playMs(); searchUntil = searchFrom + 60000; blipNext = 0; changed = false;
    toast("Search party out. Change your clothes or car.");
    for (int i = 0; i < 3; ++i) {
        const float turn = i * 2.1f;
        const int p = spawn(party, "s_m_y_cop_01", vec(lastSeen.x + std::sin(turn) * 25, lastSeen.y + std::cos(turn) * 25, lastSeen.z), 6);
        if (was != gen) return;
        if (p) g::TASK_WANDER_IN_AREA(p, lastSeen.x, lastSeen.y, lastSeen.z, 40, 3, 2);
    }
}

// Four times a second: what the police know.
static void look(int car) {
    const auto t = playMs();
    stars = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
    cop = 0;
    if (!stars) {
        talked = false; dogs.clear();
        if (had) { startSearch(); had = 0; }
        return;
    }
    if (searchUntil) endSearch();
    const bool fresh = !had;
    cop = copWithin(12);
    if (fresh || cop || copWithin(60)) { lastSeen = myPlace(); wasCar = car; wasClothes = clothes(); }
    had = stars;
    if (radio && (fresh || t >= radioNext)) {
        radioNext = t + 45000;
        toast(wasCar && wasCar == car ? std::string("Radio: they're looking for a ") + colour(car) + " car." : std::string("Radio: they're looking for you on foot."));
    }
    for (int i = static_cast<int>(dogs.things.size()) - 1; i >= 0; --i)
        if (const int d = dogs.things[i]; !alive(d) || distanceTo(d) > 150) dogs.drop(d);
    if (hounds && stars >= 3 && !car && dogs.things.empty() && t >= dogNext) {
        dogNext = t + 60000;
        const int was = gen;
        for (int i = 0; i < 2; ++i) {
            const int d = spawn(dogs, "a_c_shepherd", g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), i * 4.0f - 2, -35, 0), 28);
            if (was != gen) return;
            if (d) g::TASK_COMBAT_PED(d, me(), 0, 16);
        }
        if (!dogs.things.empty()) toast("Police dogs are on your trail.");
    }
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
        look(car);
        if (was != gen) return;
    }
    const float speed = car && (ticket || traffic) ? g::GET_ENTITY_SPEED(car) : 0;
    ticketTick(car, speed);
    if (stars || !block_.things.empty()) blockTick(car);
    if (strip && car && !spiked && flat(myPlace(), stripAt) < 4) {
        spiked = true;
        for (int wheel : {0, 1, 4, 5}) g::SET_VEHICLE_TYRE_BURST(car, wheel, false, 1000.0f);
        toast("Your tires hit the spikes.");
    }
    if (searchUntil) searchTick(car);
    if (surrender && (stars == 1 || stars == 2) && cop && !ours(cop) && !car && !handsBusy() && g::GET_ENTITY_SPEED(me()) < 2) offers();
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Police tactics";
        remember("ModPoliceGiveUp", &surrender, true);
        remember("ModPoliceGuns", &keepGuns, true);
        remember("ModPoliceSearch", &search, true);
        remember("ModPoliceRadio", &radio, true);
        remember("ModPoliceTraffic", &traffic);
        remember("ModPoliceBlocks", &roadblocks);
        remember("ModPoliceSpikes", &spikes);
        remember("ModPoliceDogs", &hounds);
        rememberNumber("ModPoliceBribe", &bribe, 3);
        p.items = {
            toggle("Give up", "At 1 or 2 stars, surrender to a close officer.", &surrender),
            toggle("Keep your guns", "You get your guns back after an arrest.", &keepGuns),
            choice("Bribe offer", "More money works more often.", &bribe, {BRIBES[0].label, BRIBES[1].label, BRIBES[2].label}, [] {}),
            toggle("Traffic stops", "Officers who see you speeding pull you over.", &traffic),
            toggle("Roadblocks", "At 3 stars, cars block the road ahead.", &roadblocks, [] { if (!roadblocks) endBlock(); }),
            toggle("Spike strips", "At 4 stars, roadblocks lay spikes.", &spikes),
            toggle("Search parties", "Officers comb the place you were last seen.", &search, [] { if (!search) endSearch(); }),
            toggle("Police dogs", "At 3 stars on foot, dogs come after you.", &hounds, [] { if (!hounds) dogs.clear(); }),
            toggle("Police radio", "Hear what the police know about you.", &radio)};
    }
    return p;
}
}
const Mod policeMod = {"Police tactics", "Surrender, bribes, roadblocks and search parties.", In::Six, page, tick, stop};
