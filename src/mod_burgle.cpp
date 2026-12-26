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
static constexpr float SPOTS[3][2] = {{7, 2}, {-6, 5}, {1, -8}};       // the last one is the way in
static constexpr float FENCES[][2] = {{716.8f, -962}, {1698, 3780}};
static constexpr const char *RANKS[] = {"Lookout", "Sneak", "Burglar", "Cat burglar", "Master thief"};

static Stuff stuff, map;
static Dial dial;
static bool show, mapped, dim;
static int state = IDLE, house, found, room, loot, weight, trouble, gen;
static float noise, progress, speedUsed; static bool fast, searching;
static unsigned long long emptyUntil[COUNT], homeAt, lastAt, mapAt;

static int saved(const char *key) { return std::atoi(settingRead(key).c_str()); }
static int rank() { return std::min(saved("ModBurgleTotal") / 40000, 4); }
static float flat(Vec3 a, float x, float y) { return std::hypot(a.x - x, a.y - y); }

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
    stuff.clear(); map.clear(); mapped = false; loot = weight = 0;
}
static void quit(const char *why) { toast(why); stop(); }

static void start(int h) {
    if (!activityStart("House break-ins", stop)) return;
    house = h; state = GOING; loot = weight = found = room = 0; noise = progress = 0; searching = false;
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
    state = INSIDE; room = 0; searching = false; look(true);
    homeAt = playMs() + (trouble == 2 ? 70000 : 100000);
}
static void getOut() {
    look(false);
    emptyUntil[house] = playMs() + 48 * 60000ull;
    stuff.clear();
    if (trouble == 3) { crime(1, true); toast("A neighbor filmed you."); }
    if (!loot) return quit("You left with nothing.");
    state = CARRY; toast("Get the loot to a car.");
}
static void caught(const char *why) {
    toast(why); look(false); crime(2, true);
    emptyUntil[house] = playMs() + 48 * 60000ull;
    if (loot) state = CARRY; else stop();
    if (state == CARRY) if (const int owner = visitor("a_m_m_bevhills_01", 26)) g::TASK_GO_TO_ENTITY(owner, me(), 20000, 2, 3, 0, 0);
}
static void arrive() {
    state = SCOUT; found = 0; trouble = dice(4);
    stuff.clear();
    if (trouble == 1) { noise = 0.1f; if (const int dog = visitor("a_c_rottweiler", 28)) { g::TASK_GO_TO_ENTITY(dog, me(), 30000, 3, 2, 0, 0); toast("A dog is sniffing around. Keep it quiet."); } }
    else if (trouble == 3) { if (const int nosy = visitor("a_f_m_bevhills_01", 26)) { g::TASK_START_SCENARIO_IN_PLACE(nosy, "WORLD_HUMAN_MOBILE_FILM_SHOCKING", 0, true); toast("A neighbor is filming the street."); } }
    else toast(trouble == 2 ? "This house has an alarm. Be quick." : "Look around the house first.");
}

static void marker(int spot) {
    const Vec3 mine = myPlace();
    g::DRAW_MARKER(1, HOUSES[house].x + SPOTS[spot][0], HOUSES[house].y + SPOTS[spot][1], mine.z - 1, 0, 0, 0, 0, 0, 0, 1.5f, 1.5f, 0.6f, PINK.r, PINK.g, PINK.b, 140, false, false, 2, false, nullptr, nullptr, false);
}
static bool at(int spot) { return !myCar() && flat(myPlace(), HOUSES[house].x + SPOTS[spot][0], HOUSES[house].y + SPOTS[spot][1]) < 2; }

static void inside(float dt) {
    block({21, 22, 24, 25, 30, 31, 140, 141, 142});
    const int left = static_cast<int>((static_cast<long long>(homeAt) - static_cast<long long>(playMs())) / 1000);
    if (left <= 0) return caught("The owner came home.");
    if (noise >= 1) return caught("The owner woke up.");
    const auto &l = LOOT[room];
    hudLine(std::string(l.room) + ", " + l.item, PINK);
    hudLine("Owner home in " + clockOf(left));
    hudLine("Loot " + money(loot), GREY);
    hudBar("Noise", noise, noise > 0.7f ? PINK : WHITE);
    if (ask(Key::G, "Leave the house")) return getOut();
    bool got = false;
    if (state == CRACK) got = dial.turn(dt, 0.35f, 2, 0.5f, 0.5f);
    else if (searching) {
        progress += dt / (fast ? 2.0f : 5.0f);
        noise += dt * (fast ? 0.1f : 0.015f);
        hudBar("Searching", progress);
        if (progress >= 1) { searching = false; if (room == 5) { state = CRACK; dial.start(); } else got = true; }
    } else {
        if (ask(Key::E, "Search quietly")) { searching = true; fast = false; progress = 0; }
        if (ask(Key::R, "Search fast")) { searching = true; fast = true; progress = 0; }
        if (!ask(Key::T, "Skip this room")) return;
    }
    if (got) { loot += l.value; weight += l.weight; toast(std::string("You took ") + l.item + "."); }
    else if (searching || state == CRACK) { if (state != CRACK || !ask(Key::T, "Leave the safe")) return; }
    state = INSIDE;
    if (++room >= 6) getOut();
}

