// House break-ins: Sneak in, grab what you can, get out.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {                                    // several of these files use the same names
enum { IDLE, GOING, SCOUT, DOOR, PICK, INSIDE, CRACK, CARRY, SELL };
// Story mode houses can't be entered, so everything happens in the yard.
static constexpr struct { const char *name; float x, y, z; } HOUSES[] = {
    {"Vinewood Hills back door", -174.3f, 502.6f, 137.4f}, {"Vinewood Hills pool house", 346.4f, 440.9f, 147.7f}, {"Vinewood Hills garage", -686.1f, 596.2f, 143.6f},
    {"Mirror Park porch", 1006.4f, -562, 59.2f}, {"Mirror Park shed", 1207.5f, -620.3f, 66.4f}, {"Mirror Park back door", 886.5f, -608.2f, 58.4f},
    {"Vespucci porch", -1150.6f, -1520, 4.4f}, {"Vespucci back door", -1048, -1580, 5}, {"Vespucci garage", -969, -1431, 7.8f},
    {"Sandy Shores shed", 1973, 3815, 33.4f}, {"Sandy Shores porch", 1861, 3855, 36.3f}, {"Sandy Shores back door", 1661, 3775, 34.9f},
    {"Paleto Bay garage", -213, 6396, 33.1f}, {"Paleto Bay back door", -374, 6189, 31.5f}};
static constexpr int COUNT = 14;
static constexpr struct { const char *room, *item; int value, weight; } LOOT[] = {
    {"Living room", "the TV", 2200, 3}, {"Bedroom", "the jewels", 4500, 1}, {"Kitchen", "the cash jar", 1500, 0},
    {"Den", "the game console", 1200, 1}, {"Hallway", "the painting", 6000, 2}, {"Study", "the safe", 12000, 4}};
static constexpr float SPOTS[3][2] = {{7, 2}, {-6, 5}, {1, -8}};       // wanted places, the last one is the way in
enum { PICKS = 1, GLOVES = 2, SHOES = 4, BAG = 8 };
static constexpr float FENCES[][2] = {{716.8f, -962}, {1698, 3780}};
static constexpr const char *RANKS[] = {"Lookout", "Sneak", "Burglar", "Cat burglar", "Master thief"};

static Stuff stuff, map;
static Dial dial;
static bool show, mapped, dim;
static int state = IDLE, house, found, room, loot, weight, trouble, gen;
static float noise, progress, speedUsed; static bool fast, searching, lookout, planned, comingHome;
static unsigned long long emptyUntil[COUNT], homeAt, lastAt, mapAt, stuckAt, coolAt, buyerAt, checkAt;
static Stuff buyer; static bool buyerTold, byBuyer; static int heat, stash, tools, owner; static Vec3 spots[3];

static int saved(const char *key) { return std::atoi(settingRead(key).c_str()); }
static int rank() { return std::clamp(saved("ModBurgleTotal") / 40000, 0, 4); }
static float flat(Vec3 a, float x, float y) { return std::hypot(a.x - x, a.y - y); }
static bool night() { const int h = g::GET_CLOCK_HOURS(); return h >= 20 || h < 6; }
static bool has(int tool) { return tools & tool; }
static int room4() { return has(BAG) ? 11 : 7; }        // how much weight the bag takes
static void warm(int by) { heat = std::min(heat + (has(GLOVES) ? by / 2 : by), 100); settingWrite("ModBurgleHeat", std::to_string(heat)); }
static const float *fence() {
    const Vec3 mine = myPlace();
    return FENCES[flat(mine, FENCES[0][0], FENCES[0][1]) < flat(mine, FENCES[1][0], FENCES[1][1]) ? 0 : 1];
}
// A walkable place near the wanted offset. The house itself is the answer when the map gives none.
static Vec3 spotAt(int i) {
    const auto &h = HOUSES[house];
    const float x = h.x + SPOTS[i][0], y = h.y + SPOTS[i][1];
    if (Vec3 safe; g::GET_SAFE_COORD_FOR_PED(x, y, h.z, false, &safe, 0) && flat(safe, x, y) < 6 && std::abs(safe.z - h.z) < 5) return safe;
    if (float z = 0; g::GET_GROUND_Z_FOR_3D_COORD(x, y, h.z + 3, &z, false, false) && std::abs(z - h.z) < 5) return vec(x, y, z);
    return vec(h.x, h.y, h.z);
}
// Someone from your own group close by keeps watch.
static bool partnerNear() {
    static int all[256];                       // the shorter lists leave your partner out
    for (int i = 0, n = worldGetAllPeds(all, 256); i < n; ++i)
        if (all[i] != me() && g::DOES_ENTITY_EXIST(all[i]) && distanceTo(all[i]) < 25 && alive(all[i]) && g::IS_PED_IN_GROUP(all[i])) return true;
    return false;
}

