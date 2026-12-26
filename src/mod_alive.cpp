// Living city: Planes, boats, crowds and weather that fit the hour.
#include "mods.h"
#include "natives.h"
#include <cmath>
#include <cstring>

namespace {                                    // several of these files use the same names
enum { SKY, SEA, ROAD, WALK, WALK2, SLOTS };
struct Trip { int car = 0, ped = 0; unsigned long long until = 0; float vx = 0, vy = 0; };
static Trip trips[SLOTS];                      // one thing of each kind, so never more than 3 vehicles and 5 people
static Stuff stuff;
static bool crowds = true, sky = true, street = true, fire = true, news = true, weatherOn = false;
static float cars = 1, folk = 1;               // today's share of the normal crowds
static int bursts, showDay = -1, made;         // made: goes up in stop(), so a spawn that waited for its model knows to give up
static unsigned long long nextSecond, nextBurst, nextNews, nextSpawn[SLOTS];
static const char *sweather;                   // the weather last asked for
static bool ours;                              // we changed the weather and owe it back

static int *worldChoice(const char *label) {
    for (Item &item : worldPage().items) if (item.label == label) return item.index;
    return nullptr;
}
static int chosen(const char *label) { const int *i = worldChoice(label); return i ? *i : 0; }

static void report(const char *text) {
    if (!news || playMs() < nextNews) return;
    nextNews = playMs() + static_cast<unsigned long long>(300000 * pace());
    toast(std::string("City news. ") + text);
}

static void handBack() {
    if (ours && !activityOn()) { if (!chosen("Weather")) setWeather(nullptr); ours = false; }   // otherwise the player's own pick is already on
    sweather = nullptr;
}

static void release(Trip &t, bool now) {
    for (int e : {t.ped, t.car}) if (e) { if (now) stuff.drop(e); else stuff.letGo(e); }
    t = {};
}

static void clearTrips() { for (Trip &t : trips) release(t, true); stuff.clear(); bursts = 0; ++made; }
static void stop() { clearTrips(); handBack(); cars = folk = 1; showDay = -1; nextSecond = 0; }

static bool unseen(Vec3 at) { return !g::IS_SPHERE_VISIBLE(at.x, at.y, at.z, 6); }
static Vec3 around(float angle, float d, float up) { const Vec3 m = myPlace(); return vec(m.x + std::sin(angle) * d, m.y + std::cos(angle) * d, m.z + up); }
static float headingTo(float x, float y) { return std::atan2(-x, y) * 57.2958f; }

// A vehicle with someone in it, or nothing at all.
static bool crew(Trip &t, const char *car, const char *driver, Vec3 at, float heading) {
    const int was = made;
    const int v = stuff.car(car, at, heading);
    if (!v || was != made) { if (v) stuff.drop(v); return false; }
    const int p = stuff.ped(driver, at, heading);
    if (!p || was != made || !g::DOES_ENTITY_EXIST(v)) { stuff.drop(p); stuff.drop(v); return false; }
    g::SET_PED_INTO_VEHICLE(p, v, -1);
    g::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, true);
    g::SET_VEHICLE_ENGINE_ON(v, true, true, false);
    t = {v, p};
    return true;
}

// Something crosses the sky: an airliner high up, a low crop plane, the blimp or a helicopter. At night, the police one.
static bool fly(int hour) {
    if (trips[SKY].car) return false;
    const bool night = hour >= 20 || hour < 6;
    const int kind = night ? 3 : dice(4);
    static const char *MODELS[] = {"luxor", "duster", "blimp", "polmav", "maverick"};
    const float angle = dice(628) / 100.0f, d = kind == 2 ? 500.0f : 700.0f;
    const Vec3 from = around(angle, d, kind == 0 ? 230.0f : kind == 1 ? 70.0f : 110.0f);
    const float x = -std::sin(angle + 0.25f), y = -std::cos(angle + 0.25f);      // a little past you, not straight at you
    Trip &t = trips[SKY];
    if (!crew(t, MODELS[kind == 3 && !night ? 4 : kind], "s_m_m_pilot_02", from, headingTo(x, y))) return false;
    g::SET_ENTITY_INVINCIBLE(t.car, true, false);
    if (kind == 3) {
        g::SET_HELI_BLADES_FULL_SPEED(t.car);
        const Vec3 to = around(angle + 3.4f, d, 90);
        g::TASK_HELI_MISSION(t.ped, t.car, 0, 0, to.x, to.y, to.z, 4, 30.0f, 20.0f, -1.0f, 120, 60, -1.0f, 0);
    } else {
        const float speed = kind == 0 ? 70.0f : kind == 1 ? 35.0f : 12.0f;
        t.vx = x * speed; t.vy = y * speed;
        g::CONTROL_LANDING_GEAR(t.car, 3);
    }
    t.until = playMs() + (kind == 2 ? 120000 : 60000);
    return true;
}

