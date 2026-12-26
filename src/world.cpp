#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>

static const std::vector<std::string> WEATHER_NAMES = {"Normal", "Extra sunny", "Clear", "Cloudy", "Smog", "Fog", "Overcast", "Rain", "Thunder",
    "Light snow", "Snow", "Blizzard", "Christmas", "Halloween"};
static const char *WEATHER[] = {nullptr, "EXTRASUNNY", "CLEAR", "CLOUDS", "SMOG", "FOGGY", "OVERCAST", "RAIN", "THUNDER", "SNOWLIGHT", "SNOW",
    "BLIZZARD", "XMAS", "HALLOWEEN"};
static const float SPEEDS[] = {1.0f, 0.6f, 0.3f, 0.1f};
static const char *FILTERS[] = {nullptr, "NG_filmnoir_BW01", "hud_def_desat_cold", "drug_flying_base", "rply_contrast", "BeastIntro01", "NG_blackout"};
static int weather, hour = 12, slow, traffic, walkers, filter, filterId = -1;
static bool stopClock, clockStopped, moon, fastDays, quake, quaking, meteors, hole, holeOpen, hideHud, bigMap, bigMapOn, thermal, radio, snowGround;
static Vec3 holeAt;
bool chaosMoon, chaosSlow, slowAim, modTime;

void setWeather(const char *name) {
    if (!name) name = WEATHER[weather];
    if (name) g::SET_WEATHER_TYPE_NOW_PERSIST(name);
    else { g::CLEAR_WEATHER_TYPE_PERSIST(); g::CLEAR_OVERRIDE_WEATHER(); }
}
void applyGravity() { g::SET_GRAVITY_LEVEL(moon || chaosMoon ? 1 : 0); }
void applySlowMotion() { g::SET_TIME_SCALE(chaosSlow ? 0.35f : slowAim ? 0.3f : SPEEDS[slow]); }

static void setFilter() {
    if (filterId != -1 && g::GET_TIMECYCLE_MODIFIER_INDEX() == filterId) g::CLEAR_TIMECYCLE_MODIFIER();
    filterId = -1;
    if (!FILTERS[filter]) return;
    g::SET_TIMECYCLE_MODIFIER(FILTERS[filter]); g::SET_TIMECYCLE_MODIFIER_STRENGTH(1.0f);
    filterId = g::GET_TIMECYCLE_MODIFIER_INDEX();
}
void meteor() {
    const float angle = dice(360) * 0.01745f, far_ = 18.0f + dice(55);
    Vec3 to = g::GET_ENTITY_COORDS(me(), false), from;
    to.x += std::cos(angle) * far_; to.y += std::sin(angle) * far_;
    from = vec(to.x + 25, to.y + 25, to.z + 110);
    to.z -= 5;
    fireRocket(from, to);
}
static void holeTick() {
    if (!hole) { holeOpen = false; return; }
    if (!holeOpen) { holeAt = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 0, 35, 22); holeOpen = true; }
    g::DRAW_MARKER(28, holeAt.x, holeAt.y, holeAt.z, 0, 0, 0, 0, 0, 0, 4, 4, 4, 10, 0, 20, 230, false, false, 2, false, nullptr, nullptr, false);
    static unsigned long long next = 0;
    if (nowMs() < next) return;
    next = nowMs() + 60;
    const auto pull = [](int e) {
        const Vec3 at = g::GET_ENTITY_COORDS(e, false);
        g::SET_ENTITY_VELOCITY(e, (holeAt.x - at.x) * 0.9f, (holeAt.y - at.y) * 0.9f, (holeAt.z - at.z) * 0.9f);
    };
    int n = 0;
    for (int car : nearbyCars(90)) if (n++ < 40) pull(car);
    for (int ped : nearbyPeds(60)) if (n++ < 60 && !g::IS_PED_IN_ANY_VEHICLE(ped, false)) { if (!g::IS_PED_RAGDOLL(ped)) g::SET_PED_TO_RAGDOLL(ped, 3000, 3000, 0, false, false, false); pull(ped); }
}
void worldTick() {
    static unsigned long long nextMinute = 0, nextMeteor = 0;
    const auto now = nowMs();
    if (stopClock || clockStopped) g::PAUSE_CLOCK(clockStopped = stopClock);
    if (fastDays && !stopClock && now > nextMinute) { nextMinute = now + 60; g::ADD_TO_CLOCK_TIME(0, 2, 0); }
    if (slow && !chaosSlow && !slowAim && !modTime) applySlowMotion();
    static const float CROWD[] = {1, 0, 0.3f, 2.5f};
    if (traffic) { const float t = CROWD[traffic]; g::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(t); g::SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(t); g::SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(t); }
    if (walkers) { const float w = CROWD[walkers]; g::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME(w); g::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME(w, w); }
    if (quake != quaking) { quaking = quake; if (quake) g::SHAKE_GAMEPLAY_CAM("ROAD_VIBRATION_SHAKE", 3.0f); else g::STOP_GAMEPLAY_CAM_SHAKING(true); }
    static unsigned long long nextShove = 0;
    if (quake && now > nextShove) { nextShove = now + 700; for (int car : nearbyCars(60)) g::APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS(car, 1, dice(5) - 2.0f, dice(5) - 2.0f, dice(4) * 1.0f, false, false, true, false); }
    if (meteors && now > nextMeteor) { nextMeteor = now + 450 + dice(500); meteor(); }
    holeTick();
    if (hideHud && !menuOpen()) g::HIDE_HUD_AND_RADAR_THIS_FRAME();
    if (bigMap != bigMapOn) g::SET_BIGMAP_ACTIVE(bigMapOn = bigMap, false);
}