static void look(bool inside) {
    if (inside == dim) return;               // only undo what we did, the camera uses posed too
    dim = posed = inside;
    if (inside) { g::SET_TIMECYCLE_MODIFIER("hud_def_blur"); g::SET_TIMECYCLE_MODIFIER_STRENGTH(0.8f); }
    else { g::CLEAR_TIMECYCLE_MODIFIER(); setFilter(); }
}
static void stop() {
    ++gen;
    look(false);
    if (speedUsed != 0) { g::SET_PED_MOVE_RATE_OVERRIDE(me(), 1); speedUsed = 0; }
    if (state != IDLE) { state = IDLE; activityEnd(); }
    stuff.clear(); map.clear(); buyer.clear(); mapped = false; loot = weight = owner = 0;
}
static void quit(const char *why) { toast(why); stop(); }

static void start(int h) {
    if (!activityStart("House break-ins", stop)) return;
    buyer.clear(); house = h; state = GOING; loot = weight = found = room = owner = 0; noise = progress = 0; searching = lookout = planned = comingHome = false;
    stuff.blip(vec(HOUSES[h].x, HOUSES[h].y, HOUSES[h].z), 1, 8, HOUSES[h].name, true);
    toast(std::string("Head to the ") + HOUSES[h].name + ".");
}
static int nearest() {
    const Vec3 mine = myPlace(); int best = -1; float far = 1e9f;
    for (int i = 0; i < COUNT; ++i) if (playMs() >= emptyUntil[i])
        if (const float d = flat(mine, HOUSES[i].x, HOUSES[i].y); d < far) { far = d; best = i; }
    return best;
}
// Spawns someone near the house. Loading lets frames run, so the job may be over by then.
static int visitor(const char *model, int type) {
    const int was = gen;
    Vec3 at = vec(HOUSES[house].x + 10, HOUSES[house].y + 8, HOUSES[house].z);
    if (Vec3 safe; g::GET_SAFE_COORD_FOR_PED(at.x, at.y, at.z, true, &safe, 0)) at = safe;
    const int ped = stuff.ped(model, at, 0, type);
    if (was != gen) { stuff.drop(ped); return 0; }
    return ped;
}
static void comeIn() {
    state = INSIDE; room = 0; searching = false; look(true); noise = std::min(noise, 0.6f);
    homeAt = playMs() + (trouble == 2 ? 60000 : night() ? 110000 : 85000);
    lookout = partnerNear();
}
static void getOut() {
    look(false);
    emptyUntil[house] = playMs() + 48 * 60000ull;
    stuff.clear(); owner = 0;
    if (trouble == 3 && !lookout) { crime(1, true); toast("A neighbor filmed you."); }
    if (!loot) return quit("You left with nothing.");
    if (heat >= 60 && !lookout) { crime(1, true); toast("A detective was watching the street."); }
    warm(20);
    state = CARRY; toast("Get the loot to a car.");
}
static void caught(const char *why) {
    toast(why); look(false); crime(2, true); warm(35);
    emptyUntil[house] = playMs() + 48 * 60000ull;
    if (!loot) return stop();
    state = CARRY;
    if (!g::DOES_ENTITY_EXIST(owner)) { const int ped = visitor("a_m_m_bevhills_01", 26); if (state != CARRY) return; owner = ped; }
    if (owner) g::TASK_GO_TO_ENTITY(owner, me(), 20000, 2, 3, 0, 0);
}
// The owner drives up shortly before time runs out, so you can see it coming.
static void ownerDrives() {
    comingHome = true;
    Vec3 road; float heading = 0;
    const Vec3 at = vec(HOUSES[house].x, HOUSES[house].y, HOUSES[house].z);
    if (!roadNear(at, &road, &heading)) return toast("Headlights outside. Hurry up.");
    const int was = gen;
    const int car = stuff.car("asea", road, heading);
    if (was != gen) return stuff.drop(car);
    if (!car) return;
    const int driver = stuff.ped("a_m_m_bevhills_01", vec(road.x + 3, road.y, road.z), heading);
    if (was != gen) return stuff.drop(driver);
    if (driver) { g::SET_PED_INTO_VEHICLE(driver, car, -1); g::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(driver, car, at.x, at.y, at.z, 8, 786603, 4); owner = driver; }
    click("ERROR");
    toast(lookout ? "Your lookout says the owner is pulling up." : "A car is pulling up outside.");
}
static void arrive() {
    state = SCOUT; found = 0; trouble = dice(4);
    if (night() && trouble == 3) trouble = 0;                  // the neighbors sleep
    stuff.clear();
    for (int i = 0; i < 3; ++i) spots[i] = spotAt(i);
    stuckAt = playMs() + 20000;
    if (trouble == 1) { noise = 0.1f; if (const int dog = visitor("a_c_rottweiler", 28)) { g::TASK_GO_TO_ENTITY(dog, me(), 30000, 3, 2, 0, 0); toast("A dog is sniffing around. Walk, don't run."); } }
    else if (trouble == 3) { if (const int nosy = visitor("a_f_m_bevhills_01", 26)) { g::TASK_START_SCENARIO_IN_PLACE(nosy, "WORLD_HUMAN_MOBILE_FILM_SHOCKING", 0, true); toast("A neighbor is filming the street."); } }
    else toast("Watch the house first. Walk, don't run.");
}
static void learn() {
    static const char *DANGER[] = {"No dog and no alarm here.", "There is a dog about.", "You spot an alarm box on the wall.", "A neighbor keeps looking over."};
    stuckAt = playMs() + 20000;
    click("CHECKPOINT_NORMAL");
    if (found == 1) return toast(DANGER[trouble]);
    if (found == 2) return toast(night() ? "The owner is asleep upstairs. You have more time." : "Nobody is home, but they could be back soon.");
    state = DOOR; planned = true;
    toast("You know the layout. Now get in at the back.");
}
// Outside the house: running is heard, shots end it.
static bool heard(float dt) {
    if (myCar() || flat(myPlace(), HOUSES[house].x, HOUSES[house].y) > 20) return false;
    const bool loud = g::IS_PED_SPRINTING(me()) || g::IS_PED_RUNNING(me());
    noise = std::clamp(noise + dt * (loud ? has(SHOES) ? 0.04f : 0.12f : -0.03f), 0.0f, 1.0f);
    if (g::IS_PED_SHOOTING(me())) noise = 1;
    if (noise < 1) return false;
    emptyUntil[house] = playMs() + 10 * 60000ull;
    warm(10);
    quit("Every light came on. You backed off.");
    return true;
}