static bool sail() {
    if (trips[SEA].car) return false;
    for (int i = 0; i < 8; ++i) {
        Vec3 at = around(dice(628) / 100.0f, 220.0f + dice(150), 0);
        float water = 0, ahead = 0;
        const float turn = dice(628) / 100.0f;
        const Vec3 to = vec(at.x + std::sin(turn) * 150, at.y + std::cos(turn) * 150, at.z);
        if (!g::GET_WATER_HEIGHT(at.x, at.y, 100, &water) || !g::GET_WATER_HEIGHT(to.x, to.y, 100, &ahead) || !unseen(at)) continue;
        at.z = water + 0.5f;
        static const char *MODELS[] = {"squalo", "marquis", "tug", "jetmax"};
        Trip &t = trips[SEA];
        if (!crew(t, MODELS[dice(4)], "a_m_y_beach_01", at, headingTo(to.x - at.x, to.y - at.y))) return false;
        g::TASK_BOAT_MISSION(t.ped, t.car, 0, 0, to.x, to.y, water, 4, 9.0f, 786469, -1.0f, 7);
        t.until = playMs() + 90000;
        return true;
    }
    return false;
}

// An ambulance, fire truck, police car or tow truck that comes from somewhere and goes somewhere.
static bool drive(int hour) {
    if (trips[ROAD].car) return false;
    static const struct { const char *car, *driver; bool siren; const char *news; } JOBS[] = {
        {"ambulance", "s_m_m_paramedic_01", true, "An ambulance is racing across town."},
        {"firetruk", "s_m_y_fireman_01", true, "Firefighters are on a call nearby."},
        {"police", "s_m_y_cop_01", true, "Police are rushing to a call."},
        {"towtruck", "s_m_y_xmech_01", false, nullptr},
        {"mule", "s_m_m_trucker_01", false, nullptr},
    };
    const bool night = hour >= 21 || hour < 5;
    const auto &job = JOBS[night ? dice(3) : dice(5)];
    const float angle = dice(628) / 100.0f;
    const Vec3 m = myPlace();
    Vec3 from, to; float h = 0, h2 = 0;
    const Vec3 a = around(angle, 180, 0), b = around(angle + 3.14159f, 220, 0);
    if (!roadNear(a, &from, &h) || !roadNear(b, &to, &h2) || apart(m, from) < 110 || !unseen(from)) return false;
    Trip &t = trips[ROAD];
    if (!crew(t, job.car, job.driver, from, h)) return false;
    if (job.siren) g::SET_VEHICLE_SIREN(t.car, true);
    g::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(t.ped, t.car, to.x, to.y, to.z, job.siren ? 24.0f : 13.0f, job.siren ? 1074528293 : 786603, 10.0f);
    g::SET_PED_KEEP_TASK(t.ped, true);
    t.until = playMs() + 75000;
    if (job.news) report(job.news);
    return true;
}

// Joggers in the morning, people who have had too much late at night.
static bool walker(int hour) {
    const bool jog = hour >= 6 && hour < 11, late = hour >= 23 || hour < 4;
    Trip &t = trips[trips[WALK].ped ? WALK2 : WALK];
    if ((!jog && !late) || t.ped) return false;
    const Vec3 near_ = around(dice(628) / 100.0f, 70.0f + dice(50), 0), m = myPlace();
    Vec3 at;
    if (!g::GET_SAFE_COORD_FOR_PED(near_.x, near_.y, near_.z, true, &at, 16) || apart(m, at) < 45 || !unseen(at)) return false;
    const char *CLIP = "move_m@drunk@verydrunk";
    if (late && !g::HAS_ANIM_SET_LOADED(CLIP)) { g::REQUEST_ANIM_SET(CLIP); return false; }      // next time
    const int was = made;
    const int p = stuff.ped(jog ? (dice(2) ? "a_m_y_runner_01" : "a_f_y_runner_01") : "a_m_y_stwhi_01", at, static_cast<float>(dice(360)));
    if (!p || was != made) { stuff.drop(p); return false; }
    if (jog) {
        const float turn = dice(628) / 100.0f;
        g::TASK_GO_STRAIGHT_TO_COORD(p, at.x + std::sin(turn) * 90, at.y + std::cos(turn) * 90, at.z, 2.0f, 60000, 0, 0);
    } else {
        g::SET_PED_MOVEMENT_CLIPSET(p, CLIP, 1.0f);
        g::TASK_WANDER_STANDARD(p, 10.0f, 10);
    }
    t = {0, p, playMs() + 60000};
    return true;
}

