// Wildlife: animals that notice you, a dog of your own, hunting with tracks, sharks and a photo list.
#include "mods.h"
#include "natives.h"
#include <cmath>
#include <cstring>
#include <map>

namespace {                                    // several of these files use the same names
enum Home { City, Night, Beach, Sea, Wild, WildNight };
struct Kind { const char *model, *name; int pay, rare; const char *where; };    // pay: clean kill on a hunting trip
static constexpr Kind PHOTOS[] = {{"a_c_deer", "deer", 600, 0, "wild hills"}, {"a_c_boar", "boar", 800, 1, "wild hills"}, {"a_c_coyote", "coyote", 700, 0, "wild nights"},
    {"a_c_mtlion", "cougar", 1500, 2, "wild nights"}, {"a_c_rabbit_01", "rabbit", 250, 0, "open country"}, {"a_c_cow", "cow", 0, 0, "farm country"},
    {"a_c_pig", "pig", 0, 1, "farm country"}, {"a_c_hen", "hen", 0, 0, "farm country"}, {"a_c_seagull", "seagull", 0, 0, "beaches"},
    {"a_c_pigeon", "pigeon", 0, 0, "city streets"}, {"a_c_chickenhawk", "hawk", 0, 2, "wild hills"}, {"a_c_crow", "crow", 0, 1, "city streets"},
    {"a_c_cat_01", "cat", 0, 1, "city nights"}, {"a_c_retriever", "retriever", 0, 0, "city and beach"}, {"a_c_dolphin", "dolphin", 0, 2, "open sea"},
    {"a_c_sharktiger", "tiger shark", 0, 2, "open sea"}};
static constexpr const char *RARITY[] = {"Common", "Uncommon", "Rare"};
static const char *DOGS[] = {"a_c_retriever", "a_c_shepherd", "a_c_rottweiler"};       // big dogs: they can sit and ride along
static constexpr int KINDS = 16;
static const std::vector<const char *> HOMES[] = {
    {"a_c_retriever", "a_c_pug", "a_c_poodle", "a_c_westy", "a_c_cat_01", "a_c_pigeon", "a_c_crow"},
    {"a_c_rat", "a_c_rat", "a_c_cat_01", "a_c_shepherd"},
    {"a_c_seagull", "a_c_seagull", "a_c_cormorant", "a_c_retriever", "a_c_pigeon"},
    {"a_c_dolphin", "a_c_fish", "a_c_fish", "a_c_stingray", "a_c_sharktiger", "a_c_sharkhammer", "a_c_dolphin", "a_c_fish", "a_c_humpback", "a_c_killerwhale"},
    {"a_c_deer", "a_c_boar", "a_c_rabbit_01", "a_c_cow", "a_c_pig", "a_c_hen", "a_c_chickenhawk", "a_c_rottweiler"},
    {"a_c_coyote", "a_c_mtlion", "a_c_deer", "a_c_coyote", "a_c_rabbit_01"}};

static Stuff wild, birds, game, dog;           // animals about, called birds, the running activity, your dog
static bool more = true, crossings, strays = true, attacks, sharks = true, photos, dogOut;
static int dogBreed = 3, dogName, ride, pick;          // breed 3: no dog yet. ride: the car the dog sits in. pick: the stray you could feed or adopt
static bool sitting, finding, canPet, canAdopt;
static unsigned long long stillSince, nextDog, nextFind, nextBark, nextPet, nextTrack;
static float speed;
static Vec3 findAt;
static std::map<int, unsigned long long> spooked;      // when a startled animal runs. 1: it has run
static std::vector<Vec3> tracks;
static int amount = 1, gen, follower, stalker, warned, sharkBlip;
static unsigned long long nextSpawn, nextLook, nextCross, attackAt, calmUntil, nextShark, nextAct;
static int seenKind = -1;
enum Act { None, Hunt, Control };
static Act act;
static Vec3 area;
static bool stocked;
static int target, kills;

static unsigned long long later(int ms) { return playMs() + ms; }
static bool is(int ped, const char *model) { return g::GET_ENTITY_MODEL(ped) == joaat(model); }
static float away(int e) { return distanceTo(e); }

static void endActivity() {
    if (act == None) return;
    act = None; target = kills = 0; stocked = false; ++gen;
    game.clear(); tracks.clear(); activityEnd();
}
static void stop() {
    ++gen; endActivity();
    wild.clear(); birds.clear(); dog.clear(); spooked.clear();
    ride = pick = 0; sitting = finding = canPet = canAdopt = false;
    stillSince = nextDog = nextFind = nextBark = nextPet = nextTrack = 0;
    follower = stalker = warned = sharkBlip = 0; seenKind = -1;
    nextSpawn = nextLook = nextCross = calmUntil = nextShark = nextAct = 0;
}

static Home habitat() {
    if (g::IS_PED_SWIMMING(me())) return Sea;
    const int hour = g::GET_CLOCK_HOURS(); const bool night = hour >= 21 || hour < 6;
    const Vec3 at = myPlace(); const char *zone = g::GET_NAME_OF_ZONE(at.x, at.y, at.z);
    const auto in = [zone](std::initializer_list<const char *> list) { for (const char *z : list) if (zone && !strcmp(zone, z)) return true; return false; };
    if (in({"BEACH", "DELBE", "PBLUFF", "CHU", "OCEANA", "VCANA"})) return Beach;
    if (in({"ALAMO", "BANHAMC", "BRADP", "CANNY", "CCREAK", "CMSW", "CHIL", "DESRT", "GRAPES", "HARMO", "LAGO", "MTCHIL", "MTGORDO", "MTJOSE",
            "PALCOV", "PALETO", "PALFOR", "PALHIGH", "PALMPOW", "PROCOB", "RTRAK", "SANDY", "SANCHIA", "SLAB", "ZANCUDO", "TONGVAH", "TONGVAV", "GREATC"}))
        return night ? WildNight : Wild;
    return night ? Night : City;
}

// A place on the ground (or in the sea) you aren't looking at.
static bool hidden(Vec3 from, float nearest, float farthest, bool sea, Vec3 *out) {
    for (int i = 0; i < 6; ++i) {
        const float turn = dice(360) * 0.01745f, d = nearest + dice(static_cast<int>(farthest - nearest) + 1);
        Vec3 at = vec(from.x + std::sin(turn) * d, from.y + std::cos(turn) * d, from.z);
        float ground = 0, water = 0;
        const bool wet = g::GET_WATER_HEIGHT(at.x, at.y, at.z, &water);
        if (sea) { if (!wet) continue; at.z = water - 2.5f; }
        else { if (!g::GET_GROUND_Z_FOR_3D_COORD(at.x, at.y, at.z + 100, &ground, false, false) || (wet && water > ground)) continue; at.z = ground; }
        if (g::IS_SPHERE_VISIBLE(at.x, at.y, at.z, 2.0f)) continue;
        *out = at;
        return true;
    }
    return false;
}

static int put(Stuff &s, const char *model, Vec3 at, float heading = 0) {
    const int before = gen, e = s.ped(model, at, heading, 28);
    if (before != gen) { if (e) s.drop(e); return 0; }       // turned off while the model loaded
    return e;
}

static void spawn() {
    const int most = 2 << amount, room = most - static_cast<int>(wild.things.size());
    if (room <= 0) return;
    const Home home = habitat();
    const char *model = HOMES[home][dice(static_cast<int>(HOMES[home].size()))];
    Vec3 at;
    if (!hidden(myPlace(), 40, 90, home == Sea, &at)) return;
    const bool herd = !strcmp(model, "a_c_deer") || !strcmp(model, "a_c_boar") || !strcmp(model, "a_c_cow");
    int leader = 0;
    for (int i = 0, n = herd && room > 1 ? (room < 3 ? room : 3) : 1; i < n; ++i) {
        const int e = put(wild, model, vec(at.x + i * 2.0f, at.y + i * 1.5f, at.z), static_cast<float>(dice(360)));
        if (!e) return;
        if (leader) g::TASK_FOLLOW_TO_OFFSET_OF_ENTITY(e, leader, i * 2.0f, -2.0f, 0, 1.5f, -1, 2.0f, true);
        else { g::TASK_WANDER_STANDARD(e, 10.0f, 10); leader = e; }
    }
}

// A deer or a dog walks over the road ahead.
static void cross() {
    Vec3 spot, road; float h = 0;
    if (static_cast<int>(wild.things.size()) >= 2 << amount || !hidden(myPlace(), 45, 70, false, &spot) || !roadNear(spot, &road, &h) || apart(road, myPlace()) < 35) return;
    const float x = std::cos(h * 0.01745f) * 9, y = std::sin(h * 0.01745f) * 9;
    if (g::IS_SPHERE_VISIBLE(road.x + x, road.y + y, road.z, 2.0f)) return;
    const Home home = habitat();
    if (home == Sea) return;
    const int e = put(wild, home == Wild || home == WildNight ? "a_c_deer" : "a_c_retriever", vec(road.x + x, road.y + y, road.z), h + 90);
    if (e) g::TASK_GO_STRAIGHT_TO_COORD(e, road.x - x * 2, road.y - y * 2, road.z, 1.5f, 20000, h, 0.5f);
}

static std::string &collected() {        // the saved list, read once
    static std::string s;
    if (s.empty()) { s = settingRead("ModWildlifePhotos"); s.resize(KINDS, '0'); }
    return s;
}
static int count() { int n = 0; for (char c : collected()) n += c == '1'; return n; }

static void photoLook() {
    seenKind = -1;
    const std::string have = collected();
    std::vector<int> near = closestPeds(15.0f);
    near.insert(near.end(), wild.things.begin(), wild.things.end());
    for (int ped : near) {
        if (!alive(ped) || away(ped) > 15) continue;
        const unsigned model = g::GET_ENTITY_MODEL(ped);
        for (int i = 0; i < KINDS; ++i) if (have[i] != '1' && model == joaat(PHOTOS[i].model)) { seenKind = i; return; }
    }
}
static void snap() {
    std::string &s = collected(); s[seenKind] = '1'; settingWrite("ModWildlifePhotos", s);
    const int n = count();
    click("Camera_Shoot");
    static const int WORTH[] = {50, 150, 500};
    const Kind &k = PHOTOS[seenKind]; pay(WORTH[k.rare]);
    if (n < KINDS) toast(std::string(RARITY[k.rare]) + ". Photo of a " + k.name + " saved. " + money(WORTH[k.rare]) + ".");
    else if (pay(25000)) bigText("Photo list done", money(25000));
    seenKind = -1;
}

static const char *DOG_NAMES[] = {"Biscuit", "Rocket", "Nacho", "Olive", "Duke", "Pepper"};
static std::string dogCalled() { return DOG_NAMES[dogName]; }
static void heel(int ped) { g::TASK_FOLLOW_TO_OFFSET_OF_ENTITY(ped, me(), 0.8f, -1.0f, 0, 3.0f, -1, 1.5f, true); sitting = false; }
static const char *dogDict(int ped, bool bark) {
    if (is(ped, "a_c_rottweiler")) return bark ? "creatures@rottweiler@amb@world_dog_barking@idle_a" : "creatures@rottweiler@amb@world_dog_sitting@base";
    return bark ? "creatures@retriever@amb@world_dog_barking@idle_a" : "creatures@retriever@amb@world_dog_sitting@base";
}

// Deer stare and then bolt, rabbits and birds leave when you rush them. Cats and farm animals don't care.
static void notice(const std::vector<int> &animals, bool shooting) {
    for (int e : animals) {
        if (e == follower || !alive(e)) continue;
        const bool shy = is(e, "a_c_deer") || is(e, "a_c_rabbit_01") || is(e, "a_c_coyote");
        const bool bird = is(e, "a_c_pigeon") || is(e, "a_c_seagull") || is(e, "a_c_crow") || is(e, "a_c_cormorant");
        if (!shy && !bird) continue;
        const auto found = spooked.find(e);
        if (found == spooked.end()) {
            if (away(e) > (shooting ? 60.0f : speed > 2 ? (bird ? 10.0f : 28.0f) : bird ? 2.5f : 12.0f)) continue;
            spooked[e] = later(bird || shooting || speed > 2 ? 0 : 1500);
            if (shy) g::TASK_TURN_PED_TO_FACE_ENTITY(e, me(), 1500);
        } else if (found->second != 1 && playMs() >= found->second) {
            found->second = 1;
            g::TASK_SMART_FLEE_PED(e, me(), 80.0f, -1, false, false);
        }
    }
}

// Your dog, or a fed stray: sits when you stand still, gets up when you go.
static void settle(int ped) {
    if (speed > 0.5f) stillSince = 0; else if (!stillSince) stillSince = later(0);
    if (sitting && speed > 1) heel(ped);
    else if (!sitting && stillSince && playMs() - stillSince > 3000 && away(ped) < 5) sitting = play(ped, dogDict(ped, false), "base", 1);
}

static void dogLook() {
    canPet = false;
    if (!dogOut || dogBreed > 2) { if (!dog.things.empty()) dog.clear(); ride = 0; finding = false; return; }
    int ped = dog.things.empty() ? 0 : dog.things[0];
    const int car = myCar();
    if (ped && (!alive(ped) || away(ped) > 80)) { dog.clear(); ped = ride = 0; finding = false; }
    if (!ped) {                                                        // it comes back to you on its own
        Vec3 at;
        if (car || g::IS_PED_SWIMMING(me()) || playMs() < nextDog) return;
        nextDog = later(5000);
        if (!hidden(myPlace(), 6, 20, false, &at) || !mayHappen(5)) return;
        ped = put(dog, DOGS[dogBreed], at);
        if (!ped) return;
        g::SET_ENTITY_INVINCIBLE(ped, true, false);
        g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped, true);
        dog.blipOn(ped, 1, 3, dogCalled().c_str());
        heel(ped); ride = 0; nextFind = later(90000);
        return;
    }
    if (car) {
        finding = false;
        if (!ride && away(ped) < 10 && g::IS_VEHICLE_SEAT_FREE(car, 0, false)) { g::SET_PED_INTO_VEHICLE(ped, car, 0); ride = car; sitting = false; }
        if (ride && !sitting) sitting = play(ped, "creatures@rottweiler@in_vehicle@std_car", "sit", 1);
        return;
    }
    if (ride) { if (g::DOES_ENTITY_EXIST(ride)) g::TASK_LEAVE_VEHICLE(ped, ride, 0); ride = 0; heel(ped); return; }

