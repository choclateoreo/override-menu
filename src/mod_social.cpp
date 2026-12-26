// GTA 6 mode: everyone films everything. Do something wild, bystanders pull out their phones, and it ends up on Yapline.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>

namespace {                                    // several of these files use the same names
enum Kind { CRASH, SPEED, BOOM, CHASE, JUMP, FIGHT, DANCE, SELFIE, KINDS };
static constexpr const char *CAPTIONS[KINDS][6] = {
    {"That bumper had a family.", "Parking level: expert.", "The wall came out of nowhere.", "Insurance just felt that.", "Still a better driver than my cousin.", "New shape for that car."},
    {"Somebody is very late for brunch.", "I blinked and missed the whole car.", "The speed limit is crying.", "Late for something important, I hope.", "My hair moved from here.", "That was a car, I think."},
    {"I only came out for milk.", "Loud noises in the area again.", "My eyebrows are gone.", "Nobody panic. I am filming.", "Best fireworks all year.", "Walking calmly the other way."},
    {"Every cop in town has one friend.", "This chase is better than TV.", "They brought the whole station.", "Going the wrong way with confidence.", "Somebody did not pay a ticket.", "Rooting for the car. Sorry, officer."},
    {"Gravity took the day off.", "That car thinks it is a bird.", "Ten out of ten on the landing.", "No ramp permit was harmed.", "Flight attendants, take your seats.", "I want whatever those tires have."},
    {"Two grown adults, zero plans.", "Boxing lessons are cheaper.", "He started it. I have the clip.", "Lunch break entertainment.", "Somebody hold my smoothie.", "Very polite for a fist fight."},
    {"Dance like nobody is filming. I am.", "Those moves are not legal here.", "My new favorite street show.", "Full confidence, some rhythm.", "The pavement is now a club.", "Uncle at a wedding energy."},
    {"Woke up like this.", "Golden hour, golden me.", "No filter needed.", "Out and about.", "The city looks good on me.", "Just checking in."}};
static constexpr const char *NAMES[] = {"beachbum_lou", "tacotuesday_tia", "grandpa_vlogs", "pier_pigeon", "nightshift_nico", "sunny_marge", "dino_on_wheels", "curbside_kay", "mango_mike", "la_local_77", "bus_stop_bea", "waffle_wes"};
static constexpr const char *FANS[] = {"Big fan. I watch every clip.", "Can you sign my phone case?", "You are shorter in person.", "Do the car thing again.", "My nan follows you."};
static constexpr struct { int at, pay; } MILESTONES[] = {{100, 200}, {500, 1000}, {1000, 2500}, {5000, 10000}, {10000, 25000}, {50000, 50000}, {100000, 100000}, {500000, 150000}, {1000000, 250000}};
static constexpr struct { const char *text; int pay; } DARES[] = {{"Dare: reach 100 mph.", 500}, {"Dare: jump a car.", 800}, {"Dare: get 2 stars, then lose them.", 2000}};
static const char *const SCENARIO = "WORLD_HUMAN_MOBILE_FILM_SHOCKING";

struct Post { int kind, line, name, views, shown; unsigned long long at; };
struct Filmer { int ped; unsigned long long until; };
static bool on = true, film = true, police = false, fansOn = true, live;
static int followers, viewers, peak, dare, lastLine[KINDS];
static bool dareStars;
static std::vector<Post> posts, queued;          // posts: newest first
static std::vector<Filmer> filmers;
static Filmer fan; static bool fanThere;
static unsigned long long nextLook, nextFilm, nextSelfie, nextFan, posing, dancing, liveEnd, lastWild, nextDare, dareEnd, heatAt;
static float lastSpeed; static int airTicks, lastCar;

static std::string count(int n) { return money(n).substr(1); }
static int views(const Post &p) { return static_cast<int>(static_cast<float>(p.views) * (1 - std::pow(0.5f, static_cast<float>(playMs() - p.at) / 45000.0f))); }
static void gain(int n) {
    const int old = followers;
    followers = std::min(followers + n, 10000000);
    settingWrite("ModSocialFollowers", std::to_string(followers));
    for (const auto &m : MILESTONES)
        if (old < m.at && followers >= m.at) { pay(m.pay); bigText(count(m.at) + " followers", "A sponsor paid you " + money(m.pay) + "."); }
}
static void release(int ped) { if (g::DOES_ENTITY_EXIST(ped) && !g::IS_PED_DEAD_OR_DYING(ped, true)) g::CLEAR_PED_TASKS(ped); }
static void letThemGo() { for (const auto &f : filmers) release(f.ped); filmers.clear(); }
static void unpose() { if (posing) { posing = 0; g::CLEAR_PED_TASKS(me()); } dancing = 0; }
static void endLive() {
    if (!live) return;
    live = false; activityEnd();
}
static void stop() {
    endLive(); letThemGo(); unpose(); queued.clear();
    if (fan.ped) { release(fan.ped); fan = {}; }
    heatAt = 0; airTicks = lastCar = 0; lastSpeed = 0;
}

static bool bystander(int ped) {
    return alive(ped) && !isMine(ped) && ped != fan.ped && g::IS_PED_HUMAN(ped) && g::IS_PED_ON_FOOT(ped) && g::GET_PED_TYPE(ped) != 6
        && std::none_of(filmers.begin(), filmers.end(), [&](const Filmer &f) { return f.ped == ped; }) && g::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(ped, me(), 17);
}
static void publish(int kind, unsigned long long due) {
    int line = dice(6);
    if (line == lastLine[kind]) line = (line + 1) % 6;
    lastLine[kind] = line;
    const int reach = static_cast<int>(std::min(5000000LL, (1000LL + dice(20000)) * (1000LL + followers) / 1000));
    queued.push_back({kind, line, dice(static_cast<int>(std::size(NAMES))), reach, 0, due});
}
// Something wild just happened.
static void wild(int kind) {
    const unsigned long long now = playMs();
    if (live) {
        if (now - lastWild > 3000) viewers += 15 + dice(40) + viewers / 8;
        peak = std::max(peak, viewers = std::min(viewers, 2000000)); lastWild = now;
    }
    if (!film || now < nextFilm) return;
    const Vec3 mine = myPlace();
    for (int ped : nearbyPeds(30)) {
        if (filmers.size() >= 4) break;
        if (!bystander(ped)) continue;
        const Vec3 at = g::GET_ENTITY_COORDS(ped, false);
        g::SET_ENTITY_HEADING(ped, std::atan2(at.x - mine.x, mine.y - at.y) * 57.29578f);
        g::TASK_START_SCENARIO_IN_PLACE(ped, SCENARIO, 0, true);
        filmers.push_back({ped, now + 8000 + dice(3000)});
    }
    if (filmers.empty()) return;
    nextFilm = now + 20000;
    publish(kind, now + 7000 + dice(5000));
}
static void dared() {
    pay(DARES[dare].pay); toast("Dare done. Viewers sent you " + money(DARES[dare].pay) + ".");
    viewers += 100 + viewers / 4; peak = std::max(peak, viewers);
    dare = -1; nextDare = playMs() + 8000;
}
// Four times a second: what are you up to?
static void look() {
    const int car = myCar(), stars = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
    const float speed = car ? g::GET_ENTITY_SPEED(car) : 0;
    const Vec3 mine = myPlace();
    if (car != lastCar) { lastCar = car; lastSpeed = speed; airTicks = 0; }
    if (car && lastSpeed - speed > 12 && g::HAS_ENTITY_COLLIDED_WITH_ANYTHING(car)) wild(CRASH);
    lastSpeed = speed;
    if (car && g::IS_ENTITY_IN_AIR(car) && speed > 10 && !g::IS_PED_IN_ANY_PLANE(me()) && !g::IS_PED_IN_ANY_HELI(me())) {
        if (++airTicks == 4) { wild(JUMP); if (live && dare == 1) dared(); }
    } else airTicks = 0;
    if (speed >= 44.7f) { wild(SPEED); if (live && dare == 0) dared(); }
    if (g::IS_EXPLOSION_IN_SPHERE(-1, mine.x, mine.y, mine.z, 25)) wild(BOOM);
    if (stars >= 3) wild(CHASE);
    if (!car && g::IS_PED_IN_MELEE_COMBAT(me())) wild(FIGHT);
    if (playMs() < dancing) wild(DANCE);
    if (live && dare == 2) { if (stars >= 2) dareStars = true; else if (!stars && dareStars) dared(); }
}
static void fanTick() {
    const unsigned long long now = playMs();
    if (fan.ped) {
        if (!alive(fan.ped) || distanceTo(fan.ped) > 40 || now > fan.until) { release(fan.ped); fan = {}; return; }
        if (!fanThere && distanceTo(fan.ped) < 3) {
            fanThere = true; fan.until = now + 5000;
            g::TASK_TURN_PED_TO_FACE_ENTITY(fan.ped, me(), 4000); gesture(fan.ped, "gesture_hello"); say(fan.ped, "GENERIC_HI");
            toast(std::string("Fan: ") + FANS[dice(static_cast<int>(std::size(FANS)))]);
        }
        return;
    }
    if (!fansOn || followers < 1000 || now < nextFan) return;
    nextFan = now + 45000 + dice(45000);
    if (myCar() || g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID())) return;
    for (int ped : nearbyPeds(20))
        if (bystander(ped)) {
            fan = {ped, now + 12000}; fanThere = false;
            g::TASK_GO_TO_ENTITY(ped, me(), 10000, 2.0f, 1.0f, 1073741824.0f, 0);
            break;
        }
}
static void liveTick() {
    const unsigned long long now = playMs();
    static unsigned long long second;
    if (now >= liveEnd || ask(Key::G, "Quit the stream")) {
        const int fresh = peak / 10, tips = std::min(2000, peak / 2);
        endLive(); pay(tips); gain(fresh);
        toast("Stream over. " + count(fresh) + " new followers and " + money(tips) + " in tips.");
        return;
    }
    if (now >= second) { second = now + 1000; if (now - lastWild > 8000) viewers = std::max(3, viewers - 1 - viewers / 30); }
    if (dare >= 0 && now > dareEnd) { dare = -1; nextDare = now + 8000; viewers -= viewers / 5; toast("Dare missed. Some viewers left."); }
    if (dare < 0 && now >= nextDare) { dare = dice(3); dareStars = false; dareEnd = now + 60000; }
    const int left = static_cast<int>((liveEnd - now) / 1000);
    hudLine("Live " + clockOf(left) + ", " + count(viewers) + " watching", PINK);
    if (dare >= 0) hudLine(std::string(DARES[dare].text) + " " + money(DARES[dare].pay));
}
static void tick() {
    if (!on) { if (posing || live || fan.ped || !filmers.empty() || !queued.empty()) stop(); return; }
    const unsigned long long now = playMs();
    if (posing && now > posing) unpose();
    if (now >= nextLook) {
        nextLook = now + 250;
        if (film || live) look();
        std::erase_if(filmers, [&](const Filmer &f) {
            const bool done = now > f.until || !film || !alive(f.ped) || distanceTo(f.ped) > 60;
            if (done) release(f.ped);
            return done;
        });
        fanTick();
        for (size_t i = 0; i < queued.size(); ++i) {
            if (now < queued[i].at) continue;
            Post p = queued[i]; queued.erase(queued.begin() + i--);
            p.at = now;
            posts.insert(posts.begin(), p);
            if (posts.size() > 8) posts.pop_back();
            toast(std::string("Yapline @") + NAMES[p.name] + ": " + CAPTIONS[p.kind][p.line]);
            const bool crime = p.kind == BOOM || p.kind == CHASE || p.kind == FIGHT || p.kind == CRASH;
            if (police && crime && p.views > 8000 && !dice(3)) heatAt = now + 20000;
            gain(p.views / 100);
        }
        for (auto &p : posts)
            if (const int v = views(p); p.shown < 10000 && v >= 10000) { p.shown = 10000; toast("Your clip passed 10,000 views."); }
        if (heatAt && now >= heatAt) {
            heatAt = 0;
            if (!g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID())) { toast("Someone saw your clip and called it in."); crime(1, true); }
        }
    }
    if (live) liveTick();
}