// How full the streets are, from the hour, the day and the part of town.
static void pick(int hour, int day) {
    const bool weekend = day == 0 || day == 6, partyNight = day == 5 || day == 6;
    cars = folk = 1;
    if (hour < 5) { cars = 0.35f; folk = partyNight ? 0.7f : 0.3f; }
    else if (hour < 7) { cars = 0.6f; folk = 0.5f; }
    else if (hour < 10) { cars = weekend ? 0.8f : 1.6f; folk = 1.1f; }
    else if (hour >= 16 && hour < 19) { cars = weekend ? 1.1f : 1.7f; folk = 1.25f; }
    else if (hour >= 19 && hour < 23) { cars = 0.9f; folk = partyNight ? 1.5f : 1.15f; }
    else if (hour >= 23) { cars = 0.6f; folk = partyNight ? 1.1f : 0.6f; }
    if (day == 0 && hour >= 17 && hour < 22) cars = 1.6f;      // football night
    const Vec3 m = myPlace();
    const char *zone = g::GET_NAME_OF_ZONE(m.x, m.y, m.z);
    if (!zone) return;
    for (const char *busy : {"BEACH", "DELBE", "VCANA", "DOWNT", "PBOX", "VINE"}) if (!std::strcmp(zone, busy) && hour >= 10 && hour < 23) folk *= 1.3f;
    for (const char *quiet : {"SANDY", "GRAPES", "PALETO", "DESRT", "ALAMO"}) if (!std::strcmp(zone, quiet)) { cars *= 0.6f; folk *= 0.6f; }
}

// A day in Leonida: hazy mornings, hot noons, a short shower on some afternoons, golden evenings.
static const char *forecast(int hour, int day) {
    const bool shower = day == 1 || day == 3 || day == 5;
    if (hour >= 5 && hour < 8) return day % 2 ? "FOGGY" : "CLEAR";
    if (hour >= 8 && hour < 13) return "EXTRASUNNY";
    if (hour >= 13 && hour < 15) return "CLOUDS";
    if (hour == 15) return shower ? (day == 5 ? "THUNDER" : "RAIN") : "CLOUDS";
    if (hour == 16 && shower) return "CLEARING";
    return "CLEAR";
}

static void skyWeather(int hour, int day) {
    if (!weatherOn || chosen("Weather")) { handBack(); return; }
    const char *next = forecast(hour, day);
    if (sweather && !std::strcmp(sweather, next)) return;
    g::SET_WEATHER_TYPE_OVERTIME_PERSIST(next, 45.0f);
    sweather = next; ours = true;
    if (!std::strcmp(next, "RAIN") || !std::strcmp(next, "THUNDER")) report("A short shower is moving in.");
}

static void burst() {
    const Vec3 at = around(dice(100) / 100.0f - 0.5f, 170.0f + dice(70), 55.0f + dice(45));
    g::ADD_EXPLOSION(at.x, at.y, at.z, 38, 0.0f, true, false, 0.0f, true);      // 38: firework, no damage
}

static bool quiet() {                          // a button on the page is allowed to start something
    if (!needSix()) return false;
    if (activityOn()) { toast("Finish what you're doing first."); return false; }
    return true;
}

static void wait(int slot, int seconds) { nextSpawn[slot] = playMs() + static_cast<unsigned long long>((seconds + dice(seconds)) * 1000 * pace()); }

static void second() {
    if (activityOn()) {                        // jobs, races and storms have the city to themselves
        clearTrips(); cars = folk = 1; sweather = nullptr;
        return;
    }
    const int hour = g::GET_CLOCK_HOURS(), day = g::GET_CLOCK_DAY_OF_WEEK();
    const auto now = playMs();
    if (crowds) pick(hour, day); else cars = folk = 1;
    skyWeather(hour, day);
    const Vec3 m = myPlace();
    static const float FAR_[SLOTS] = {1200, 600, 330, 200, 200};
    for (int i = 0; i < SLOTS; ++i) {
        Trip &t = trips[i];
        const int lead = t.car ? t.car : t.ped;
        if (!lead) continue;
        const bool gone = !g::DOES_ENTITY_EXIST(lead) || distanceTo(lead) > FAR_[i];
        if (!gone && now < t.until && !(t.ped && !alive(t.ped))) continue;
        if (gone || (distanceTo(lead) > 90 && unseen(g::GET_ENTITY_COORDS(lead, false)))) release(t, true);
        else if (now > t.until + 30000 || (t.ped && !alive(t.ped))) release(t, false);
    }
    const int was = made;
    if (g::GET_INTERIOR_FROM_ENTITY(me())) return;
    const struct { int slot; bool on; int first, every; } PLANS[] = {{SKY, sky, 15, 70}, {SEA, sky, 25, 60}, {ROAD, street, 40, 90}, {WALK, street, 10, 30}};
    for (const auto &plan : PLANS) {
        if (was != made) return;
        if (!plan.on) continue;
        if (!nextSpawn[plan.slot]) { wait(plan.slot, plan.first); continue; }
        if (now < nextSpawn[plan.slot] || !mayHappen(12)) continue;
        const bool went = plan.slot == SKY ? fly(hour) : plan.slot == SEA ? sail() : plan.slot == ROAD ? drive(hour) : walker(hour);
        wait(plan.slot, went ? plan.every : 20);
    }
    if (fire && hour >= 21 && hour < 23 && showDay != day && (day == 5 || day == 6 || day == 0) && m.z < 300 && mayHappen(30)) {
        showDay = day; bursts = 18; nextBurst = now;
        report(day == 0 ? "Fireworks for football night." : "Fireworks over the city tonight.");
    }
}