    if (playMs() > nextBark) {                                         // barks at police and at anyone who has it in for you
        bool trouble = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) > 0 || stalker;
        for (int p : closestPeds(15.0f)) if (p != ped && g::IS_PED_IN_COMBAT(p, me())) trouble = true;
        nextBark = later(trouble ? 30000 : 1000);
        if (trouble && away(ped) < 30) { sitting = play(ped, dogDict(ped, true), "idle_a", 0, 4000); toast(dogCalled() + " is barking. Something is wrong."); }
    }
    if (finding) { if (apart(myPlace(), findAt) > 60) { finding = false; heel(ped); } return; }
    if (playMs() > nextFind && away(ped) < 10) {
        nextFind = later(10000);
        Vec3 at;
        if (hidden(myPlace(), 10, 20, false, &at) && mayHappen(60)) {
            finding = true; findAt = at; nextFind = later(static_cast<int>(240000 * pace())); sitting = false;
            g::TASK_GO_TO_COORD_ANY_MEANS(ped, at.x, at.y, at.z, 2.0f, 0, false, 786603, -1.0f);
            toast(dogCalled() + " smells something. Follow the pink mark.");
            return;
        }
    }
    settle(ped);
    canPet = playMs() > nextPet && speed < 0.5f && away(ped) < 2.5f;
}