static void marker(int spot) {
    const Vec3 mine = myPlace();
    g::DRAW_MARKER(1, spots[spot].x, spots[spot].y, mine.z - 1, 0, 0, 0, 0, 0, 0, 1.5f, 1.5f, 0.6f, PINK.r, PINK.g, PINK.b, 140, false, false, 2, false, nullptr, nullptr, false);
}
static bool at(int spot) { return !myCar() && flat(myPlace(), spots[spot].x, spots[spot].y) < 2.5f; }
// Always a way on: a spot the map put somewhere silly moves to where you stand.
static void unstick(int spot) {
    if (playMs() < stuckAt || myCar() || flat(myPlace(), HOUSES[house].x, HOUSES[house].y) > 30) return;
    if (ask(Key::T, "Can't reach it, use this spot")) spots[spot] = myPlace();
}

static void inside(float dt) {
    block({21, 22, 24, 25, 30, 31, 140, 141, 142});
    const int left = static_cast<int>((static_cast<long long>(homeAt) - static_cast<long long>(playMs())) / 1000);
    if (left <= 0) return caught("The owner came home.");
    if (noise >= 1) return caught("The owner woke up.");
    if (!comingHome && left <= (lookout ? 30 : 20)) { const int was = gen; ownerDrives(); if (was != gen) return; }
    const auto &l = LOOT[room];
    const bool fits = weight + l.weight <= room4();
    hudLine(std::string(l.room) + ", " + l.item, PINK);
    hudLine("Owner home in " + clockOf(left), comingHome ? PINK : WHITE);
    hudLine("Loot " + money(loot), GREY);
    hudBar("Noise", noise, noise > 0.7f ? PINK : WHITE);
    hudBar("Bag", weight / static_cast<float>(room4()), GREY);
    if (ask(Key::G, "Leave the house")) return getOut();
    bool got = false;
    if (state == CRACK) got = dial.turn(dt, has(PICKS) ? 0.5f : 0.35f, 2, 0.5f, 0.5f);
    else if (searching) {
        fast = held(21);
        progress += dt / ((fast ? 2.0f : 5.0f) * (planned ? 0.7f : 1.0f));
        noise += dt * (fast ? has(SHOES) ? 0.07f : 0.12f : 0.015f);
        hudBar(fast ? "Rushing" : "Searching", progress);
        if (!fast) hudLine("Hold sprint to rush it", GREY);
        if (progress >= 1) { searching = false; if (room == 5) { state = CRACK; dial.start(); } else got = true; }
        if (!got) return;
    } else {
        if (!fits) hudLine("Too heavy for your bag", GREY);
        if (ask(Key::E, fits ? "Search the room" : "Move on")) { if (fits) { searching = true; progress = 0; return; } }
        else return;
    }
    if (got) { loot += l.value; weight += l.weight; click("CHECKPOINT_PERFECT"); toast(std::string("You took ") + l.item + ", worth " + money(l.value) + "."); }
    else if (state == CRACK) return;
    state = INSIDE;
    if (++room >= 6) getOut();
}