void cheatsOff() {
    chaosStop();
    runWhenOff();
    weather = slow = traffic = walkers = filter = 0;
    setWeather(nullptr); applyGravity(); applySlowMotion(); setFilter();
    g::SET_SEETHROUGH(false); g::FORCE_GROUND_SNOW_PASS(false); g::SET_MOBILE_RADIO_ENABLED_DURING_GAMEPLAY(false); g::SET_MOBILE_PHONE_RADIO_STATE(false);
}

Page &worldPage() {
    static Page p, disaster;
    if (p.items.empty()) {
        p.title = "World"; disaster.title = "World / Disasters";
        remember("StopClock", &stopClock); remember("HideHud", &hideHud); remember("BigMap", &bigMap);
        for (bool *b : {&moon, &fastDays, &quake, &meteors, &hole, &thermal, &radio, &snowGround}) session(b);
        std::vector<std::string> hours;
        for (int h = 0; h < 24; ++h) hours.push_back((h < 10 ? "0" : "") + std::to_string(h) + ":00");
        disaster.items = {
            toggle("Meteor shower", "Explosions rain down around you.", &meteors), toggle("Black hole", "Opens in front of you and swallows cars and people.", &hole),
            toggle("Earthquake", "Everything shakes and slides.", &quake),
            action("Blow up every car nearby", "All of them. Yours is safe.", [] { int n = 0; for (int car : nearbyCars(80)) if (n++ < 20) g::EXPLODE_VEHICLE(car, true, false); }),
            action("Launch every car nearby", "Up they go.", [] { for (int car : nearbyCars(80)) g::SET_ENTITY_VELOCITY(car, 0, 0, 30.0f + dice(20)); }),
            action("Clear the area", "Removes wrecks, cars and people around you.", [] { const Vec3 a = g::GET_ENTITY_COORDS(me(), false); g::CLEAR_AREA(a.x, a.y, a.z, 120, true, false, false, false); }),
        };
        p.items = {
            choice("Weather", "Changes right away.", &weather, WEATHER_NAMES, [] { setWeather(nullptr); }),
            choice("Time", "Changes right away.", &hour, hours, [] { g::SET_CLOCK_TIME(hour, 0, 0); }),
            toggle("Stop the clock", "Time of day stays where it is.", &stopClock), toggle("Fast days", "A whole day in under a minute.", &fastDays),
            link("Disasters", "Meteors, black hole, earthquake.", &disaster),
            toggle("Low gravity", "Cars float like on the moon.", &moon, applyGravity),
            choice("Slow motion", "Slows the whole game down.", &slow, {"Off", "A little", "A lot", "Bullet time"}, applySlowMotion),
            choice("Traffic", "Takes a few seconds to change.", &traffic, {"Normal", "None", "A few", "Packed"}, [] {}), choice("People on the street", "Takes a few seconds to change.", &walkers, {"Normal", "None", "A few", "Packed"}, [] {}),
            choice("Screen filter", "Just for looks.", &filter, {"Off", "Old movie", "Cold", "Trippy", "High contrast", "Beast", "Very dark"}, setFilter),
            toggle("Thermal vision", "See heat through the dark.", &thermal, [] { g::SET_SEETHROUGH(thermal); }), toggle("Snow on the ground", "Best with Christmas weather.", &snowGround, [] { g::FORCE_GROUND_SNOW_PASS(snowGround); }),
            toggle("Radio on foot", "Music everywhere you walk.", &radio, [] { g::SET_MOBILE_RADIO_ENABLED_DURING_GAMEPLAY(radio); g::SET_MOBILE_PHONE_RADIO_STATE(radio); }),
            action("Next song", "Skips to the next track.", [] { g::SKIP_RADIO_FORWARD(); }),
            toggle("Hide the HUD", "Clean screen for videos. The menu still shows.", &hideHud), toggle("Big map", "Makes the corner map larger.", &bigMap),
        };
        modLinks(p, In::World);
    }
    p.open = [](Page &) { hour = g::GET_CLOCK_HOURS(); };
    return p;
}