// Feeding, warnings and sharks: looked at a few times a second.
static void behave() {
    speed = g::GET_ENTITY_SPEED(me());
    const bool shooting = g::IS_PED_SHOOTING(me());
    notice(wild.things, shooting); notice(game.things, shooting); notice(birds.things, shooting);
    if (follower && (!alive(follower) || away(follower) > 120)) follower = 0;
    if (follower && !dogOut) settle(follower);
    if (stalker && !alive(stalker)) stalker = 0;
    const Home home = sharks && g::IS_PED_SWIMMING(me()) ? Sea : City;
    int shark = 0;
    if (home == Sea) {
        std::vector<int> near = closestPeds(40.0f);
        near.insert(near.end(), wild.things.begin(), wild.things.end());
        for (int ped : near) if (alive(ped) && away(ped) < 40 && (is(ped, "a_c_sharktiger") || is(ped, "a_c_sharkhammer"))) { shark = ped; break; }
    }
    if (sharkBlip && (!shark || !g::DOES_BLIP_EXIST(sharkBlip))) { wild.unblip(sharkBlip); sharkBlip = 0; }
    if (shark && !sharkBlip) { sharkBlip = wild.blipOn(shark, 1, 1, "Shark"); if (playMs() > nextShark) { nextShark = later(20000); toast("A shark is close. Get out of the water."); } }
    if (attacks && !stalker && playMs() > calmUntil)
        for (int e : wild.things)
            if (alive(e) && away(e) < 15 && (is(e, "a_c_mtlion") || is(e, "a_c_rottweiler") || is(e, "a_c_shepherd"))) {
                stalker = e; warned = 0; attackAt = later(4000); toast("That animal does not like you. Back away."); break;
            }
    if (stalker && !warned && playMs() > attackAt) {
        warned = 1; calmUntil = later(60000);
        if (away(stalker) < 15 && !dice(3)) g::TASK_COMBAT_PED(stalker, me(), 0, 16);
        else stalker = 0;
    }
}
static bool bigDog(int e) { return is(e, DOGS[0]) || is(e, DOGS[1]) || is(e, DOGS[2]); }
static void strayLook() {
    pick = 0; canAdopt = false;
    if (follower && !dogOut && speed < 0.5f && away(follower) < 3 && bigDog(follower)) canAdopt = true;
    if (!strays || follower || speed > 1 || myCar()) return;
    for (int e : wild.things)
        if (alive(e) && away(e) < 6 && (bigDog(e) || is(e, "a_c_pug") || is(e, "a_c_poodle") || is(e, "a_c_westy") || is(e, "a_c_cat_01"))) { pick = e; return; }
}
static void feed() {
    if (is(pick, "a_c_cat_01")) { wild.letGo(pick); toast("The cat eats and then ignores you."); }
    else { follower = pick; heel(follower); toast("It likes you. It will follow for a while."); }
    pick = 0;
}
static void adopt() {
    for (int i = 0; i < 3; ++i) if (is(follower, DOGS[i])) dogBreed = i;
    if (dogBreed > 2) return;
    dog.clear();
    std::erase(wild.things, follower); dog.things.push_back(follower);       // the same dog, now yours
    g::SET_ENTITY_INVINCIBLE(follower, true, false);
    g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(follower, true);
    dog.blipOn(follower, 1, 3, dogCalled().c_str());
    follower = 0; canAdopt = false; dogOut = true; nextFind = later(90000);
    settingsSave();
    bigText(dogCalled(), "Your dog now");
}
static void dogTick() {                        // the dog's prompts, only when one is up
    if (dog.things.empty()) return;
    const int ped = dog.things[0];
    if (finding) {
        g::DRAW_MARKER(1, findAt.x, findAt.y, findAt.z, 0, 0, 0, 0, 0, 0, 1.0f, 1.0f, 0.5f, PINK.r, PINK.g, PINK.b, 160, false, false, 2, false, nullptr, nullptr, false);
        if (apart(myPlace(), findAt) < 2.5f && !myCar() && ask(Key::E, "Dig here")) {
            const int found = 200 + dice(8) * 100;
            finding = false; if (pay(found)) toast(dogCalled() + " found something worth " + money(found) + ".");
            heel(ped);
        }
    } else if (canPet && ask(Key::E, "Pet your dog")) {
        canPet = false; nextPet = later(60000); sitting = play(ped, dogDict(ped, false), "base", 1);
        toast(dogCalled() + " sits and wags.");
    }
}