static float worth() {
    const int stars = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
    return (night() ? 1.3f : 1.0f) * std::max(0.4f, 1 - stars * 0.15f) * (1 - heat / 300.0f) * (1 + rank() * 0.05f);
}
static bool paid(int amount) {
    const int cash = static_cast<int>(amount * worth());
    if (!pay(cash)) { toast("You have no wallet for the money."); return false; }
    settingWrite("ModBurgleTotal", std::to_string(saved("ModBurgleTotal") + cash));
    if (cash > saved("ModBurgleBest")) settingWrite("ModBurgleBest", std::to_string(cash));
    click("CHECKPOINT_PERFECT");
    bigText("Loot sold", money(cash));
    return true;
}
static void keepStash(int value) { stash = value; settingWrite("ModBurgleStash", std::to_string(value)); }

static void sell(float speed) {
    const float *f = fence();
    if (flat(myPlace(), f[0], f[1]) > 25 || speed > 3) return hudLine("Stop at the fence", GREY);
    if (ask(Key::E, "Sell the loot now")) { paid(loot); stop(); }
    else if (ask(Key::R, "Wait for a better buyer")) {
        keepStash(stash + loot); buyerAt = playMs() + 180000; buyerTold = false;
        toast("The fence will find a buyer. Come back in a few minutes.");
        stop();
    }
}
// A better buyer for what you left behind: half as much again.
static void buyerTick() {
    const auto now = playMs();
    if (now < buyerAt || activityOn()) { byBuyer = false; return; }
    if (now >= checkAt) {
        checkAt = now + 500;
        const float *f = fence();
        byBuyer = buyerTold && flat(myPlace(), f[0], f[1]) < 25;
        if (buyerTold && buyer.blips.empty())
            for (const auto &spot : FENCES) buyer.blip(vec(spot[0], spot[1], myPlace().z), 500, 8, "Your buyer");
        if (!buyerTold && mayHappen(30)) { buyerTold = true; toast("Your buyer is ready. Take it up with any fence."); }
    }
    if (byBuyer && !(myCar() && g::GET_ENTITY_SPEED(myCar()) > 3) && ask(Key::E, "Sell to your buyer") && paid(stash * 3 / 2)) {
        keepStash(0); buyer.clear(); byBuyer = buyerTold = false;
    }
}

