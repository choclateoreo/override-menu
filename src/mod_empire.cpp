// Businesses: Buy places that make you money while you play.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <charconv>
#include <cmath>

namespace {                                    // several of these files use the same names
static constexpr struct Biz { const char *name, *kind; Vec3 (*at)(); int price, income; } BIZ[] = {
    {"Taco Meteor", "Food truck", [] { return vec(195.2f, -933.8f, 30.7f); }, 25000, 450},
    {"Suds Up", "Car wash", [] { return vec(26.3f, -1392, 29.4f); }, 60000, 900},
    {"Lazy Crab", "Beach bar", [] { return vec(-1222, -1501, 4.4f); }, 90000, 1300},
    {"Bolt and Rust", "Garage", [] { return vec(1175, 2640, 37.8f); }, 130000, 1800},
    {"Gull Wing Boats", "Boat rental", [] { return vec(-795, -1511, 1.6f); }, 180000, 2400},
    {"Pixel Pier", "Arcade", [] { return vec(-1650, -1065, 13.1f); }, 240000, 3100},
    {"Saltline Marina", "Marina", [] { return vec(1301, 4221, 33.9f); }, 350000, 4300},
    {"Neon Otter", "Nightclub", [] { return vec(-1388, -586, 30.2f); }, 500000, 6000}};
constexpr int COUNT = 8, PERIOD = 180000, RAID_TIME = 300000;
static int level[COUNT], box[COUNT], boost[COUNT], icon[COUNT];
static unsigned long long since[COUNT], played, prev, looked, nextRaid, raidEnds;
static bool showBlips = true, trouble = true, angry;
static Vec3 spot;
static bool toPlace;
static int nearest = -1, route = -1, run_ = -1, van, raidAt = -1, thugs, runs;
static Stuff marks, way, runStuff, raid;

static std::string key(int i) { return "ModEmpire" + std::to_string(i); }
static int cap(int i) { return BIZ[i].income * level[i] * 10; }
static void save(int i) { settingWrite(key(i).c_str(), level[i] ? std::to_string(level[i]) + "," + std::to_string(box[i]) : ""); }
// "level,cash". Anything else means not owned.
static void load() {
    for (int i = 0; i < COUNT; ++i) {
        const std::string t = settingRead(key(i).c_str());
        const char *end = t.data() + t.size();
        int l = 0, c = -1;
        const auto a = std::from_chars(t.data(), end, l);
        const bool comma = a.ec == std::errc() && a.ptr != end && *a.ptr == ',';
        const auto b = comma ? std::from_chars(a.ptr + 1, end, c) : a;
        const bool good = comma && b.ec == std::errc() && b.ptr == end && l >= 1 && l <= 3 && c >= 0;
        if (good && !level[i]) since[i] = played;
        level[i] = good ? l : 0;
        box[i] = good ? std::min(c, cap(i)) : 0;
    }
}
static float flat(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.y - b.y); }

static void endRun() {
    if (run_ < 0) return;
    run_ = -1; van = 0; ++runs;
    runStuff.clear(); activityEnd();
}
static void endRaid() { raid.clear(); raidAt = -1; thugs = 0; angry = false; nextRaid = 0; }
static void stop() {
    endRun(); endRaid(); way.clear(); marks.clear();
    for (int &b : icon) b = 0;
    route = nearest = -1; prev = 0;
}

static void setRoute(int i) {
    way.clear(); route = i;
    way.blip(BIZ[i].at(), 1, 8, BIZ[i].name, true);
    toast("Route set.");
}
static void buy(int i) {
    if (level[i]) return;
    if (cashNow() < BIZ[i].price || !pay(-BIZ[i].price)) return toast("You can't afford it.");
    level[i] = 1; box[i] = boost[i] = 0; since[i] = played; save(i);
    toast(std::string(BIZ[i].name) + " is yours.");
}
static void upgrade(int i) {
    const int cost = BIZ[i].price / 2;
    if (!level[i] || level[i] >= 3) return;
    if (cashNow() < cost || !pay(-cost)) return toast("You can't afford it.");
    ++level[i]; save(i);
    toast("Upgraded to level " + std::to_string(level[i]) + ".");
}
static int worth(int i) { return BIZ[i].price / 2 + (level[i] - 1) * (BIZ[i].price / 4) + box[i]; }
static void sell(int i) {
    const int got = worth(i);
    if (!level[i] || !pay(got)) return;
    if (run_ == i) endRun();
    if (raidAt == i) endRaid();
    marks.unblip(icon[i]); icon[i] = 0;
    level[i] = box[i] = boost[i] = 0; save(i);
    toast("Sold for " + money(got) + ".");
}
static void startRun(int i) {
    if (!level[i] || !activityStart("Supply run", endRun)) return;
    spot = spotAway(300, 800);
    run_ = i; van = 0; toPlace = false;
    runStuff.blip(spot, 1, 8, "Supply van", true);
    toast("Fetch the supply van.");
}