static void huntTick() {
    if (!stocked) {
        if (apart(myPlace(), area) > 70) { hudLine("Go to the hunting area", PINK); return; }
        stocked = true;
        static const char *GAME[] = {"a_c_deer", "a_c_deer", "a_c_boar", "a_c_coyote", "a_c_rabbit_01"};
        for (const char *model : GAME) {
            Vec3 at;
            if (!hidden(area, 10, 45, false, &at)) continue;
            const int before = gen, e = put(game, model, at, static_cast<float>(dice(360)));
            if (before != gen) return;
            if (e) { g::TASK_WANDER_STANDARD(e, 10.0f, 10); game.blipOn(e, 1, 8, "Game"); }
        }
        if (game.things.empty()) { toast("No animals turned up. Try again later."); endActivity(); }
        return;
    }
    if (apart(myPlace(), area) > 300) { toast("You left the hunting area."); return endActivity(); }
    if (playMs() > nextAct) {
        nextAct = later(250);
        for (size_t i = game.things.size(); i--;) {
            const int e = game.things[i];
            if (alive(e)) continue;
            if (g::DOES_ENTITY_EXIST(e)) {
                int pays = 0;
                for (const Kind &k : PHOTOS) if (is(e, k.model)) pays = k.pay;
                const auto ran = spooked.find(e);
                const bool patient = ran == spooked.end() || ran->second != 1;
                if (patient) pays = pays * 3 / 2;
                if (g::GET_PED_SOURCE_OF_DEATH(e) == me() && pay(pays)) { ++kills; toast((patient ? "Patient shot. " : "Clean kill. ") + money(pays) + "."); }
                else toast("Not a clean kill. No pay.");
            }
            game.unblip(g::GET_BLIP_FROM_ENTITY(e));
            game.letGo(e);
        }
    }
    if (game.things.empty()) {
        if (kills >= 3 && pay(1500)) bigText("Good hunt", "Bonus " + money(1500)); else toast("The hunt is over.");
        return endActivity();
    }
    if (playMs() > nextTrack) {
        nextTrack = later(2500);
        for (int e : game.things) if (alive(e)) tracks.push_back(g::GET_ENTITY_COORDS(e, true));
        if (tracks.size() > 16) tracks.erase(tracks.begin(), tracks.end() - 16);
    }
    for (const Vec3 &t : tracks)
        g::DRAW_MARKER(1, t.x, t.y, t.z - 0.9f, 0, 0, 0, 0, 0, 0, 0.35f, 0.35f, 0.1f, PINK.r, PINK.g, PINK.b, 110, false, false, 2, false, nullptr, nullptr, false);
    hudLine("Walk up slowly for a better price", GREY);
    hudLine("Animals left " + std::to_string(game.things.size()), PINK);
    hudLine("Clean kills " + std::to_string(kills));
    if (ask(Key::G, "Quit the hunt")) endActivity();
}