static void sell(float speed) {
    const bool first = flat(myPlace(), FENCES[0][0], FENCES[0][1]) < flat(myPlace(), FENCES[1][0], FENCES[1][1]);
    const auto &f = FENCES[first ? 0 : 1];
    if (flat(myPlace(), f[0], f[1]) > 12 || speed > 3) return;
    if (!ask(Key::E, "Sell the loot")) return;
    const int hour = g::GET_CLOCK_HOURS(), stars = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
    const float price = (hour >= 20 || hour < 6 ? 1.3f : 1.0f) * std::max(0.4f, 1 - stars * 0.15f) * (1 + rank() * 0.05f);
    const int cash = static_cast<int>(loot * price);
    if (!pay(cash)) return quit("You have no wallet for the money.");
    settingWrite("ModBurgleTotal", std::to_string(saved("ModBurgleTotal") + cash));
    if (cash > saved("ModBurgleBest")) settingWrite("ModBurgleBest", std::to_string(cash));
    bigText("Loot sold", money(cash));
    stop();
}

static void showHouses() {
    if (!show) { if (mapped) { map.clear(); mapped = false; } return; }
    if (mapped && playMs() < mapAt) return;
    mapAt = playMs() + 5000; mapped = true; map.clear();
    for (int i = 0; i < COUNT; ++i) if (playMs() >= emptyUntil[i]) map.blip(vec(HOUSES[i].x, HOUSES[i].y, HOUSES[i].z), 40, 8, HOUSES[i].name);
}

static void tick() {
    if (show || mapped) showHouses();
    if (state == IDLE) return;
    const auto now = playMs();
    const float dt = std::min((now - lastAt) / 1000.0f, 0.1f);
    lastAt = now;
    if (state == INSIDE || state == CRACK) return inside(dt);
    const int car = myCar();
    const float speed = g::GET_ENTITY_SPEED(car ? car : me());
    if (state == PICK) {
        if (ask(Key::G, "Stop picking") || !at(2)) { state = DOOR; return; }
        if (dial.turn(dt, 0.35f, 1.5f, 0.5f, 0.5f)) comeIn();
        return;
    }
    if (ask(Key::G, "Quit the burglary")) return quit("You walked away from the job.");
    if (state == GOING) {
        hudLine(std::string("Go to the ") + HOUSES[house].name, PINK);
        if (flat(myPlace(), HOUSES[house].x, HOUSES[house].y) < 30) arrive();
    } else if (state == SCOUT) {
        hudLine("Scout the house, " + std::to_string(found) + " of 3 spots", PINK);
        if (car) return hudLine("Get out of the car.");
        marker(found);
        if (at(found) && ++found == 3) { state = DOOR; toast("Pick the back lock or try the window."); }
    } else if (state == DOOR) {
        hudLine("Get in at the pink spot", PINK);
        hudBar("Noise", noise, WHITE);
        marker(2);
        if (!at(2)) return;
        if (ask(Key::E, "Pick the lock")) { state = PICK; dial.start(); }
        else if (ask(Key::R, "Try the window")) {
            if (dice(2)) { toast("The window was open."); comeIn(); }
            else { noise = std::min(noise + 0.15f, 0.6f); toast("That window is stuck."); }
        }
    } else if (state == CARRY) {
        const float rate = std::max(0.6f, 1 - weight * 0.04f);
        if (!car) { g::SET_PED_MOVE_RATE_OVERRIDE(me(), rate); speedUsed = rate; hudLine("Carry the loot to a car", PINK); hudBar("Weight", weight / 11.0f, WHITE); return; }
        state = SELL;
        const bool first = flat(myPlace(), FENCES[0][0], FENCES[0][1]) < flat(myPlace(), FENCES[1][0], FENCES[1][1]);
        const auto &f = FENCES[first ? 0 : 1];
        stuff.blip(vec(f[0], f[1], myPlace().z), 500, 8, "Fence", true);
        g::SET_PED_MOVE_RATE_OVERRIDE(me(), 1); speedUsed = 0;
    } else if (state == SELL) {
        hudLine("Sell the loot to the fence", PINK);
        hudLine("Loot " + money(loot) + ", better price at night", GREY);
        sell(speed);
    }
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "House break-ins";
        remember("ModBurgleShow", &show);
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
            action("Thief rank", "Each rank adds a little to what fences pay.", [] { toast(std::string("Rank: ") + RANKS[rank()] + ", " + std::to_string(rank() * 5) + " percent extra."); }),
            action("Total loot sold", "Everything fences have paid you so far.", [] { toast("Sold in all: " + money(saved("ModBurgleTotal")) + "."); }),
            action("Best haul", "Your biggest single sale.", [] { toast("Best haul: " + money(saved("ModBurgleBest")) + "."); }),
            action("How it works", "Scout, get in, search, escape and sell.", [] { toast("Scout three spots, get in, grab loot, then drive it to the fence."); })};
    }
    return p;
}
}
const Mod burgleMod = {"House break-ins", "Sneak in, grab what you can, get out.", In::Six, page, tick, stop};