static void showHouses() {
    if (!show) { if (mapped) { map.clear(); mapped = false; } return; }
    if (mapped && playMs() < mapAt) return;
    mapAt = playMs() + 5000; mapped = true; map.clear();
    for (int i = 0; i < COUNT; ++i) if (playMs() >= emptyUntil[i]) map.blip(vec(HOUSES[i].x, HOUSES[i].y, HOUSES[i].z), 40, 8, HOUSES[i].name);
}

static void tick() {
    if (show || mapped) showHouses();
    if (heat && playMs() >= coolAt) { if (coolAt) warm(-1); coolAt = playMs() + (has(GLOVES) ? 20000 : 30000); }
    if (state == IDLE) { if (stash) buyerTick(); return; }
    const auto now = playMs();
    const float dt = std::min((now - lastAt) / 1000.0f, 0.1f);
    lastAt = now;
    if (state == INSIDE || state == CRACK) return inside(dt);
    const int car = myCar();
    if (state == PICK) {
        if (ask(Key::G, "Stop picking") || !at(2)) { state = DOOR; return; }
        if (dial.turn(dt, has(PICKS) ? 0.55f : 0.35f, has(PICKS) ? 1.0f : 1.5f, 0.5f, 0.5f)) comeIn();
        return;
    }
    if (state == GOING) {
        hudLine(std::string("Go to the ") + HOUSES[house].name, PINK);
        hudLine(night() ? "Night, a good time for it" : "Daylight, it pays better at night", GREY);
        if (ask(Key::G, "Quit the burglary")) return quit("You walked away from the job.");
        if (flat(myPlace(), HOUSES[house].x, HOUSES[house].y) < 30) arrive();
    } else if (state == SCOUT || state == DOOR) {
        if (flat(myPlace(), HOUSES[house].x, HOUSES[house].y) > 90) return quit("You walked away from the job.");
        if (heard(dt)) return;
        const int spot = state == SCOUT ? found : 2;
        hudLine(state == SCOUT ? "Watch the house, " + std::to_string(found) + " of 3 spots" : std::string("Get in at the pink spot"), PINK);
        hudBar("Noise", noise, noise > 0.7f ? PINK : WHITE);
        if (car) return hudLine("Get out of the car");
        marker(spot);
        if (state == SCOUT) {
            if (at(spot)) { ++found; return learn(); }
            unstick(spot);
            if (ask(Key::G, "Quit the burglary")) quit("You walked away from the job.");
            return;
        }
        if (!at(2)) return unstick(2);
        if (ask(Key::E, "Pick the lock")) { state = PICK; dial.start(); }
        else if (ask(Key::R, "Kick the door in")) {
            noise = std::min(noise + 0.35f, 0.6f); click("ERROR");
            if (trouble == 2) { crime(2, true); toast("The alarm is ringing."); } else toast("You're in, but that was loud.");
            comeIn();
        }
    } else if (state == CARRY) {
        const float rate = std::max(0.6f, 1 - weight * 0.04f);
        if (!car) { g::SET_PED_MOVE_RATE_OVERRIDE(me(), rate); speedUsed = rate; hudLine("Carry the loot to a car", PINK); hudBar("Weight", weight / 11.0f, WHITE); }
        else {
            state = SELL;
            const float *f = fence();
            stuff.blip(vec(f[0], f[1], myPlace().z), 500, 8, "Fence", true);
            g::SET_PED_MOVE_RATE_OVERRIDE(me(), 1); speedUsed = 0;
        }
        if (ask(Key::G, "Dump the loot")) quit("You dumped the loot.");
    } else if (state == SELL) {
        hudLine("Sell the loot to the fence", PINK);
        hudLine("Loot " + money(loot) + ", better price at night", GREY);
        if (ask(Key::G, "Dump the loot")) return quit("You dumped the loot.");
        sell(g::GET_ENTITY_SPEED(car ? car : me()));
    }
}

