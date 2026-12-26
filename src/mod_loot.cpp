// Loot and bags: Grab things, carry them in a bag, sell them.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <set>

namespace {                                    // several of these files use the same names
// Five sets of five, in this order. The set reward comes when all five were found once.
static constexpr struct { const char *name; int value, weight, rarity; } ITEMS[25] = {
    {"Phone", 120, 1, 0}, {"Laptop", 450, 3, 1}, {"Tablet", 250, 1, 0}, {"Camera", 380, 2, 1}, {"Game console", 300, 4, 1},
    {"Hammer", 30, 2, 0}, {"Drill", 110, 3, 0}, {"Toolbox", 160, 6, 0}, {"Chainsaw", 300, 8, 1}, {"Jerry can", 60, 7, 0},
    {"Wallet", 90, 1, 0}, {"Watch", 600, 1, 1}, {"Gold chain", 900, 1, 1}, {"Diamond ring", 2500, 1, 2}, {"Gold bar", 6000, 9, 2},
    {"Parcel", 80, 3, 0}, {"Radio", 70, 4, 0}, {"Old guitar", 800, 7, 2}, {"Sealed case", 1500, 6, 2}, {"Lucky skull", 4000, 3, 2},
    {"Snack", 10, 1, 0}, {"Energy drink", 15, 1, 0}, {"First aid kit", 90, 3, 0}, {"Golf clubs", 350, 9, 1}, {"Surfboard", 420, 10, 1}};
static constexpr const char *SETS[5] = {"Gadgets", "Tools", "Jewelry", "Oddities", "Leisure"};
static constexpr int REWARD[5] = {3000, 2000, 15000, 12000, 5000};
// Real props in the world, and what you can get out of them.
static constexpr struct { const char *model; int a, b; } PROPS[] = {
    {"prop_npc_phone", 0, 0}, {"prop_phone_ing", 0, 0}, {"prop_laptop_01a", 1, 1}, {"prop_cs_tablet", 2, 2}, {"prop_pap_camera_01", 3, 3},
    {"prop_console_01", 4, 4}, {"prop_tool_hammer", 5, 5}, {"prop_tool_drill", 6, 6}, {"prop_tool_box_01", 7, 6}, {"prop_tool_box_04", 7, 5},
    {"prop_tool_consaw", 8, 8}, {"prop_jerrycan_01a", 9, 9}, {"prop_ld_wallet_01", 10, 11}, {"prop_cs_package_01", 15, 13},
    {"prop_cs_cardbox_01", 15, 12}, {"prop_ghettoblast_01", 16, 16}, {"prop_el_guitar_01", 17, 17}, {"prop_security_case_01", 18, 14},
    {"prop_ld_case_01", 18, 19}, {"prop_paper_bag_01", 20, 21}, {"prop_golf_bag_01", 23, 23}, {"prop_surf_board_01", 24, 24},
    {"prop_till_01", -1, -1}, {"prop_till_02", -1, -1}};
static constexpr struct { float x, y, z; const char *name; } SHOPS[] = {
    {412.5f, 314.4f, 103, "Vinewood pawn"}, {182.8f, -1319.3f, 29.3f, "Strawberry pawn"}, {-1459.8f, -413.9f, 35.7f, "Del Perro pawn"},
    {1210, -472.7f, 66.2f, "Mirror Park buyer"}, {1697.8f, 3780, 34.7f, "Sandy Shores buyer"}};
static constexpr float HOMES[][3] = {{-813.6f, 179.4f, 72.2f}, {-14.3f, -1438.6f, 31.1f}, {7.5f, 538.5f, 176}, {1973, 3818.6f, 33.4f}};
static constexpr struct { const char *name; int room, price; } BAGS[] = {{"Pockets", 10, 0}, {"Duffel bag", 30, 500}, {"Big duffel", 60, 5000}};
static constexpr int DAY_TAKES = 30, DAY_SALES = 40000;

using Counts = std::array<int, 25>;
static Stuff stuff, map, route;
static Page *self, *storagePage;
static bool grab = true, showShops, mapped, slowed, loaded;
static Counts bag, stash, trunk, found;
static int size, claimed, day, takes, sales, lastCar, gen;
static int target = -1, targetObj, targetPed; static Vec3 targetAt; static int place;   // place: 1 shop, 2 stash, 3 trunk
static int shop;
static unsigned long long lookAt, lostAt;
struct Gone { Vec3 at; unsigned model; unsigned long long until; bool hidden; };
static std::vector<Gone> gone;
static std::set<int> searched;

// One digit per item, so anything else in the file reads as none.
static Counts read(const char *key) { const std::string s = settingRead(key); Counts c{}; for (size_t i = 0; i < c.size() && i < s.size(); ++i) if (s[i] >= '0' && s[i] <= '9') c[i] = s[i] - '0'; return c; }
static void write(const char *key, const Counts &c) { std::string s; for (int n : c) s += static_cast<char>('0' + n); settingWrite(key, s); }
static void save() {
    write("ModLootBag", bag); write("ModLootStash", stash); write("ModLootTrunk", trunk); write("ModLootFound", found);
    settingWrite("ModLootSize", std::to_string(size)); settingWrite("ModLootClaimed", std::to_string(claimed));
    settingWrite("ModLootDay", std::to_string(day) + "," + std::to_string(takes) + "," + std::to_string(sales));
}
static void moveAll(Counts &from, Counts &to) { for (size_t i = 0; i < from.size(); ++i) { const int n = std::min(from[i], 9 - to[i]); to[i] += n; from[i] -= n; } }
static void load() {
    if (loaded) return;
    loaded = true;
    bag = read("ModLootBag"); stash = read("ModLootStash"); trunk = read("ModLootTrunk"); found = read("ModLootFound");
    moveAll(trunk, stash);                     // the car is gone after a restart
    size = std::clamp(std::atoi(settingRead("ModLootSize").c_str()), 0, 2);
    claimed = std::atoi(settingRead("ModLootClaimed").c_str()) & 31;
    const std::string d = settingRead("ModLootDay");
    char *end = nullptr;
    day = static_cast<int>(std::strtol(d.c_str(), &end, 10));
    if (*end == ',') takes = static_cast<int>(std::strtol(end + 1, &end, 10));
    if (*end == ',') sales = std::atoi(end + 1);
}
static void today() { const int now = g::GET_CLOCK_MONTH() * 31 + g::GET_CLOCK_DAY_OF_MONTH(); if (now != day) { day = now; takes = sales = 0; } }
static int weight(const Counts &c) { int w = 0; for (size_t i = 0; i < c.size(); ++i) w += c[i] * ITEMS[i].weight; return w; }
static int total(const Counts &c) { int n = 0; for (int i : c) n += i; return n; }
static float price(int s) { return (80 + (day * 37 + s * 13) % 41) / 100.0f; }      // 0.80 to 1.20, new each day
static int worth(int s) { int v = 0; for (size_t i = 0; i < bag.size(); ++i) v += static_cast<int>(bag[i] * ITEMS[i].value * price(s)); return v; }

// Dead or busted: half of what you carry is gone.
static void lose() {
    if (!total(bag) || (lostAt && playMs() - lostAt < 60000)) return;
    lostAt = playMs();
    for (int &n : bag) n /= 2;
    save(); toast("You lost some of what you carried.");
}
static void stop() {
    ++gen;
    if (total(bag) && (g::IS_PLAYER_DEAD(g::PLAYER_ID()) || g::IS_PLAYER_BEING_ARRESTED(g::PLAYER_ID(), false))) lose();
    if (slowed) { g::SET_PED_MOVE_RATE_OVERRIDE(me(), 1); slowed = false; }
    for (Gone &o : gone) if (o.hidden) { g::REMOVE_MODEL_HIDE(o.at.x, o.at.y, o.at.z, 0.5f, o.model, false); o.hidden = false; }
    stuff.clear(); map.clear(); route.clear(); mapped = false; target = -1; targetPed = place = 0;
}

static bool give(int item) {
    load();
    if (bag[item] >= 9 || weight(bag) + ITEMS[item].weight > BAGS[size].room) { toast("No room in your bag."); return false; }
    ++bag[item]; found[item] = 1;
    const int set = item / 5;
    bool all = true; for (int i = set * 5; i < set * 5 + 5; ++i) all = all && found[i];
    if (all && !(claimed & 1 << set) && pay(REWARD[set])) { claimed |= 1 << set; bigText(std::string(SETS[set]) + " set complete", money(REWARD[set])); }
    else toast(std::string(ITEMS[item].rarity == 2 ? "Rare find: " : ITEMS[item].rarity ? "Nice find: " : "You took: ") + ITEMS[item].name + ".");
    save();
    return true;
}
static void witnessed() {
    for (int ped : closestPeds(15)) if (!isMine(ped) && alive(ped) && g::IS_PED_HUMAN(ped) && g::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(ped, me(), 17)) { crime(1, false); return toast("Someone saw you take it."); }
}
static bool roomForTake() { load(); today(); if (takes >= DAY_TAKES) { toast("You've taken enough for one day."); return false; } return true; }

static void takeProp() {
    if (!roomForTake()) return;
    const auto &p = PROPS[target];
    if (!g::DOES_ENTITY_EXIST(targetObj)) { target = -1; return; }
    if (p.a < 0) { const int cash = 40 + dice(161); if (!pay(cash)) return toast("There's nowhere to put the money."); toast("The register had " + money(cash) + "."); }
    else if (!give(dice(4) ? p.a : p.b)) return;
    ++takes; save();
    play(me(), "pickup_object", "pickup_low", 48, 900);
    const unsigned model = joaat(p.model);
    g::CREATE_MODEL_HIDE(targetAt.x, targetAt.y, targetAt.z, 0.5f, model, true);
    if (gone.size() >= 64) { const Gone o = gone.front(); if (o.hidden) g::REMOVE_MODEL_HIDE(o.at.x, o.at.y, o.at.z, 0.5f, o.model, false); gone.erase(gone.begin()); }
    gone.push_back({targetAt, model, playMs() + 96 * 60000ull, true});
    target = -1;
    witnessed();
}
static void searchBody() {
    if (!roomForTake()) return;
    if (searched.size() > 200) searched.clear();
    searched.insert(targetPed); targetPed = 0;
    ++takes; save();
    play(me(), "pickup_object", "pickup_low", 48, 900);
    static constexpr int POCKETS[] = {0, 10, 10, 10, 20, 21, 2, 11, 12, 13};
    const int roll = dice(12);
    if (roll < 10) give(POCKETS[roll]);
    else { const int cash = 20 + dice(181); if (pay(cash)) toast("You found " + money(cash) + "."); }
    witnessed();
}
static void sell() {
    load(); today();
    if (!total(bag)) return toast("Your bag is empty.");
    const Counts had = bag;
    int cash = 0;
    for (size_t i = 0; i < bag.size(); ++i) {
        const int each = static_cast<int>(ITEMS[i].value * price(shop));
        while (bag[i] && sales + cash + each <= DAY_SALES) { --bag[i]; cash += each; }
    }
    if (!cash) return toast("The buyers are out of money today.");
    if (!pay(cash)) { bag = had; return toast("There's nowhere to put the money."); }
    sales += cash; save();
    route.clear();
    bigText("Sold", money(cash));
}

static void rebuild();
static void act(int item, int what) {
    load();
    if (!bag[item]) return;
    if (what == 0) {                           // use
        if (item < 20 || item > 22) return toast("Only a buyer wants this.");
        const int add = item == 22 ? 100 : 25;
        g::SET_ENTITY_HEALTH(me(), std::min(g::GET_ENTITY_HEALTH(me()) + add, g::GET_ENTITY_MAX_HEALTH(me())), 0, 0);
        --bag[item]; toast("You feel better.");
    } else if (what == 1) { --bag[item]; toast(std::string("You dropped the ") + ITEMS[item].name + "."); }
    else if (place == 2 || place == 3) {
        Counts &to = place == 2 ? stash : trunk;
        if (to[item] >= 9) return toast("No more of those fit there.");
        --bag[item]; ++to[item]; toast("Put away.");
    } else return toast("Stand at your trunk or your safe house stash.");
    save(); rebuild();
}
static void takeOut(Counts &from, int item) {
    if (!from[item]) return;
    if (bag[item] >= 9 || weight(bag) + ITEMS[item].weight > BAGS[size].room) return toast("No room in your bag.");
    --from[item]; ++bag[item]; save(); rebuild();
}
static void fillBag(Page &p) {
    load();
    static int pick[25];
    p.items.clear();
    for (int i = 0; i < 25; ++i) if (bag[i]) {
        Item row = choice(ITEMS[i].name, "Use it, drop it or put it away. Worth " + money(ITEMS[i].value) + ".", &pick[i], {"Use", "Drop", "Store"}, [i] { act(i, pick[i]); }, true);
        row.tag = "x" + std::to_string(bag[i]);
        p.items.push_back(row);
    }
    p.items.push_back(action("Weight", "How much room is left in your bag.", [] { load(); toast(std::string(BAGS[size].name) + ": " + std::to_string(weight(bag)) + " of " + std::to_string(BAGS[size].room) + " pounds."); }));
}
static void fillStorage(Page &p) {
    load();
    p.items.clear();
    for (Counts *from : {&stash, &trunk}) for (int i = 0; i < 25; ++i) if ((*from)[i]) {
        const bool inCarNow = from == &trunk;
        Item row = action(ITEMS[i].name, inCarNow ? "In your trunk. Stand at the car to take it." : "At your stash. Stand at a safe house to take it.", [from, i, inCarNow] {
            if (place != (inCarNow ? 3 : 2)) return toast(inCarNow ? "Stand at your trunk." : "Stand at your safe house stash.");
            takeOut(*from, i);
        });
        row.tag = "x" + std::to_string((*from)[i]);
        p.items.push_back(row);
    }
    p.items.push_back(action("Store everything", "At your trunk or a safe house.", [] {
        if (place != 2 && place != 3) return toast("Stand at your trunk or your safe house stash.");
        moveAll(bag, place == 2 ? stash : trunk); save(); toast("Put away."); rebuild();
    }));
}
static void fillSets(Page &p) {
    load();
    p.items.clear();
    for (int s = 0; s < 5; ++s) {
        int n = 0; std::string missing;
        for (int i = s * 5; i < s * 5 + 5; ++i) if (found[i]) ++n; else if (missing.empty()) missing = ITEMS[i].name;
        Item row = action(SETS[s], "Find all five for " + money(REWARD[s]) + ".", [missing] { toast(missing.empty() ? "You have the whole set." : "Still to find: " + missing + "."); });
        row.tag = std::to_string(n) + " of 5";
        p.items.push_back(row);
    }
}
static void rebuild() {
    for (Page *p : {self ? self->items[1].link : nullptr, storagePage}) if (p) { p->open(*p); p->sel = std::min(p->sel, static_cast<int>(p->items.size()) - 1); }
}

// Look around, at most twice a second and only while you stand still.
static void look() {
    target = -1; targetPed = place = 0;
    const int car = myCar();
    load();
    if (car && car != lastCar) {
        if (total(trunk)) { moveAll(trunk, stash); save(); toast("Your old trunk things went to your stash."); }
        lastCar = car;
    }
    if (g::IS_PLAYER_BEING_ARRESTED(g::PLAYER_ID(), false)) return lose();
    // the bag on your back
    const bool wear = wearingBag = size && total(bag) && !car;
    if (!wear) stuff.clear();
    else if (stuff.things.empty() || !g::DOES_ENTITY_EXIST(stuff.things[0])) {
        stuff.clear();
        const int was = gen;
        const int obj = stuff.prop("p_michael_backpack_s", myPlace(), false);
        if (was != gen) return stuff.clear();
        if (obj) g::ATTACH_ENTITY_TO_ENTITY(obj, me(), g::GET_PED_BONE_INDEX(me(), 24818), 0.0f, -0.18f, 0, 0, 90, 180, false, false, false, false, 2, true, 0);
    }
    for (Gone &o : gone) if (!o.hidden && o.until > playMs()) { g::CREATE_MODEL_HIDE(o.at.x, o.at.y, o.at.z, 0.5f, o.model, true); o.hidden = true; }
    std::erase_if(gone, [](const Gone &o) {
        if (o.until > playMs()) return false;
        if (o.hidden) g::REMOVE_MODEL_HIDE(o.at.x, o.at.y, o.at.z, 0.5f, o.model, false);
        return true;
    });
    if (car || g::GET_ENTITY_SPEED(me()) > 0.5f) return;
    const Vec3 mine = myPlace();
    for (int i = 0; i < static_cast<int>(std::size(SHOPS)); ++i) if (apart(mine, vec(SHOPS[i].x, SHOPS[i].y, SHOPS[i].z)) < 4) { place = 1; shop = i; today(); return; }
    for (const auto &h : HOMES) if (apart(mine, vec(h[0], h[1], h[2])) < 4) place = 2;
    if (lastCar && g::DOES_ENTITY_EXIST(lastCar) && apart(mine, g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(lastCar, 0, -2.8f, 0)) < 1.6f) place = 3;
    if (!grab || inStore()) return;
    for (int ped : bodiesNear(2.5f)) if (!isMine(ped) && !searched.count(ped) && g::IS_PED_HUMAN(ped)
        && (g::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(ped, me(), true) || g::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(me(), ped, true))) { targetPed = ped; return; }
    if (place) return;
    for (int i = 0; i < static_cast<int>(std::size(PROPS)); ++i) {
        const unsigned model = joaat(PROPS[i].model);
        const int obj = g::GET_CLOSEST_OBJECT_OF_TYPE(mine.x, mine.y, mine.z, 1.8f, model, false, false, false);
        if (!obj || !g::DOES_ENTITY_EXIST(obj) || g::IS_ENTITY_A_MISSION_ENTITY(obj) || std::count(stuff.things.begin(), stuff.things.end(), obj)) continue;
        const Vec3 at = g::GET_ENTITY_COORDS(obj, false);
        if (std::any_of(gone.begin(), gone.end(), [&](const Gone &o) { return o.model == model && apart(o.at, at) < 1; })) continue;
        target = i; targetObj = obj; targetAt = at;
        return;
    }
}

static void showMap() {
    if (showShops == mapped) return;
    map.clear(); mapped = showShops;
    if (mapped) for (const auto &s : SHOPS) map.blip(vec(s.x, s.y, s.z), 500, 8, s.name);
}

static void tick() {
    showMap();
    load();
    if (BAGS[size].room && weight(bag) * 10 > BAGS[size].room * 7) { if (!myCar()) { g::SET_PED_MOVE_RATE_OVERRIDE(me(), 0.85f); slowed = true; } }
    else if (slowed) { g::SET_PED_MOVE_RATE_OVERRIDE(me(), 1); slowed = false; }
    if (playMs() >= lookAt) { lookAt = playMs() + 500; look(); }
    if ((!targetPed && target < 0 && !place) || myCar() || menuOpen()) return;
    if (targetPed) {
        if (g::DOES_ENTITY_EXIST(targetPed) && ask(Key::E, "Search the body")) searchBody();
    } else if (target >= 0) {
        g::DRAW_MARKER(0, targetAt.x, targetAt.y, targetAt.z + 0.6f, 0, 0, 0, 0, 0, 0, 0.15f, 0.15f, 0.15f, PINK.r, PINK.g, PINK.b, 200, true, true, 2, false, nullptr, nullptr, false);
        if (ask(Key::E, PROPS[target].a < 0 ? "Empty the register" : "Take it")) takeProp();
    } else if (place == 1) {
        if (!total(bag)) return;
        hudLine("Your bag is worth " + money(worth(shop)) + " here", PINK);
        if (ask(Key::E, "Sell the bag")) sell();
    } else if (place == 2 || place == 3) {
        if ((total(bag) || total(place == 2 ? stash : trunk)) && ask(Key::E, place == 2 ? "Open your stash" : "Open your trunk")) menuShow(*storagePage);
    }
}

static void findBuyer() {
    if (!needSix()) return;
    load(); today();
    const Vec3 mine = myPlace(); int best = 0;
    for (int i = 1; i < static_cast<int>(std::size(SHOPS)); ++i) if (apart(mine, vec(SHOPS[i].x, SHOPS[i].y, SHOPS[i].z)) < apart(mine, vec(SHOPS[best].x, SHOPS[best].y, SHOPS[best].z))) best = i;
    route.clear(); route.blip(vec(SHOPS[best].x, SHOPS[best].y, SHOPS[best].z), 500, 8, SHOPS[best].name, true);
    toast(std::string(SHOPS[best].name) + " pays " + std::to_string(static_cast<int>(price(best) * 100)) + " percent today.");
}
static void biggerBag() {
    if (!needSix()) return;
    load();
    if (size == 2) return toast("You have the biggest bag.");
    if (!pay(-BAGS[size + 1].price)) return toast("You can't afford it.");
    ++size; save(); toast(std::string("You bought the ") + BAGS[size].name + ".");
}

static Page &page() {
    static Page p, inside, storage, sets;
    if (p.items.empty()) {
        self = &p; storagePage = &storage;
        remember("ModLootGrab", &grab, true); remember("ModLootShops", &showShops);
        p.title = "Loot and bags";
        inside.title = "Loot and bags / Bag"; inside.open = fillBag;
        storage.title = "Loot and bags / Storage"; storage.open = fillStorage;
        sets.title = "Loot and bags / Sets"; sets.open = fillSets;
        inside.items = { action("Weight", "How much room is left in your bag.", [] {}) };
        storage.items = sets.items = inside.items;
        p.items = {
            toggle("Grab things", "Stand still by loose things and press E.", &grab),
            link("Your bag", "Use, drop or store what you carry.", &inside),
            link("Storage", "Your trunk and safe house stash.", &storage),
            link("Collections", "Five sets of five, each with a reward.", &sets),
            action("Buy bigger bag", "Duffel $500, big duffel $5,000.", biggerBag),
            action("Find a buyer", "Mark the closest one and today's price.", findBuyer),
            toggle("Show pawn shops", "Put the buyers on the map.", &showShops),
            action("How it works", "Take, carry, store and sell.", [] { toast("Stand by phones, tools or parcels, take them, sell at pawn shops."); })};
    }
    return p;
}
}
const Mod lootMod = {"Loot and bags", "Grab things, carry them in a bag, sell them.", In::Six, page, tick, stop};