static void controlTick() {
    if (ask(Key::G, "Quit the job")) return endActivity();
    if (!target) {
        hudLine("Waiting for a call", PINK);
        Vec3 at;
        if (!hidden(myPlace(), 60, 90, false, &at)) return;
        static const char *LOOSE[] = {"a_c_pig", "a_c_cow", "a_c_retriever", "a_c_boar", "a_c_deer"};
        const int before = gen, e = put(game, LOOSE[dice(5)], at);
        if (before != gen) return;
        if (!e) { toast("The call was a false alarm."); return endActivity(); }
        target = e; g::TASK_WANDER_STANDARD(e, 10.0f, 10); game.blipOn(e, 1, 8, "Loose animal");
        return;
    }
    if (!alive(target)) { toast("The animal did not make it. No pay."); return endActivity(); }
    const float d = away(target);
    if (d > 400) { toast("The animal got away."); return endActivity(); }
    if (d < 20 && playMs() > nextAct) { nextAct = later(5000); g::TASK_SMART_FLEE_PED(target, me(), 30.0f, 3000, false, false); }
    hudLine("Catch the loose animal", PINK);
    if (d < 3.5f && !myCar() && ask(Key::E, "Catch it")) {
        const int fee = 600 + dice(9) * 100;
        if (pay(fee)) bigText("Animal caught", money(fee));
        return endActivity();
    }
}

