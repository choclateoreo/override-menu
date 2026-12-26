// Street races: checkpoints on real roads from wherever you are, other drivers, bets and best times.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>

namespace {                                    // several of these files use the same names
enum class Kind { Race, Trial, Drag, Chase };
struct Rival { int ped = 0, car = 0, next = 0, blip = 0, place = 0; float speed = 0, share = 0; unsigned long long slowSince = 0; bool out = false; };

static constexpr const char *CARS[][5] = {
    {"comet2", "ninef", "banshee", "elegy2", "carbonizzare"}, {"adder", "zentorno", "t20", "entityxf", "turismor"},
    {"dominator", "gauntlet", "sabregt", "vigero", "buffalo"}, {"blista", "panto", "issi2", "prairie", "dilettante"},
    {"bati", "akuma", "double", "hakuchou", "carbonrs"}};
static constexpr float SPEEDS[] = {38, 46, 34, 27, 40};            // m/s the other drivers aim for, by class
static constexpr int BETS[] = {0, 500, 2000, 10000, 50000};
static int drivers = 2, length = 1, carClass, bet;                 // drivers: 0 means one

static Stuff stuff;
static std::vector<Vec3> route;                                    // route[0] is the start
static std::vector<float> legs;
static std::vector<Rival> rivals;
static Kind kind; static bool running, loading; static int gen;
static int myCarUsed, next, blipNow, blipNext, finished, place, staked;
static float total, myShare;
static unsigned long long goAt, footSince, thinkAt;
static int counted;
static std::string raceKey; static int best;                     // read once when the race starts

static float flat(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
static std::string clockText(unsigned long long ms) {
    const unsigned long long t = ms / 100, s = t / 10 % 60;
    return std::to_string(t / 600) + ":" + (s < 10 ? "0" : "") + std::to_string(s) + "." + std::to_string(t % 10);
}
static std::string nth(int n) { return std::to_string(n) + (n == 1 ? "st" : n == 2 ? "nd" : n == 3 ? "rd" : "th"); }
// Best times are kept as ms per km, so a new route can be compared with an old one.
static std::string paceKey(bool drag) { return drag ? "ModRacesDrag" : "ModRacesPace" + std::to_string(length); }
static int savedPace(const std::string &key) { return std::atoi(settingRead(key.c_str()).c_str()); }

static void stop() {
    ++gen;
    if (myCarUsed && g::DOES_ENTITY_EXIST(myCarUsed)) g::FREEZE_ENTITY_POSITION(myCarUsed, false);
    for (const Rival &r : rivals) if (g::DOES_ENTITY_EXIST(r.car)) g::FREEZE_ENTITY_POSITION(r.car, false);
    if (running && kind == Kind::Chase) g::CLEAR_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
    stuff.clear();
    rivals.clear(); route.clear(); legs.clear();
    running = false; myCarUsed = blipNow = blipNext = 0;
}
static void end() { stop(); activityEnd(); }

static void showBlips() {
    stuff.unblip(blipNow); stuff.unblip(blipNext); blipNow = blipNext = 0;
    const int n = static_cast<int>(route.size());
    if (next < n) blipNow = stuff.blip(route[next], 1, 8, next == n - 1 ? "Finish" : "Checkpoint", true);
    if (next + 1 < n) blipNext = stuff.blip(route[next + 1], 1, 8, "Next checkpoint");
}

// Chains road spots outward, turning a little each time and never coming back to one.
static bool plan(Kind k, Vec3 from, float heading) {
    const int want = k == Kind::Drag ? 1 : length == 0 ? 5 : length == 1 ? 9 : 14;
    const float step = k == Kind::Drag ? 400.0f : 180.0f;
    float way = heading * 0.01745f;
    route = {from}; legs.clear(); total = 0;
    while (static_cast<int>(route.size()) <= want) {
        bool found = false;
        for (int i = 0; i < 12 && !found; ++i) {
            const int wide = k == Kind::Drag ? 5 : 40 + i * 12;
            const float turn = way + (dice(wide * 2 + 1) - wide) * 0.01745f, d = step + (k == Kind::Drag ? 0.0f : static_cast<float>(dice(60)));
            const Vec3 at = route.back();
            Vec3 road; float h = 0;
            if (!roadNear(vec(at.x - std::sin(turn) * d, at.y + std::cos(turn) * d, at.z), &road, &h)) continue;
            if (std::any_of(route.begin(), route.end(), [&](const Vec3 &p) { return flat(p, road) < step * 0.6f; })) continue;
            legs.push_back(flat(at, road)); total += legs.back();
            way = std::atan2(at.x - road.x, road.y - at.y);
            route.push_back(road); found = true;
        }
        if (!found) break;
    }
    return route.size() > (k == Kind::Drag ? 1u : 3u);
}

static void begin(Kind k) {
    if (loading) return;
    const bool others = k != Kind::Trial;
    const int stake = others ? BETS[bet] : 0;
    if (stake && cashNow() < stake) return toast("You can't afford it.");
    if (!activityStart(k == Kind::Trial ? "Time trial" : k == Kind::Drag ? "Drag race" : k == Kind::Chase ? "Police chase race" : "Street race", stop)) return;
    stop();
    loading = true;
    const int mine = gen;
    const auto quit = [](const char *why) {
        loading = false;
        if (why) { toast(why); end(); } else stuff.clear();        // no reason: stopped while a model loaded
    };
    int car = myCar();
    if (car && !g::DOES_ENTITY_EXIST(car)) car = 0;
    const float heading = g::GET_ENTITY_HEADING(car ? car : me());
    const Vec3 from = myPlace();
    if (!plan(k, from, heading)) { quit("No good road for a race here."); return; }
    if (!car) {
        car = stuff.car(CARS[carClass][0], from, heading);
        if (mine != gen) { quit(nullptr); return; }
        if (!car) { quit("Couldn't get you a car. Try again."); return; }
        g::SET_PED_INTO_VEHICLE(me(), car, -1);
    }
    kind = k; myCarUsed = car;
    raceKey = paceKey(k == Kind::Drag); best = savedPace(raceKey);
    const float a = heading * 0.01745f, fx = -std::sin(a), fy = std::cos(a);
    const int count = !others ? 0 : k == Kind::Drag ? 1 : drivers + 1;
    for (int i = 0; i < count; ++i) {
        const float side = (i + 1) % 2 * 3.5f, back = 8.0f * ((i + 1) / 2);
        const Vec3 at = vec(from.x + fy * side - fx * back, from.y - fx * side - fy * back, from.z);
        Rival r;
        r.car = stuff.car(CARS[carClass][(i + dice(5)) % 5], at, heading);
        if (mine != gen) { quit(nullptr); return; }
        if (!r.car) continue;
        r.ped = stuff.ped(i % 2 ? "a_m_y_vinewood_01" : "a_m_y_hipster_01", at, heading);
        if (mine != gen) { quit(nullptr); return; }
        if (!r.ped) { stuff.drop(r.car); continue; }
        g::SET_PED_INTO_VEHICLE(r.ped, r.car, -1);
        g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(r.ped, true); g::SET_PED_KEEP_TASK(r.ped, true);
        g::SET_DRIVER_ABILITY(r.ped, 1.0f); g::SET_DRIVER_AGGRESSIVENESS(r.ped, 0.8f);
        g::SET_VEHICLE_ENGINE_ON(r.car, true, true, false);
        g::FREEZE_ENTITY_POSITION(r.car, true);
        r.speed = SPEEDS[carClass] * (0.92f + dice(13) / 100.0f); r.next = 1;
        r.blip = stuff.blipOn(r.car, 1, 1, "Racer");
        rivals.push_back(r);
    }
    if (others && rivals.empty()) { quit("No other drivers showed up. Try again."); return; }
    loading = false;
    g::FREEZE_ENTITY_POSITION(car, true);
    running = true; next = 1; finished = place = 0; staked = stake; myShare = 0;
    goAt = playMs() + 3000; footSince = thinkAt = 0; counted = 4;
    showBlips();
}

static void drive(Rival &r, float speed) {
    const Vec3 to = route[r.next];
    g::TASK_VEHICLE_DRIVE_TO_COORD(r.ped, r.car, to.x, to.y, to.z, speed, 0, g::GET_ENTITY_MODEL(r.car), 1074528293, 8.0f, 30.0f);
}
static float shareOf(int at, Vec3 where) {                         // how much of the route is behind you, 0..1
    float done = 0;
    for (int i = 0; i < at; ++i) done += legs[i];
    return (done - std::min(legs[at - 1], flat(where, route[at]))) / total;
}

static void think(unsigned long long now, Vec3 mine) {
    myShare = shareOf(next, mine);
    for (Rival &r : rivals) {
        if (r.place || r.out) continue;
        if (!alive(r.ped) || !g::DOES_ENTITY_EXIST(r.car) || !g::IS_VEHICLE_DRIVEABLE(r.car, false)) { r.out = true; stuff.unblip(r.blip); continue; }
        const Vec3 at = g::GET_ENTITY_COORDS(r.car, false);
        if (flat(at, route[r.next]) < 22) {
            if (++r.next == static_cast<int>(route.size())) {
                r.place = ++finished; r.share = 2.0f - 0.01f * r.place;
                g::TASK_VEHICLE_TEMP_ACTION(r.ped, r.car, 6, 4000);
                continue;
            }
            drive(r, r.speed);
        }
        r.share = shareOf(r.next, at);
        // Gentle catch up both ways.
        g::SET_DRIVE_TASK_CRUISE_SPEED(r.ped, r.speed * (r.share > myShare + 0.04f ? 0.88f : r.share < myShare - 0.04f ? 1.15f : 1.0f));
        if (g::GET_ENTITY_SPEED(r.car) > 2) r.slowSince = 0;
        else if (!r.slowSince) r.slowSince = now;
        else if (now - r.slowSince > 4000) {
            r.slowSince = 0;
            // Hopelessly stuck and far from you: put it back on the last checkpoint.
            if (flat(at, mine) > 120) { const Vec3 p = route[r.next - 1]; g::SET_ENTITY_COORDS_NO_OFFSET(r.car, p.x, p.y, p.z + 1, false, false, false); }
            drive(r, r.speed);
        }
    }
}

static int position() {
    if (place) return place;
    int ahead = finished;
    for (const Rival &r : rivals) if (!r.place && !r.out && r.share > myShare) ++ahead;
    return ahead + 1;
}

static void lose(const std::string &why) {
    if (staked) pay(-std::min(staked, cashNow()));
    bigText("Race over", staked ? why + " You lose " + money(staked) + "." : why);
    end();
}

static void finish(unsigned long long ms) {
    const bool drag = kind == Kind::Drag;
    const int pace = static_cast<int>(ms * 1000 / std::max(1.0f, total)), of = static_cast<int>(rivals.size()) + 1;
    const bool record = (kind == Kind::Trial || drag) && (!best || pace < best);
    if (record) settingWrite(raceKey.c_str(), std::to_string(pace));
    place = finished + 1;
    std::string title, small = "Time " + clockText(ms) + ".";
    int won = 0;
    if (kind == Kind::Trial) {
        title = record ? "New best time" : "Finished";
        if (record && best) won = 500 + 500 * length;
    } else if (place == 1) {
        title = "You win";
        won = (200 + 100 * static_cast<int>(rivals.size()) * (drag ? 1 : length + 1)) * (kind == Kind::Chase ? 3 : 1) + staked * static_cast<int>(rivals.size());
    } else {
        title = nth(place) + " of " + std::to_string(of);
        if (staked) { pay(-std::min(staked, cashNow())); small += " You lose " + money(staked) + "."; }
    }
    if (won && pay(won)) small += " You get " + money(won) + ".";
    bigText(title, small, 5000);
    end();
}

static void tick() {
    if (!running) return;
    const unsigned long long now = playMs();
    if (!g::DOES_ENTITY_EXIST(myCarUsed)) return lose("Your car is gone.");
    if (now < goAt) {
        const int left = static_cast<int>((goAt - now + 999) / 1000);
        if (left < counted) { counted = left; bigText(std::to_string(left), "", 900); click("SELECT"); }
        return;
    }
    if (counted) {
        counted = 0; bigText("Go", "", 1200);
        g::FREEZE_ENTITY_POSITION(myCarUsed, false);
        for (Rival &r : rivals) { g::FREEZE_ENTITY_POSITION(r.car, false); drive(r, r.speed); }
        if (kind == Kind::Chase) { g::SET_PLAYER_WANTED_LEVEL(g::PLAYER_ID(), 2, false); g::SET_PLAYER_WANTED_LEVEL_NOW(g::PLAYER_ID(), false); }
    }
    const Vec3 mine = myPlace();
    if (myCar()) footSince = 0;
    else if (!footSince) footSince = now;
    else if (now - footSince > 15000) return lose("You left your car.");
    if (flat(mine, route[next]) < 18) {
        if (next + 1 == static_cast<int>(route.size())) return finish(now - goAt);
        ++next; click("SELECT"); showBlips();
    }
    if (now >= thinkAt) { thinkAt = now + 250; think(now, mine); }

    for (int i = next; i < std::min(next + 2, static_cast<int>(route.size())); ++i) {
        const float wide = i == next ? 14.0f : 9.0f, tall = i + 1 == static_cast<int>(route.size()) ? 9.0f : 3.0f;
        g::DRAW_MARKER(1, route[i].x, route[i].y, route[i].z - 1, 0, 0, 0, 0, 0, 0, wide, wide, tall, PINK.r, PINK.g, PINK.b, i == next ? 140 : 60, false, false, 2, false, nullptr, nullptr, false);
    }
    if (!rivals.empty()) hudLine(nth(position()) + " of " + std::to_string(rivals.size() + 1), PINK);
    hudLine("Checkpoint " + std::to_string(next) + " of " + std::to_string(route.size() - 1));
    hudLine("Time " + clockOf(static_cast<int>((now - goAt) / 1000)));
    if (kind == Kind::Trial || kind == Kind::Drag)
        if (best) hudLine("Beat " + clockOf(static_cast<int>(best * total / 1000000)), GREY);
    if (!myCar()) hudLine("Get back in your car.", PINK);
    if (ask(Key::G, "Quit the race")) lose("You quit.");
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Street races";
        p.items = {
            action("Start a race", "Race other drivers over real roads.", [] { begin(Kind::Race); }),
            choice("Other drivers", "How many you race against.", &drivers, {"1", "2", "3", "4", "5"}, [] {}),
            choice("Race length", "Checkpoints in races and time trials.", &length, {"Short", "Medium", "Long"}, [] {}),
            choice("Their cars", "What the other drivers bring.", &carClass, {"Sports", "Super", "Muscle", "Small", "Bikes"}, [] {}),
            choice("Your bet", "Win to collect. Lose it if you don't.", &bet, {"Nothing", "$500", "$2,000", "$10,000", "$50,000"}, [] {}),
            action("Time trial", "Just you against your best pace.", [] { begin(Kind::Trial); }),
            action("Drag race", "One driver, short and straight.", [] { begin(Kind::Drag); }),
            action("Police chase race", "A race that starts with two stars.", [] { begin(Kind::Chase); }),
            action("Best times", "Your best pace for each length.", [] {
                const int s = std::atoi(settingRead("ModRacesPace0").c_str()), m = std::atoi(settingRead("ModRacesPace1").c_str()), l = std::atoi(settingRead("ModRacesPace2").c_str()), d = savedPace("ModRacesDrag");
                if (!s && !m && !l && !d) return toast("No best times yet.");
                const auto show = [](int v) { return v ? clockText(v) : std::string("none"); };
                toast("Per km. Short " + show(s) + ", medium " + show(m) + ", long " + show(l) + ", drag " + show(d) + ".");
            }),
            action("Quit the race", "End it now. Any bet is lost.", [] { if (running) lose("You quit."); else toast("No race is running."); }),
        };
        rememberNumber("ModRacesDrivers", &drivers, 5); rememberNumber("ModRacesLength", &length, 3);
        rememberNumber("ModRacesClass", &carClass, 5); rememberNumber("ModRacesBet", &bet, 5);
    }
    return p;
}
}
const Mod racesMod = {"Street races", "Race other drivers for money, or beat the clock.", In::Fun, page, tick, stop};
