// GTA 6 mode: everyone films everything. Do something wild, bystanders pull out their phones, and it ends up on Yapline.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <iterator>

namespace {                                    // several of these files use the same names
enum Kind { CRASH, SPEED, BOOM, CHASE, JUMP, FIGHT, DANCE, SELFIE, DRIFT, ANIMAL, SUNSET, FANCY, KINDS };
// %p is the area you're in, %c the kind of car. The first line of each has neither, for when a place name is too long.
static constexpr const char *CAPTIONS[KINDS][7] = {
    {"That bumper had a family.", "The %c lost to a wall in %p.", "%p parking level: expert.", "Someone check on that %c.", "Insurance just felt that.", "Still a better driver than my cousin.", "New shape for that car."},
    {"Somebody is very late for brunch.", "That %c just erased %p.", "%p is not a race track. Allegedly.", "I blinked and missed the %c.", "The speed limit is crying.", "My hair moved from here.", "That was a car, I think."},
    {"I only came out for milk.", "Loud noises in %p again.", "%p, what was that.", "My eyebrows are gone.", "Nobody panic. I am filming.", "Best fireworks all year.", "Walking calmly the other way."},
    {"Every cop in town has one friend.", "Half of %p is chasing that %c.", "%p chase. Better than TV.", "They brought the whole station.", "Going the wrong way with confidence.", "Somebody did not pay a ticket.", "Rooting for the car. Sorry, officer."},
    {"Gravity took the day off.", "That %c thinks it is a bird.", "Flying over %p. Casual.", "Ten out of ten on the landing.", "No ramp permit was harmed.", "Flight attendants, take your seats.", "I want whatever those tires have."},
    {"Two grown adults, zero plans.", "%p lunch break entertainment.", "Fist fight in %p. I have snacks.", "Boxing lessons are cheaper.", "He started it. I have the clip.", "Somebody hold my smoothie.", "Very polite for a fist fight."},
    {"Dance like nobody is filming. I am.", "%p has a new dance floor.", "Those moves are new to %p.", "My new favorite street show.", "Full confidence, some rhythm.", "The pavement is now a club.", "Uncle at a wedding energy."},
    {"Woke up like this.", "Hello from %p.", "%p looks good on me.", "Golden me.", "No filter needed.", "Out and about.", "Just checking in."},
    {"Sideways and smiling.", "That %c went sideways in %p.", "%p got a free drift show.", "Those tires are retiring early.", "Smoothest slide all week.", "Steering is optional, apparently.", "The %c is dancing."},
    {"Made a new friend with four legs.", "Local star of %p. Very fluffy.", "Met the real boss of %p.", "The animal got all the likes.", "No treats were promised. Sorry.", "We both posed. One of us sat.", "Ten out of ten, would pet."},
    {"Chasing the sunset.", "%p at sunset. No notes.", "The sky over %p showed off.", "Orange sky, happy me.", "Sun is leaving. I am not ready.", "Free paint job in the sky.", "Golden hour, golden me."},
    {"Not mine. Looks great anyway.", "Spotted a shiny ride in %p.", "%p has expensive taste.", "Me and my future car.", "Wax level: mirror.", "I only touched it with my eyes.", "Saving up. Since forever."}};
static constexpr const char *COMMENTS[] = {"This made my day.", "I was there. It was louder.", "Watched it five times.", "My dog approves.", "How is this real.", "Teach me your ways.",
    "Sending this to my nan.", "The person filming did great.", "Only in this town.", "I need the long version.", "You dropped your calm.", "Ten stars from me.", "That is my street.",
    "I spilled my juice.", "Legend behavior.", "Who let this happen.", "Saving this one.", "Better than my whole week.", "The ending got me.", "Respect from the bus stop.",
    "I tried this. Do not try this.", "Frame it.", "Somebody give them a show.", "My boss is laughing too.", "Instant follow.", "Please post more.", "The sound is perfect.",
    "Clean.", "I can smell the tires.", "Put this in a museum."};
static constexpr const char *CHAT[] = {"hi from the pier", "first", "this stream rules", "do a jump", "my lunch can wait", "go faster", "say hi to my cat", "you look busy",
    "what a view", "turn left, trust me", "drift it", "where is this", "chat is awake", "I brought popcorn", "best part of my day", "waving at you",
    "never stop", "one more", "is that legal", "new here, love it"};
static constexpr const char *WOW[] = {"whoa", "did you see that", "clip it", "no way", "that was huge", "replay please", "my jaw", "do it again"};
static constexpr const char *HATERS[] = {"I unfollowed you twice.", "My goldfish has better clips.", "You peaked last week.", "That jump was average.", "Overrated. Can I get a photo."};
static constexpr const char *TRENDS[] = {"drifting", "animals", "sunsets", "fancy cars"};
static constexpr const char *TREND_HINTS[] = {"Slide a car where people can see.", "Post a selfie next to an animal.", "Post a selfie in the early evening.", "Post a selfie next to a sports car."};
static constexpr const char *KIND_OF_CAR[] = {"compact", "sedan", "SUV", "coupe", "muscle car", "classic", "sports car", "supercar", "bike", "off-roader", "truck", "truck",
    "van", "bicycle", "boat", "helicopter", "plane", "work truck", "patrol car", "army truck", "big rig", "train"};
static constexpr const char *RIVAL = "chase_vega";
static constexpr struct { int at, pay; } RIVALS[] = {{7500, 5000}, {75000, 25000}, {750000, 100000}};
static constexpr const char *BRAGS[] = {"Cute numbers. Call me later.", "I get more views asleep.", "Try harder, rookie. Love you."};
static constexpr struct { const char *text; int pay, seconds, a, b; } DEALS[] = {      // seconds in a car of class a or b. 0: one selfie
    {"Drive a sports car for 1 minute.", 1500, 60, 6, 7}, {"Post a selfie for the sponsor.", 500, 0, 0, 0}, {"Drive a muscle car for 1 minute.", 1500, 60, 4, 4},
    {"Ride a bike for 1 minute.", 1200, 60, 8, 13}};
static constexpr const char *NAMES[] = {"beachbum_lou", "tacotuesday_tia", "grandpa_vlogs", "pier_pigeon", "nightshift_nico", "sunny_marge", "dino_on_wheels", "curbside_kay", "mango_mike", "la_local_77", "bus_stop_bea", "waffle_wes"};
static constexpr const char *FANS[] = {"Big fan. I watch every clip.", "Can you sign my phone case?", "You are shorter in person.", "Do the car thing again.", "My nan follows you."};
static constexpr struct { int at, pay; const char *perk; } MILESTONES[] = {{100, 200, "A first thank you from a sponsor."}, {500, 1000, "Sponsors start offering you deals."},
    {1000, 2500, "Fans walk up to say hello."}, {5000, 10000, "Stream tips double."}, {10000, 25000, "Shop clerks know you and give you a present."},
    {50000, 50000, "A big sponsor check."}, {100000, 100000, "An officer may drop one star for a photo."}, {500000, 150000, "A very big sponsor check."},
    {1000000, 250000, "Everyone in town knows you."}};
static constexpr struct { const char *text; int pay; } DARES[] = {{"Dare: reach 100 mph.", 500}, {"Dare: jump a car.", 800}, {"Dare: get 2 stars, then lose them.", 2000}, {"Dare: drift a car.", 600}};
static const char *const SCENARIO = "WORLD_HUMAN_MOBILE_FILM_SHOCKING";

struct Post { std::string text; int kind, name, views, seed; unsigned long long at; };
struct Filmer { int ped; unsigned long long until; };
static bool on = true, film = true, police = false, fansOn = true, live;
static int followers, viewers, peak, dare, lastLine[KINDS], deal = -1, nextDeal, trendDay = -1, driftTicks;
static bool dareStars;
static std::vector<Post> posts, queued;          // posts: newest first
static std::vector<Filmer> filmers;
static Filmer fan; static bool fanThere;
static unsigned long long nextLook, nextFilm, nextSelfie, nextFan, posing, dancing, liveEnd, lastWild, nextDare, dareEnd, heatAt;
static unsigned long long nextChat, dealDone, nextShop, nextCop;
static std::vector<std::string> chat;
static float lastSpeed; static int airTicks, lastCar;

static std::string count(int n) { return money(n).substr(1); }
static int views(const Post &p) { return static_cast<int>(static_cast<float>(p.views) * (1 - std::pow(0.5f, static_cast<float>(playMs() - p.at) / 45000.0f))); }
static void gain(int n) {
    const int old = followers;
    followers = std::min(followers + n, 10000000);
    settingWrite("ModSocialFollowers", std::to_string(followers));
    for (const auto &m : MILESTONES)
        if (old < m.at && followers >= m.at) { pay(m.pay); bigText(count(m.at) + " followers", "A sponsor paid you " + money(m.pay) + "."); }
    for (const auto &r : RIVALS)
        if (old < r.at && followers >= r.at) { pay(r.pay); bigText(std::string("You passed @") + RIVAL, "His sponsor switched to you. " + money(r.pay) + "."); }
}
static void release(int ped) { if (g::DOES_ENTITY_EXIST(ped) && !g::IS_PED_DEAD_OR_DYING(ped, true)) g::CLEAR_PED_TASKS(ped); }
static void letThemGo() { for (const auto &f : filmers) release(f.ped); filmers.clear(); }
static void unpose() { if (posing) { posing = 0; g::CLEAR_PED_TASKS(me()); } dancing = 0; }
static void endLive() {
    if (!live) return;
    live = false; chat.clear(); activityEnd();
}
static void stop() {
    endLive(); letThemGo(); unpose(); queued.clear(); chat.clear(); deal = -1; dealDone = 0; driftTicks = 0;
    if (fan.ped) { release(fan.ped); fan = {}; }
    heatAt = 0; airTicks = lastCar = 0; lastSpeed = 0;
}

static bool bystander(int ped) {
    return alive(ped) && !isMine(ped) && ped != fan.ped && g::IS_PED_HUMAN(ped) && g::IS_PED_ON_FOOT(ped) && g::GET_PED_TYPE(ped) != 6
        && std::none_of(filmers.begin(), filmers.end(), [&](const Filmer &f) { return f.ped == ped; }) && g::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(ped, me(), 17);
}
static int trend() { return std::clamp(g::GET_CLOCK_DAY_OF_WEEK(), 0, 6) % 4; }
static int carClass(int car) { return std::clamp(g::GET_VEHICLE_CLASS_FROM_NAME(g::GET_ENTITY_MODEL(car)), 0, static_cast<int>(std::size(KIND_OF_CAR)) - 1); }
static std::string area() {
    const Vec3 at = myPlace(); const char *zone = g::GET_NAME_OF_ZONE(at.x, at.y, at.z);
    const char *name = zone ? g::GET_FILENAME_FOR_AUDIO_CONVERSATION(zone) : nullptr;
    return name && *name && std::strcmp(name, "NULL") ? name : "town";
}
static std::string fill(std::string text, const std::string &place) {
    const int car = myCar();
    if (const auto i = text.find("%p"); i != std::string::npos) text.replace(i, 2, place);
    if (const auto i = text.find("%c"); i != std::string::npos) text.replace(i, 2, car ? KIND_OF_CAR[carClass(car)] : "car");
    if (!text.empty()) text[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(text[0])));
    return text;
}
static void publish(int kind, unsigned long long due) {
    int line = dice(7);
    if (line == lastLine[kind]) line = (line + 1) % 7;
    lastLine[kind] = line;
    std::string text = fill(CAPTIONS[kind][line], area());
    if (text.size() > 60) text = CAPTIONS[kind][0];             // the card has to stay under 90 letters
    int reach = static_cast<int>(std::min(5000000LL, (1000LL + dice(20000)) * (1000LL + followers) / 1000));
    const int hot = kind == DRIFT ? 0 : kind >= ANIMAL ? kind - ANIMAL + 1 : -1;
    if (hot == trend() && trendDay != g::GET_CLOCK_DAY_OF_WEEK()) {      // once a day
        trendDay = g::GET_CLOCK_DAY_OF_WEEK(); reach = std::max(reach * 3, 30000); pay(1000);
        bigText(std::string("Trend of the day: ") + TRENDS[hot], "Your post is on top. " + money(1000) + " from Yapline.");
    }
    queued.push_back({text, kind, dice(static_cast<int>(std::size(NAMES))), reach, dice(1000), due});
}
static void chatLine(const char *const *lines, int n) {              // one line into the stream chat
    chat.push_back(std::string(NAMES[dice(static_cast<int>(std::size(NAMES)))]) + "  " + lines[dice(n)]);
    if (chat.size() > 3) chat.erase(chat.begin());
}
// Something wild just happened.
static void wild(int kind) {
    const unsigned long long now = playMs();
    if (live) {
        if (now - lastWild > 3000) { viewers += 15 + dice(40) + viewers / 8; chatLine(WOW, static_cast<int>(std::size(WOW))); }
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
    nextFilm = now + 60000;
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
    if (car && speed > 12 && !g::IS_ENTITY_IN_AIR(car) && std::abs(g::GET_ENTITY_SPEED_VECTOR(car, true).x) > 6) {
        if (++driftTicks == 4) { wild(DRIFT); if (live && dare == 3) dared(); }
    } else driftTicks = 0;
    if (speed >= 44.7f) { wild(SPEED); if (live && dare == 0) dared(); }
    if (g::IS_EXPLOSION_IN_SPHERE(-1, mine.x, mine.y, mine.z, 25)) wild(BOOM);
    if (stars >= 3) wild(CHASE);
    if (!car && g::IS_PED_IN_MELEE_COMBAT(me())) wild(FIGHT);
    if (playMs() < dancing) wild(DANCE);
    if (live && dare == 2) { if (stars >= 2) dareStars = true; else if (!stars && dareStars) dared(); }
}
static void fanTick() {
    const unsigned long long now = playMs();
    static bool hater;
    if (fan.ped) {
        if (!alive(fan.ped) || distanceTo(fan.ped) > 40 || now > fan.until) { release(fan.ped); fan = {}; return; }
        if (!fanThere && distanceTo(fan.ped) < 3) {
            fanThere = true; fan.until = now + 5000;
            g::TASK_TURN_PED_TO_FACE_ENTITY(fan.ped, me(), 4000); gesture(fan.ped, hater ? "gesture_no_way" : "gesture_hello"); say(fan.ped, hater ? "GENERIC_INSULT_MED" : "GENERIC_HI");
            toast(hater ? std::string("Hater: ") + HATERS[dice(static_cast<int>(std::size(HATERS)))] : std::string("Fan: ") + FANS[dice(static_cast<int>(std::size(FANS)))]);
        }
        return;
    }
    if (!fansOn || followers < 1000 || now < nextFan) return;
    if (myCar() || g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID())) return;
    for (int ped : nearbyPeds(20))
        if (bystander(ped)) {
            if (!mayHappen(60)) return;
            nextFan = now + static_cast<unsigned long long>((60000 + dice(60000)) * pace());
            fan = {ped, now + 12000}; fanThere = false; hater = followers >= 2000 && !dice(4);
            g::TASK_GO_TO_ENTITY(ped, me(), 10000, 2.0f, 1.0f, 1073741824.0f, 0);
            break;
        }
}
// Big numbers get you noticed at the counter, and now and then by an officer.
static void known() {
    const unsigned long long now = playMs();
    static unsigned long long next;
    if (!fansOn || followers < 10000 || now < next) return;
    next = now + 2000;
    if (myCar()) return;
    const int stars = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
    if (stars == 1 && followers >= 100000 && now >= nextCop) {
        for (int ped : closestPeds(8))
            if (const int type = g::GET_PED_TYPE(ped); alive(ped) && (type == 6 || type == 27)) {
                nextCop = now + 600000; sixCalm(); say(ped, "GENERIC_HI");
                return toast("The officer follows you. He let it go for a photo.");
            }
    } else if (static int all[256]; !stars && now >= nextShop && followers >= 10000)
        for (int i = 0, n = worldGetAllPeds(all, 256); i < n; ++i)        // the shorter lists leave clerks out
            if (const int ped = all[i]; distanceTo(ped) < 5 && alive(ped) && g::GET_ENTITY_MODEL(ped) == joaat("mp_m_shopkeep_01") && !g::IS_PLAYER_FREE_AIMING_AT_ENTITY(g::PLAYER_ID(), ped)) {
                if (!mayHappen(30)) return;
                nextShop = now + 600000; say(ped, "GENERIC_HI"); pay(200);
                return toast("The clerk knows your clips. A $200 present for a photo.");
            }
}
static int dealPay() { return DEALS[deal].pay * (followers >= 10000 ? 3 : 1); }
static void dealPaid() {
    pay(dealPay()); toast("Deal done. The sponsor paid " + money(dealPay()) + "."); deal = -1;
}
static void dealTick() {
    if (deal < 0 || !DEALS[deal].seconds) return;
    const int car = myCar(), need = DEALS[deal].seconds * 1000;
    const int cls = car ? carClass(car) : -1;
    if ((cls != DEALS[deal].a && cls != DEALS[deal].b) || g::GET_ENTITY_SPEED(car) < 5) return;
    if ((dealDone += 250) >= static_cast<unsigned long long>(need)) dealPaid();
}
static void liveTick() {
    const unsigned long long now = playMs();
    static unsigned long long second;
    if (now >= liveEnd || ask(Key::G, "Quit the stream")) {
        const int fresh = peak / 10, tips = std::min(2000, peak / 2) * (followers >= 5000 ? 2 : 1);
        endLive(); pay(tips); gain(fresh);
        toast("Stream over. " + count(fresh) + " new followers and " + money(tips) + " in tips.");
        return;
    }
    if (now >= second) { second = now + 1000; if (now - lastWild > 8000) viewers = std::max(3, viewers - 1 - viewers / 30); }
    if (dare >= 0 && now > dareEnd) { dare = -1; nextDare = now + 8000; viewers -= viewers / 5; toast("Dare missed. Some viewers left."); }
    if (dare < 0 && now >= nextDare) { dare = dice(4); dareStars = false; dareEnd = now + 60000; }
    const int left = static_cast<int>((liveEnd - now) / 1000);
    hudLine("Live " + clockOf(left) + ", " + count(viewers) + " watching", PINK);
    if (dare >= 0) hudLine(std::string(DARES[dare].text) + " " + money(DARES[dare].pay));
    if (now >= nextChat) { nextChat = now + 2500; chatLine(CHAT, static_cast<int>(std::size(CHAT))); }
    for (const auto &line : chat) hudLine(line, GREY);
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
        fanTick(); known(); dealTick();
        for (size_t i = 0; i < queued.size(); ++i) {
            if (now < queued[i].at) continue;
            Post p = queued[i]; queued.erase(queued.begin() + i--);
            p.at = now;
            posts.insert(posts.begin(), p);
            if (posts.size() > 8) posts.pop_back();
            toast(std::string("Yapline @") + NAMES[p.name] + ": " + p.text);
            const bool crime = p.kind == BOOM || p.kind == CHASE || p.kind == FIGHT || p.kind == CRASH;
            if (police && crime && p.views > 8000 && !dice(3)) heatAt = now + 20000;
            gain(p.views / 100);
        }
        if (heatAt && now >= heatAt) {
            heatAt = 0;
            if (!g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID())) { toast("Someone saw your clip and called it in."); crime(1, true); }
        }
    }
    if (deal >= 0 && DEALS[deal].seconds && dealDone && myCar()) hudBar("Sponsor deal", static_cast<float>(dealDone) / (DEALS[deal].seconds * 1000.0f));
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
    int kind = SELFIE;
    bool animal = false, fancy = false;
    for (int ped : nearbyPeds(8)) animal = animal || (alive(ped) && g::GET_PED_TYPE(ped) == 28);
    for (int car : nearbyCars(8)) { const int cls = carClass(car); fancy = fancy || cls == 5 || cls == 6 || cls == 7; }
    const bool sunset = g::GET_CLOCK_HOURS() >= 17 && g::GET_CLOCK_HOURS() <= 20;
    if (fancy) kind = FANCY;
    if (sunset) kind = SUNSET;
    if (animal) kind = ANIMAL;
    if (trend() == 2 && sunset) kind = SUNSET;
    if (trend() == 3 && fancy) kind = FANCY;          // today's trend wins
    publish(kind, playMs() + 4500);
    if (deal >= 0 && !DEALS[deal].seconds) dealPaid();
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
static void sponsor() {
    if (!needSix() || !ready()) return;
    if (followers < 500) return toast("Sponsors want at least 500 followers.");
    if (deal >= 0) { deal = -1; dealDone = 0; return toast("You dropped the deal."); }
    deal = nextDeal++ % static_cast<int>(std::size(DEALS)); dealDone = 0;
    toast(std::string("Sponsor: ") + DEALS[deal].text + " " + money(dealPay()) + ".");
}
static Page &recent() {
    static Page p, under[8];
    p.title = "Social media / Recent posts";
    p.open = [](Page &q) {
        q.items.clear();
        for (size_t i = 0; i < posts.size() && i < 8; ++i) {
            under[i].title = "Social media / Comments";
            under[i].open = [i](Page &c) {
                c.items.clear();
                if (i >= posts.size()) return;
                const Post &post = posts[i];
                const auto add = [&](const char *who, const char *what) { c.items.push_back(action(std::string("@") + who, what, [] {})); };
                for (const auto &r : RIVALS)
                    if (followers < r.at) { add(RIVAL, BRAGS[post.seed % static_cast<int>(std::size(BRAGS))]); break; }
                for (int n = 0; n < 4; ++n)
                    add(NAMES[(post.seed + n * 5) % static_cast<int>(std::size(NAMES))], COMMENTS[(post.seed + n * 7) % static_cast<int>(std::size(COMMENTS))]);
                c.sel = std::min(c.sel, static_cast<int>(c.items.size()) - 1);
            };
            under[i].open(under[i]);
            Item row = link(std::string("@") + NAMES[posts[i].name], posts[i].text, &under[i]);
            row.tag = count(views(posts[i])) + " views";
            q.items.push_back(row);
        }
        if (q.items.empty()) q.items.push_back(action("No posts yet", "Do something wild where people can see you.", [] {}));
        q.sel = std::min(q.sel, static_cast<int>(q.items.size()) - 1);
    };
    p.open(p);
    return p;
}
static Page &ladder() {
    static Page p;
    p.title = "Social media / Followers";
    p.open = [](Page &q) {
        q.items.clear();
        const auto add = [&](const std::string &name, const std::string &hint, const std::string &tag) {
            Item row = action(name, hint, [] {}); row.tag = tag; q.items.push_back(row);
        };
        add("You", "Posts and streams bring followers.", count(followers));
        for (const auto &r : RIVALS)
            if (followers < r.at || &r == &RIVALS[std::size(RIVALS) - 1]) {
                add(std::string("@") + RIVAL, followers < r.at ? "Your rival. Pass him for a sponsor prize." : "You passed your rival for good.", count(r.at)); break;
            }
        for (const auto &m : MILESTONES) add(count(m.at), m.perk, followers >= m.at ? "Done" : money(m.pay));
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
            link("Recent posts", "Your last 8 posts. Open one for comments.", &recent()),
            link("Followers", "Your goals, rewards and your rival.", &ladder()),
            action("Sponsor deal", "Take a small job for money. Again drops it.", sponsor),
            action("Trend today", "Match it once a day for extra views and cash.", [] { toast(std::string("Trending: ") + TRENDS[trend()] + ". " + TREND_HINTS[trend()]); }),
            toggle("Fans say hello", "With 1,000 followers, people walk up to you.", &fansOn),
            toggle("Police watch posts", "A viral crime clip can get you one star.", &police)};
        p.open = [](Page &q) { q.items[6].tag = count(followers); q.items[8].tag = TRENDS[trend()]; };
    }
    return p;
}
}
const Mod socialMod = {"Social media", "People film you. Get followers and go viral.", In::Six, page, tick, stop};