static Page &sub(int i) {
    static Page pages[COUNT];
    Page &p = pages[i];
    if (!p.open) {
        p.title = std::string("Businesses / ") + BIZ[i].name;
        p.open = [i](Page &pg) {
            pg.items.clear();
            const auto row = [&pg](const char *label, const std::string &hint, std::function<void()> go, const std::string &tag = "") {
                pg.items.push_back(action(label, hint, std::move(go))); pg.items.back().tag = tag;
            };
            const auto find = [i] { setRoute(i); };
            if (!level[i]) {
                row("Buy", "Earns " + money(BIZ[i].income) + " every 3 minutes.", [i] { buy(i); }, money(BIZ[i].price));
                row("Set a route there", "Shows the way on the map.", find);
                return;
            }
            if (level[i] < 3) row("Upgrade", "Level " + std::to_string(level[i] + 1) + " earns more and holds more.", [i] { upgrade(i); }, money(BIZ[i].price / 2));
            row("Set a route there", "Level " + std::to_string(level[i]) + ". Cash box " + money(box[i]) + " of " + money(cap(i)) + ".", find, money(box[i]));
            row("Start a supply run", boost[i] ? "Income is doubled for now." : "Bring a van back to double income for a while.", [i] { startRun(i); });
            row("Sell for half", "Includes what's in the cash box.", [i] { sell(i); }, money(worth(i)));
        };
    }
    return p;
}

static void runBlip() { while (!runStuff.blips.empty()) runStuff.unblip(runStuff.blips.back()); }
static void runTick(Vec3 mine) {
    const int i = run_;
    if (ask(Key::G, "Quit the supply run")) { endRun(); return toast("You quit the supply run."); }
    if (!van) {
        hudLine("Fetch the supply van", PINK);
        if (flat(mine, spot) > 150) return;
        const int mineRun = runs;
        const int car = runStuff.car("rumpo", spot);
        if (runs != mineRun) { if (car) runStuff.drop(car); return; }
        if (!car) { endRun(); return toast("The van didn't show up."); }
        van = car; runBlip();
        runStuff.blipOn(van, 1, 8, "Supply van");
        return;
    }
    if (!g::DOES_ENTITY_EXIST(van) || !g::IS_VEHICLE_DRIVEABLE(van, false)) { endRun(); return toast("The van is wrecked."); }
    const bool driving = myCar() == van;
    if (driving != toPlace) {
        toPlace = driving; runBlip();
        if (driving) runStuff.blip(BIZ[i].at(), 1, 8, BIZ[i].name, true); else runStuff.blipOn(van, 1, 8, "Supply van");
    }
    hudLine(driving ? "Drive the van back" : "Get in the van", PINK);
    if (driving && flat(mine, BIZ[i].at()) < 10) {
        boost[i] = 5; endRun();
        bigText("Supplies delivered", std::string(BIZ[i].name) + " earns double for a while.");
    }
}