static bool ready() {
    if (!on) toast("Turn on phones and posts first.");
    else return true;
    return false;
}
static void goLive() {
    if (!needSix()) return;
    if (!ready()) return;
    if (live) return toast("You are already live.");
    if (!activityStart("Live stream", endLive)) return;
    live = true; viewers = peak = 20 + followers / 50; dare = -1;
    liveEnd = playMs() + 180000; nextDare = playMs() + 5000; lastWild = playMs();
}
static void selfie() {
    if (!needSix()) return;
    if (!ready()) return;
    if (myCar()) return toast("Get out of the car first.");
    if (playMs() < nextSelfie) return toast("Wait a bit before the next selfie.");
    nextSelfie = playMs() + 60000;
    unpose(); g::TASK_START_SCENARIO_IN_PLACE(me(), "WORLD_HUMAN_TOURIST_MOBILE", 0, true); posing = playMs() + 4000;
    publish(SELFIE, playMs() + 4500);
}
static void dance() {
    if (!needSix()) return;
    if (!ready()) return;
    if (myCar()) return toast("Get out of the car first.");
    if (!loadAnim("anim@mp_player_intcelebrationmale@uncle_disco")) return;
    if (!sixIsOn() || !on || myCar()) return;    // loading ran frames
    unpose();
    if (play(me(), "anim@mp_player_intcelebrationmale@uncle_disco", "uncle_disco", 1, 8000)) posing = dancing = playMs() + 8000;
}
static Page &recent() {
    static Page p;
    p.title = "Social media / Recent posts";
    p.open = [](Page &q) {
        q.items.clear();
        for (const auto &post : posts) {
            Item row = action(std::string("@") + NAMES[post.name], CAPTIONS[post.kind][post.line], [] {});
            row.tag = count(views(post)) + " views";
            q.items.push_back(row);
        }
        if (q.items.empty()) q.items.push_back(action("No posts yet", "Do something wild where people can see you.", [] {}));
        q.sel = std::min(q.sel, static_cast<int>(q.items.size()) - 1);
    };
    p.open(p);
    return p;
}
static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Social media";
        followers = std::clamp(std::atoi(settingRead("ModSocialFollowers").c_str()), 0, 10000000);
        remember("ModSocialOn", &on, true); remember("ModSocialFilm", &film, true); remember("ModSocialFans", &fansOn, true);
        remember("ModSocialPolice", &police);
        p.items = {toggle("Phones and posts", "Wild moments get filmed and posted.", &on),
            toggle("People can film you", "Bystanders pull out phones when they see you.", &film),
            action("Go live", "Stream for 3 minutes. Stay wild and take dares.", goLive),
            action("Post a selfie", "Strike a pose and share it.", selfie),
            action("Dance", "A little street show.", dance),
            link("Recent posts", "Your last 8 posts and their views.", &recent()),
            action("Followers", "Sponsors pay when you reach milestones.", [] { toast("You have " + count(followers) + " followers."); }),
            toggle("Fans say hello", "With 1,000 followers, people walk up to you.", &fansOn),
            toggle("Police watch posts", "A viral crime clip can get you one star.", &police)};
        p.open = [](Page &q) { q.items[6].tag = count(followers); };
    }
    return p;
}
}
const Mod socialMod = {"Social media", "People film you. Get followers and go viral.", In::Six, page, tick, stop};