static void tick() {
    if (!(crowds || sky || street || fire || weatherOn || bursts || ours || trips[SKY].car || trips[SEA].car || trips[ROAD].car || trips[WALK].ped)) return;
    const auto now = playMs();
    if (now >= nextSecond) { nextSecond = now + 1000; second(); }
    if (activityOn()) return;
    if (bursts && now >= nextBurst) { nextBurst = now + 500 + dice(900); --bursts; burst(); }
    if (const Trip &t = trips[SKY]; (t.vx || t.vy) && g::DOES_ENTITY_EXIST(t.car)) g::SET_ENTITY_VELOCITY(t.car, t.vx, t.vy, 0);
    if (!crowds) return;
    // the World page's own choice wins
    static int *traffic = worldChoice("Traffic"), *walkers = worldChoice("People on the street");
    if (cars != 1 && !(traffic && *traffic)) { g::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(cars); g::SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(cars); }
    if (folk != 1 && !(walkers && *walkers)) { g::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME(folk); g::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME(folk, folk); }
}

static void rightNow() {
    const int hour = g::GET_CLOCK_HOURS(), day = g::GET_CLOCK_DAY_OF_WEEK();
    const char *what = hour < 5 ? "Late night. The roads are empty." : hour < 11 ? "Morning. Joggers are out and traffic is building."
        : hour < 16 ? "Midday. Hot, with boats out on the water." : hour < 19 ? "Rush hour. Give yourself extra time."
        : day == 0 ? "Football night. Everyone is heading out." : day == 5 || day == 6 ? "Party night. The streets are full." : "A warm evening.";
    toast(what);
}

Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Living city";
        remember("ModAliveCrowds", &crowds, true); remember("ModAliveSky", &sky, true); remember("ModAliveStreet", &street, true);
        remember("ModAliveFire", &fire, true); remember("ModAliveNews", &news, true); remember("ModAliveWeather", &weatherOn);
        p.items = {
            toggle("Rush hours", "Traffic and crowds follow the clock.", &crowds, [] { cars = folk = 1; nextSecond = 0; }),
            toggle("Planes and boats", "Things cross the sky and the sea.", &sky, [] { if (!sky) { release(trips[SKY], true); release(trips[SEA], true); } }),
            toggle("Sirens and joggers", "Sirens, tow trucks, joggers, late nights.", &street, [] { if (!street) for (int i : {ROAD, WALK, WALK2}) release(trips[i], true); }),
            toggle("Evening fireworks", "Some weekend evenings.", &fire, [] { bursts = 0; }),
            toggle("City news", "Now and then, what's happening.", &news),
            toggle("Changing weather", "Sun, afternoon showers, warm nights.", &weatherOn, [] { if (!weatherOn) handBack(); nextSecond = 0; }),
            action("Send a plane", "Something flies over, far off.", [] {
                if (quiet()) toast(fly(g::GET_CLOCK_HOURS()) ? "Look up." : "The sky is busy. Try again soon."); }),
            action("Send a boat", "Works near water.", [] { if (quiet()) toast(sail() ? "A boat is out on the water." : "No open water in reach."); }),
            action("Emergency call", "A truck or car with somewhere to be.", [] {
                if (quiet()) toast(drive(g::GET_CLOCK_HOURS()) ? "Someone is on the way." : "Nobody is free. Try near a road."); }),
            action("Fireworks show", "Half a minute over the city.", [] { if (quiet()) { bursts = 30; nextBurst = playMs(); } }),
            action("City right now", "What this hour is like.", rightNow),
        };
    }
    return p;
}
}
const Mod aliveMod = {"Living city", "Planes, boats, crowds and weather that fit the hour.", In::Six, page, tick, stop};