static void raidTick(Vec3 mine) {
    if (!trouble) { if (raidAt >= 0) endRaid(); return; }
    if (raidAt < 0) {
        if (!nextRaid) nextRaid = played + 360000 + dice(360) * 1000;
        if (played < nextRaid || activityOn()) return;
        int owned[COUNT], n = 0;
        for (int i = 0; i < COUNT; ++i) if (level[i]) owned[n++] = i;
        if (!n) return;
        raidAt = owned[dice(n)]; raidEnds = played + RAID_TIME; thugs = 2 + dice(3);
        raid.blip(BIZ[raidAt].at(), 1, 1, "Trouble");
        toast(std::string("Thugs are smashing up ") + BIZ[raidAt].name + ".");
        return;
    }
    const int i = raidAt;
    const Vec3 at = BIZ[i].at();
    const float far = flat(mine, at);
    int left = 0;
    for (const int p : raid.things) left += alive(p);
    if (!raid.things.empty()) thugs = left;
    if (!thugs) { endRaid(); return toast(std::string(BIZ[i].name) + " is safe again."); }
    if (played >= raidEnds) {
        box[i] /= 2; save(i); endRaid();
        return toast("The thugs got away with half the cash box.");
    }
    hudLine(std::string("Save ") + BIZ[i].name + " " + clockOf(static_cast<int>((raidEnds - played) / 1000)), PINK);
    if (far > 300) { while (!raid.things.empty()) raid.drop(raid.things.back()); angry = false; }
    else if (far < 150 && raid.things.empty()) {
        for (int n = 0, want = thugs; n < want; ++n) {
            const int p = raid.ped("g_m_y_lost_01", vec(at.x + 2.0f * n - 3, at.y + 3, at.z));
            if (raidAt != i) return;               // stopped while the model loaded
            if (!p) continue;
            g::GIVE_WEAPON_TO_PED(p, joaat("weapon_bat"), 1, false, true);
            g::TASK_START_SCENARIO_IN_PLACE(p, "WORLD_HUMAN_HAMMERING", 0, true);
            raid.blipOn(p, 1, 1, "Thug");
        }
        if (raid.things.empty()) endRaid();
    } else if (far < 25 && !angry && !raid.things.empty()) {
        angry = true;
        for (const int p : raid.things) if (alive(p)) { g::CLEAR_PED_TASKS(p); g::TASK_COMBAT_PED(p, me(), 0, 16); }
    }
}

static void tick() {
    bool any = run_ >= 0 || route >= 0;
    for (const int l : level) any |= l > 0;
    if (!any) { prev = 0; return; }
    const auto now = playMs();
    if (prev) played += std::min(now - prev, 1000ull);    // only time you're actually playing
    prev = now;
    for (int i = 0; i < COUNT; ++i) {
        if (!level[i]) continue;
        if (showBlips && !icon[i]) {
            icon[i] = marks.blip(BIZ[i].at(), 40, 8, BIZ[i].name);
            if (icon[i]) g::SET_BLIP_AS_SHORT_RANGE(icon[i], true);
        } else if (!showBlips && icon[i]) { marks.unblip(icon[i]); icon[i] = 0; }
        bool earned = false;
        while (played - since[i] >= PERIOD) {
            since[i] += PERIOD;
            const int got = BIZ[i].income * level[i] * (boost[i] ? 2 : 1);
            if (boost[i]) --boost[i];
            box[i] = std::min(cap(i), box[i] + got); earned = true;
        }
        if (earned) save(i);
    }
    const bool look = now - looked >= 250;
    if (!look && nearest < 0 && run_ < 0 && raidAt < 0) return;
    const Vec3 mine = myPlace();
    if (look) {
        looked = now; nearest = -1;
        for (int i = 0; i < COUNT; ++i) if (level[i] && box[i] && flat(mine, BIZ[i].at()) < 60) nearest = i;
        if (route >= 0 && flat(mine, BIZ[route].at()) < 20) { way.clear(); route = -1; }
    }
    if (nearest >= 0 && box[nearest]) {
        const Vec3 at = BIZ[nearest].at();
        g::DRAW_MARKER(1, at.x, at.y, at.z - 1, 0, 0, 0, 0, 0, 0, 1.5f, 1.5f, 0.8f, PINK.r, PINK.g, PINK.b, 160, false, false, 2, false, nullptr, nullptr, false);
        if (flat(mine, at) < 4 && std::abs(mine.z - at.z) < 8) {
            if (ask(Key::E, ("Collect " + money(box[nearest])).c_str()) && pay(box[nearest])) {
                toast("Collected " + money(box[nearest]) + ".");
                box[nearest] = 0; save(nearest);
            }
        }
    }
    if (run_ >= 0) runTick(mine);
    raidTick(mine);
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Businesses";
        load();
        remember("ModEmpireBlips", &showBlips, true);
        remember("ModEmpireTrouble", &trouble, true);
        for (int i = 0; i < COUNT; ++i) p.items.push_back(link(BIZ[i].name, std::string(BIZ[i].kind) + ". Costs " + money(BIZ[i].price) + ".", &sub(i)));
        p.items.push_back(toggle("Map blips", "Shows your businesses on the map.", &showBlips));
        p.items.push_back(toggle("Trouble", "Thugs sometimes attack what you own.", &trouble));
        p.open = [](Page &pg) {
            load();
            for (int i = 0; i < COUNT; ++i) pg.items[i].tag = level[i] ? "Owned" : "";
        };
    }
    return p;
}
}
const Mod empireMod = {"Businesses", "Buy places that make you money while you play.", In::Fun, page, tick, stop};