static void tick() {
    if (act == Hunt) huntTick(); else if (act == Control) controlTick();
    if (act == None && !(more || crossings || strays || attacks || sharks || photos || dogOut) && wild.things.empty() && birds.things.empty() && dog.things.empty()) return;
    const unsigned long long now = playMs();
    if (now > nextLook) {
        nextLook = now + 300;
        for (size_t i = wild.things.size(); i--;) { const int e = wild.things[i]; if (!alive(e) || away(e) > 130) wild.letGo(e); }
        for (size_t i = birds.things.size(); i--;) { const int e = birds.things[i]; if (!alive(e) || away(e) > 130) birds.letGo(e); }
        behave();
        dogLook();
        strayLook();
        if (spooked.size() > 40) spooked.clear();
        if (photos && speed < 1) photoLook(); else seenKind = -1;
    }
    if (more && now > nextSpawn) { nextSpawn = now + 2000; if (static_cast<int>(wild.things.size()) < 2 << amount && mayHappen(20)) spawn(); }
    if (crossings && now > nextCross) { const bool first = !nextCross; nextCross = now + static_cast<int>((30000 + dice(30) * 1000) * pace()); if (!first && mayHappen(30)) cross(); }
    if (sharkBlip) hudLine("Shark nearby", PINK);
    if (photos) hudLine("Photos " + std::to_string(count()) + " of " + std::to_string(KINDS), GREY);
    dogTick();
    if (photos && seenKind >= 0) { if (ask(Key::E, "Take a photo")) snap(); }
    else if (pick && ask(Key::E, "Feed")) feed();
    if (canAdopt && follower && ask(Key::T, "Adopt this dog")) adopt();
}