static Item gear(const char *label, const char *hint, int tool, int price) {
    return action(label, hint, [=] {
        if (has(tool)) return toast("You already own it.");
        if (cashNow() < price || !pay(-price)) return toast("You can't afford it.");
        tools |= tool; settingWrite("ModBurgleTools", std::to_string(tools));
        click("CHECKPOINT_NORMAL"); toast("Bought for " + money(price) + ".");
    });
}
static Page &toolPage() {
    static Page p;
    if (p.items.empty()) {
        p.title = "House break-ins / Tools";
        p.items = {
            gear("Lock pick set", "$2,500. Locks and safes open much easier.", PICKS, 2500),
            gear("Quiet shoes", "$1,500. Running and rushing make less noise.", SHOES, 1500),
            gear("Big bag", "$4,000. Room for the heavy things too.", BAG, 4000),
            gear("Soft gloves", "$1,000. The detective learns less and forgets sooner.", GLOVES, 1000)};
    }
    return p;
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "House break-ins";
        remember("ModBurgleShow", &show);
        heat = std::clamp(saved("ModBurgleHeat"), 0, 100); stash = std::clamp(saved("ModBurgleStash"), 0, 200000); tools = saved("ModBurgleTools") & 15;
        p.items = {
            action("Find me a house", "Get a route to the nearest house worth robbing.", [] {
                if (!needSix()) return;
                const int h = nearest();
                if (h < 0) return toast("Every house is empty for now.");
                start(h);
            }),
            action("Pick a house", "Get a route to a random house further out.", [] {
                if (!needSix()) return;
                for (int n = 0, h = dice(COUNT); n < COUNT; ++n, h = (h + 1) % COUNT) if (playMs() >= emptyUntil[h]) return start(h);
                toast("Every house is empty for now.");
            }),
            toggle("Show houses", "Put every house with loot on the map.", &show),
            action("Quit the burglary", "Drop the job and any loot you carry.", [] {
                if (state == IDLE) return toast("No burglary is running.");
                quit("You walked away from the job.");
            }),
            link("Burglar tools", "Buy gear that makes the next job easier.", &toolPage()),
            action("Your record", "Rank, money made and your best haul.", [] {
                toast(std::string(RANKS[rank()]) + ". Sold " + money(saved("ModBurgleTotal")) + ", best " + money(saved("ModBurgleBest")) + ".");
            }),
            action("Detective", "How close the police are to knowing it's you.", [] {
                toast(heat >= 60 ? "A detective is close. Lie low for a while." : heat >= 25 ? "A detective is asking around." : "Nobody is looking for you.");
            }),
            action("How it works", "Watch, get in, search, get out and sell.", [] { toast("Watch three spots, get in, fill the bag, then drive it to a fence."); })};
    }
    return p;
}
}
const Mod burgleMod = {"House break-ins", "Sneak in, grab what you can, get out.", In::Six, page, tick, stop};
