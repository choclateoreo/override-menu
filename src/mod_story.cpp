// Missions: Short crime stories with your partner.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>

namespace {                                    // several of these files use the same names
// Go: get there. Get: get in a car. Drop: bring that car there. Tail and Chase: the other car drives from `at` to `to`.
// Scare, Fight, Guard: n people attack. Meet: reach your friend. Grab: press E. Hold: stay near. Lose: the police. Pick: E or R.
enum K { Go, Get, Drop, Tail, Chase, Scare, Fight, Guard, Meet, Grab, Hold, Lose, Pick };
struct Spot { float x, y, z; };
struct Step { K k; const char *goal, *line; Spot at{}, to{}; int n = 0; const char *model = nullptr; int only = 0; };
static constexpr Spot BEACH{-1180.5f, -1502.5f, 4.4f}, MIRROR{1184, -648.2f, 62.2f}, SHOP{-47, -1757, 29.4f}, PAWN{182, -1319, 29.3f}, MARINA{-795, -1500, 1.6f},
    BERTH{-827.5f, -1494, 0.4f}, SEA{-121.8f, -2991.2f, 0.4f}, CANAL{-705, -915, 19.2f}, DOCK{189.5f, -3045.8f, 5.9f}, LOT{-60.8f, -1107.8f, 26.4f},
    AIRPORT{-1035, -2724, 20.2f}, GARAGE{722.2f, -1089, 22.2f}, HILLS{-180, 509.8f, 136.1f}, SHED{132.8f, -3088.5f, 5.9f}, SANDY{1949.5f, 3731.5f, 32.3f};

static const Step C1[] = {
    {Go, "Get to the beach lot", "Rook here. New hire? A man in a grey sedan owes me. See where he sleeps.", BEACH},
    {Tail, "Follow the grey car, not too close", "That's him. He checks mirrors like he's paid to.", BEACH, MIRROR, 0, "tailgater"},
    {Grab, "Take the envelope", "He left it in his mailbox. Banking, the old way.", MIRROR}};
static const Step C2[] = {
    {Go, "Get to the corner store", "A loan shark is leaning on my grocer. I like that grocer.", SHOP},
    {Scare, "Scare off the goons", "Three of them. Loud is fine, they scare easily.", SHOP, {}, 3, "g_m_y_mexgoon_01"},
    {Grab, "Take their ledger", "Grab the book. No book, no debt. That's law, roughly.", SHOP},
    {Go, "Get the ledger to the pawn shop", "Bring it to my friend at the pawn shop. He loves fiction.", PAWN}};
static const Step C3[] = {
    {Go, "Get to the marina", "I need a boat. Mine is at the bottom of a lagoon.", MARINA},
    {Get, "Get in the boat", "That one. The owner is on vacation, sort of.", BERTH, {}, 0, "dinghy"},
    {Lose, "Outrun the coast guard", "Coast guard. They take boats very personally.", {}, {}, 3},
    {Drop, "Bring the boat to the port", "Nice. Park it by the port, I know a guy with paint.", SEA}};
static const Step C4[] = {
    {Go, "Get to the pawn shop", "My watch is in that pawn shop. Get me paid, one way or another.", PAWN},
    {Pick, "Haggle or grab the case", "Your call. I only judge afterwards.", PAWN},
    {Hold, "Stay close while he counts", "Haggling. Look bored. Bored people get more.", PAWN, {}, 15, nullptr, 1},
    {Grab, "Take the cash", "He folded. Take it before he unfolds.", PAWN, {}, 0, nullptr, 1},
    {Grab, "Grab the case", "Subtle. Very subtle.", PAWN, {}, 0, nullptr, 2},
    {Lose, "Lose the police", "He had a button under the counter. Of course he did.", {}, {}, 2, nullptr, 2},
    {Go, "Get to the drop by the canal", "Meet my courier. She only takes exact change.", CANAL}};
static const Step C5[] = {
    {Go, "Get to the docks", "Silas wants to trade at the docks. Silas has never lied. Twice.", DOCK},
    {Hold, "Wait for Silas", "He's late. Honest people are never this late.", DOCK, {}, 10},
    {Fight, "Take out Silas's crew", "Surprise. It's a double cross. Stay behind something.", DOCK, {}, 6, "g_m_m_armboss_01"},
    {Grab, "Take the bag", "He won't need that bag. Take it.", DOCK},
    {Lose, "Lose the police", "Someone called it in. Probably Silas. Rude.", {}, {}, 2},
    {Go, "Get to the corner store", "My grocer will hide it behind the pickles.", SHOP}};
static const Step C6[] = {
    {Go, "Get to the car lot", "Silas is moving my money in a van. It leaves any minute.", LOT},
    {Chase, "Stop the van, stay right on it", "There it goes. Get on its bumper and stay there.", LOT, AIRPORT, 0, "burrito3"},
    {Get, "Get in the van", "He gave up. Take the whole van, it's faster than counting."},
    {Drop, "Bring the van to the garage", "Garage on the east side. Drive like you own it.", GARAGE}};
static const Step C7[] = {
    {Go, "Get to the party in the hills", "My cousin Nico is at a party. Nico is bad at parties.", HILLS},
    {Meet, "Find Nico", "Green shirt, talking too much. Can't miss him.", HILLS, {}, 0, "a_m_y_hipster_01"},
    {Guard, "Keep Nico safe", "He told them whose cousin he is. Here they come.", HILLS, {}, 3, "g_m_y_mexgoon_01"},
    {Guard, "Keep Nico safe, more are coming", "He did it again. More friends of Silas.", HILLS, {}, 4, "g_m_m_armboss_01"},
    {Go, "Get to the beach lot", "Nico has a ride home. Meet me at the beach and breathe.", BEACH}};
static const Step C8[] = {
    {Go, "Get to Silas's warehouse", "Last one. Everything he took is in that shed.", SHED},
    {Pick, "Go in loud or go in quiet", "Front door or back lock. Both end with us rich.", SHED},
    {Fight, "Clear out the warehouse", "Loud it is. My favorite of the two.", SHED, {}, 8, "g_m_m_armboss_01", 1},
    {Hold, "Stay at the lock while it gives", "Quiet. Don't sneeze, the lock is sensitive.", SHED, {}, 20, nullptr, 2},
    {Fight, "Take out the night watch", "Two night guards. So close to quiet.", SHED, {}, 2, "g_m_y_mexgoon_01", 2},
    {Grab, "Take the money", "There it is. Don't stare, lift.", SHED},
    {Get, "Get in the getaway van", "Van's out front. I paid for it, even.", SHED, {}, 0, "burrito3"},
    {Lose, "Lose the police", "Every cop in town. Make them tired.", {}, {}, 4},
    {Drop, "Bring the van to Sandy Shores", "Far out in the desert. Nobody looks at anything out there.", SANDY}};

static constexpr struct Chapter { const char *name; const Step *step; int count, pay, par; } CH[] = {
#define CHAP(name, s, pay, par) {name, s, static_cast<int>(std::size(s)), pay, par}
    CHAP("Small print", C1, 8000, 300), CHAP("Late fees", C2, 12000, 240), CHAP("Borrowed boat", C3, 20000, 300), CHAP("Pawn and order", C4, 28000, 240),
    CHAP("Double cross", C5, 45000, 420), CHAP("Special delivery", C6, 60000, 360), CHAP("Plus one", C7, 75000, 420), CHAP("The last one", C8, 150000, 720)};
constexpr int CHAPTERS = static_cast<int>(std::size(CH));

static Stuff stuff; static std::vector<int> foes;
static int chap, step, saved, choice_, retries, hurt, health, car, other, friend_, goalBlip, turn, replay;
static bool running, entered, spawned;
static unsigned long long began, retryUntil, looked, last;
static float held_;                            // seconds gathered by Hold, Chase and Tail

static Vec3 at(const Spot &s) { return vec(s.x, s.y, s.z); }
static std::string done() { std::string d = settingRead("ModStoryDone"); d.resize(CHAPTERS, '0'); for (char &c : d) if (c < '0' || c > '5') c = '0'; return d; }
static int nextChapter() { const auto i = done().find('0'); return i == std::string::npos ? CHAPTERS : static_cast<int>(i); }

static void clean() {
    ++turn;
    if (friend_ && g::DOES_ENTITY_EXIST(friend_)) g::REMOVE_PED_FROM_GROUP(friend_);
    stuff.clear(); foes.clear(); car = other = friend_ = goalBlip = 0;
}
static void stop() {
    if (running) {
        running = false; clean();
        const bool died = g::IS_PLAYER_DEAD(g::PLAYER_ID());
        retryUntil = died ? playMs() + 60000 : 0;
        if (!died) toast("You left the mission.");
    } else if (!g::IS_PLAYER_DEAD(g::PLAYER_ID())) retryUntil = 0;
}
static void fail(const char *why) {
    running = false; clean(); activityEnd();
    retryUntil = playMs() + 60000;
    bigText("Mission failed", why);
}
static void start(int c, int from) {
    if (!needSix() || !activityStart(CH[c].name, stop)) return;
    clean();
    if (from == 0) { began = playMs(); retries = hurt = choice_ = 0; } else ++retries;
    chap = c; step = saved = from; running = true; entered = false; retryUntil = 0; health = 0;
    if (from > 0) {                            // back to where you were when this part began
        const Step &b = CH[c].step[from - 1];
        Vec3 road = at(b.to.x ? b.to : b.at.x ? b.at : CH[c].step[from].at); float h = 0;
        roadNear(road, &road, &h);
        g::SET_ENTITY_COORDS_NO_OFFSET(me(), road.x, road.y, road.z + 1, false, false, false);
    }
}
static void win() {
    const int seconds = static_cast<int>((playMs() - began) / 1000);
    const int rating = 2 + (seconds <= CH[chap].par) + (hurt < 100) + (retries == 0);
    std::string d = done();
    const bool first = d[chap] == '0';
    const int cash = CH[chap].pay * (5 + rating) / 10 / (first ? 1 : 5);
    d[chap] = std::max(d[chap], static_cast<char>('0' + rating));
    settingWrite("ModStoryDone", d);
    running = false; clean(); activityEnd();
    bigText("Mission passed", std::to_string(rating) + " of 5 stars in " + clockOf(seconds) + (pay(cash) ? ", " + money(cash) : std::string()), 6000);
}
static void next() {
    held_ = 0; entered = false;
    if (goalBlip) stuff.unblip(goalBlip);
    goalBlip = 0;
    for (++step; step < CH[chap].count && CH[chap].step[step].only && CH[chap].step[step].only != choice_; ++step) {}
    if (step >= CH[chap].count) win();
}

// People only appear once you're close, so there's ground under them. False when the mission ended meanwhile.
static bool attackers(const Step &s) {
    for (int p : foes) stuff.drop(p);
    foes.clear();
    const int mine = turn;
    for (int i = 0; i < s.n; ++i) {
        const float a = i * 6.283f / s.n;
        Vec3 spot = vec(s.at.x + std::sin(a) * 9, s.at.y + std::cos(a) * 9, s.at.z);
        Vec3 safe; if (g::GET_SAFE_COORD_FOR_PED(spot.x, spot.y, spot.z, true, &safe, 16)) spot = safe;
        const int p = stuff.ped(s.model, spot);
        if (mine != turn) { stuff.clear(); return false; }
        if (!p) continue;
        g::GIVE_WEAPON_TO_PED(p, joaat(s.k == Scare || (s.k == Guard && s.n < 4) ? "weapon_bat" : "weapon_pistol"), 200, false, true);
        g::SET_PED_ACCURACY(p, 12);
        g::TASK_COMBAT_PED(p, s.k == Guard && i % 2 == 0 && friend_ ? friend_ : me(), 0, 16);
        stuff.blipOn(p, 1, 1, "Enemy"); foes.push_back(p);
    }
    return true;
}
static void enter(const Step &s) {
    entered = true; spawned = false; held_ = 0; last = playMs();
    if (s.k == Go || (s.k == Get && s.model)) saved = step;     // a car you took over is gone on a retry
    toast(s.line);
    const int mine = turn;
    if ((s.k == Get && s.model) || s.k == Tail || s.k == Chase) {
        Vec3 where = at(s.at); float h = 0;
        if (s.k != Get) { roadNear(where, &where, &h); where = vec(where.x, where.y + 25, where.z); }     // a little ahead of you
        stuff.drop(car); car = 0;
        const int made = stuff.car(s.model, where, h);
        if (mine != turn) return stuff.clear();
        if (!made) return fail("The car did not show up.");
        if (s.k == Get) { car = made; goalBlip = stuff.blipOn(car, 1, 8, s.goal); return; }
        other = made;
        const int driver = stuff.ped("g_m_m_armboss_01", where);
        if (mine != turn) return stuff.clear();
        if (!driver) return fail("The driver did not show up.");
        g::SET_PED_INTO_VEHICLE(driver, other, -1);
        g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(driver, true);
        g::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(driver, other, s.to.x, s.to.y, s.to.z, s.k == Tail ? 13.0f : 24.0f, s.k == Tail ? 786603 : 786468, 8.0f);
        friend_ = driver;
        goalBlip = stuff.blipOn(other, 1, s.k == Tail ? 8 : 1, "Target");
    } else if (s.k == Get) goalBlip = stuff.blipOn(car, 1, 8, s.goal);
    else if (s.k == Lose) crime(s.n, true);
    else if (s.at.x) goalBlip = stuff.blip(at(s.at), 1, 8, s.goal, true);
}
static void mark(Vec3 v, float wide) { g::DRAW_MARKER(1, v.x, v.y, v.z - 1, 0, 0, 0, 0, 0, 0, wide, wide, 0.6f, PINK.r, PINK.g, PINK.b, 150, false, false, 2, false, nullptr, nullptr, false); }
// The car you caught becomes yours and its driver runs.
static void caught() {
    if (alive(friend_)) { g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(friend_, false); g::TASK_SMART_FLEE_PED(friend_, me(), 200, -1, false, false); }
    stuff.letGo(friend_); friend_ = 0;
    g::SET_VEHICLE_FORWARD_SPEED(other, 0);
    car = other; other = 0;
    next();
}
static void offer() {
    if (playMs() > retryUntil) { retryUntil = 0; return; }
    hudLine("Mission failed", GREY);
    if (ask(Key::E, "Retry the mission")) start(chap, saved);
    else if (ask(Key::G, "Leave it")) retryUntil = 0;
}
static void tick() {
    if (!running) { if (retryUntil) offer(); return; }
    const Step &s = CH[chap].step[step];
    if (!entered) return enter(s);
    const unsigned long long now = playMs();
    const float dt = std::min((now - last) / 1000.0f, 0.1f); last = now;
    hudLine(s.goal, PINK);
    const Vec3 m = myPlace();
    if ((s.k == Get || s.k == Drop) && (!car || !g::DOES_ENTITY_EXIST(car) || g::IS_ENTITY_DEAD(car, false))) return fail("Your ride is gone.");
    if (now - looked >= 250) {
        looked = now;
        const int hp = g::GET_ENTITY_HEALTH(me());
        if (hp < health) hurt += health - hp;
        health = hp;
    }
    const float far = s.at.x ? std::hypot(m.x - s.at.x, m.y - s.at.y) : 0;
    switch (s.k) {
    case Go:
        if (far < 80) mark(at(s.at), 6);
        if (far < 8) next();
        break;
    case Get:
        if (myCar() == car) next();
        break;
    case Drop:
        if (far < 100) mark(at(s.at), 12);
        if (myCar() != car) hudLine("Get back in your ride", WHITE);
        else if (far < 15) next();
        break;
    case Tail:
    case Chase: {
        if (!g::DOES_ENTITY_EXIST(other) || (s.k == Tail && !alive(friend_))) return fail("The target is gone.");
        const Vec3 it = g::GET_ENTITY_COORDS(other, false);
        const float gap = apart(m, it), left = std::hypot(it.x - s.to.x, it.y - s.to.y);
        if (s.k == Tail) {
            if (left < 30) return next();                      // the car stays parked until the mission ends
            held_ = std::max(0.0f, held_ + (gap < 14 ? dt : -dt));
            hudBar("He notices", held_ / 4);
            if (held_ >= 4) return fail("He saw you.");
            if (gap > 150) return fail("You lost him.");
            if (gap > 90) hudLine("You are losing him", WHITE);
        } else {
            held_ = std::max(0.0f, held_ + (gap < 14 ? dt : -dt / 2));
            hudBar("Force him over", held_ / 6);
            if (held_ >= 6 || !alive(friend_)) return caught();
            if (left < 40) return fail("The van made it to the airport.");
            if (gap > 300) return fail("You lost the van.");
        }
        break;
    }
    case Meet:
        if (!spawned && far < 150) {
            spawned = true;
            const int mine = turn, p = stuff.ped(s.model, at(s.at));
            if (mine != turn) return stuff.clear();
            if (!p) return fail("Nico did not show up.");
            friend_ = p;
            g::SET_PED_RELATIONSHIP_GROUP_HASH(p, joaat("PLAYER"));
            stuff.blipOn(p, 1, 3, "Nico");
        }
        if (spawned && far < 6) next();
        break;
    case Scare:
    case Fight:
    case Guard: {
        if (s.k == Guard && !alive(friend_)) return fail("Nico got hurt.");
        if (!spawned) {
            if (far < 120) { spawned = true; attackers(s); }
            return;
        }
        int left = 0;
        for (int &p : foes) {
            if (!p || !alive(p)) continue;
            if (s.k == Scare && (g::GET_ENTITY_HEALTH(p) < 160 || (g::IS_PED_SHOOTING(me()) && distanceTo(p) < 30))) {
                g::TASK_SMART_FLEE_PED(p, me(), 200, -1, false, false); stuff.letGo(p); p = 0; continue;
            }
            ++left;
        }
        hudLine(std::to_string(left) + " left");
        if (!left) return next();
        if (far > 200) return fail(s.k == Guard ? "You left Nico alone." : "You ran off.");
        break;
    }
    case Grab:
        if (far < 30) mark(at(s.at), 1.5f);
        if (far < 3 && !myCar() && ask(Key::E, s.goal)) next();
        break;
    case Hold:
        mark(at(s.at), 10);
        if (far < 12) held_ += dt; else if (far > 120) return fail("You walked off.");
        hudBar(far < 12 ? "Waiting" : "Get back", held_ / s.n);
        if (held_ >= s.n) next();
        break;
    case Lose:
        if (!g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID())) next();
        break;
    case Pick: {
        if (far > 15) { mark(at(s.at), 6); break; }
        const bool pawn = chap == 3;
        if (ask(Key::E, pawn ? "Haggle" : "Go in loud")) { choice_ = 1; next(); }
        else if (ask(Key::R, pawn ? "Grab the case" : "Go in quiet")) { choice_ = 2; next(); }
        break;
    }
    }
}
static void playNext() {
    const int c = nextChapter();
    if (c == CHAPTERS) return toast("Story done. Replay any mission from the list.");
    start(c, 0);
}
static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Missions";
        std::vector<std::string> names;
        for (const Chapter &c : CH) names.push_back(c.name);
        p.items = {
            action("Next mission", "Rook calls with the next job.", playNext),
            choice("Replay a mission", "Play a passed one again for less money.", &replay, names, [] {
                if (replay > nextChapter()) return toast("Pass the mission before it first.");
                start(replay, 0);
            }, true),
            action("Retry from checkpoint", "Start the part you're on again.", [] {
                if (running || retryUntil) start(chap, saved);
                else toast("There is nothing to retry.");
            }),
            action("Story progress", "Missions passed and your stars.", [] {
                const std::string d = done(); int passed = 0, sum = 0;
                for (char c : d) if (c > '0') { ++passed; sum += c - '0'; }
                toast(std::to_string(passed) + " of 8 missions passed, " + std::to_string(sum) + " of 40 stars.");
            }),
            action("Quit the mission", "Stop the story job you're on.", [] {
                if (!running && !retryUntil) return toast("No mission is running.");
                const bool was = running;
                stop(); retryUntil = 0;
                if (was) activityEnd();
            }),
        };
    }
    return p;
}
}
const Mod storyMod = {"Missions", "Short crime stories with your partner.", In::Six, page, tick, stop};