static void feedBirds() {
    if (!needSix()) return;
    if (myCar()) return toast("Get out of the car first.");
    const int before = gen;
    if (birds.things.empty()) {
        const Home home = habitat();
        if (home == Sea) return toast("Get out of the water first.");
        for (int i = 0; i < 3; ++i) {
            const Vec3 mine = myPlace();
            put(birds, home == Beach ? "a_c_seagull" : "a_c_pigeon", vec(mine.x + 6 + i, mine.y + 6 - i, mine.z));
            if (before != gen) return;
        }
    }
    if (birds.things.empty()) return toast("No birds came.");
    const Vec3 mine = myPlace();
    for (int e : birds.things) if (alive(e)) g::TASK_GO_TO_COORD_ANY_MEANS(e, mine.x, mine.y, mine.z, 1.0f, 0, false, 786603, -1.0f);
    toast("You throw some crumbs. The birds come closer.");
}

static void startHunt() {
    if (!needSix()) return;
    if (!activityStart("Hunting trip", endActivity)) return;
    act = Hunt; kills = 0; stocked = false;
    area = spotAway(150, 350);
    game.blip(area, 1, 8, "Hunting area", true);
    toast("Hunt in the marked area. Only your own shots pay.");
}
static void startControl() {
    if (!needSix()) return;
    if (!activityStart("Animal control", endActivity)) return;
    act = Control; target = 0;
    toast("An animal is loose. Catch it on foot.");
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Wildlife";
        remember("ModWildlifeMore", &more, true); remember("ModWildlifeCross", &crossings, true); remember("ModWildlifeStrays", &strays, true);
        remember("ModWildlifeAttacks", &attacks); remember("ModWildlifeSharks", &sharks, true); session(&photos);
        remember("ModWildlifeDogOut", &dogOut, true); rememberNumber("ModWildlifeDog", &dogBreed, 4); rememberNumber("ModWildlifeDogName", &dogName, 6);
        rememberNumber("ModWildlifeAmount", &amount, 3);
        p.items = {
            toggle("More animals", "Animals that fit the place and the hour.", &more, [] { if (!more) { ++gen; wild.clear(); follower = stalker = sharkBlip = 0; } }),
            choice("How many", "The most animals about at once.", &amount, {"2", "4", "8"}, [] {}),
            toggle("Road crossings", "Now and then an animal crosses the road.", &crossings),
            toggle("Friendly strays", "Feed a stray dog. A big one can be adopted.", &strays),
            toggle("Dog at your side", "Your adopted dog. Turn off to leave it home.", &dogOut, [] {
                if (dogOut && dogBreed > 2) { dogOut = false; return toast("Feed a big stray dog and adopt it first."); }
                if (!dogOut) { dog.clear(); ride = 0; finding = false; } }),
            choice("Dog name", "What your dog is called.", &dogName, {"Biscuit", "Rocket", "Nacho", "Olive", "Duke", "Pepper"}, [] {}),
            toggle("Wild attacks", "Cougars and guard dogs may attack.", &attacks),
            toggle("Shark alert", "Warns you of sharks while you swim.", &sharks),
            action("Feed the birds", "Throw crumbs and watch them come.", feedBirds),
            action("Hunting trip", "Follow the tracks. Quiet shots pay more.", startHunt),
            action("Animal control", "Catch a loose animal for pay.", startControl),
            toggle("Photo list", "Stop near each kind and take a photo.", &photos),
            action("Next photo", "Names an animal you still need.", [] {
                const std::string have = collected();
                for (int i = 0; i < KINDS; ++i) if (have[i] != '1') return toast(std::string("Still needed: ") + PHOTOS[i].name + ", " + PHOTOS[i].where + ".");
                toast("Your photo list is complete."); }),
        };
    }
    return p;
}
}
const Mod wildlifeMod = {"Wildlife", "Animals, hunting and a photo list.", In::Six, page, tick, stop};
