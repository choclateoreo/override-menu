// Storms: Florida weather. One storm at a time, each a short list of stages; the tick blows things about to match.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace {                                    // several of these files use the same names
enum Storm { NONE, HURRICANE, TORNADO, FLOOD, THUNDER, HEAT, SAND };
struct Stage { int seconds; const char *name, *weather; float force; };
static const Stage STAGES[][7] = {
    {},
    {{30, "Breeze", "CLOUDS", 0.15f}, {30, "Rising wind", "OVERCAST", 0.4f}, {30, "Heavy rain", "RAIN", 0.65f}, {60, "Full storm", "THUNDER", 1},
     {30, "The eye", "EXTRASUNNY", 0}, {50, "Back side", "THUNDER", 1}, {30, "Clearing", "CLEARING", 0.25f}},
    {{120, "On the ground", "THUNDER", 0.45f}},
    {{30, "Rising water", "RAIN", 0.3f}, {90, "Flood", "THUNDER", 0.6f}, {30, "Draining", "CLEARING", 0.15f}},
    {{90, "Lightning", "THUNDER", 0.35f}},
    {{150, "Heat wave", "EXTRASUNNY", 0}},
    {{20, "Dust rising", "SMOG", 0.35f}, {80, "Sandstorm", "FOGGY", 0.75f}},
};
static const char *NAMES[] = {"", "Hurricane", "Tornado", "Flood", "Thunderstorm", "Heat wave", "Sandstorm"};
static const char *COLUMN[] = {"prop_barrel_02a", "prop_box_wood02a", "prop_roadcone02a", "prop_bin_01a"};

static Stuff stuff;
static int kind, stage = -1, strength = 1, bank, grip, filterId = -1, column[12], debris[4], eye, fires[4], fireAt;
static bool slippery, randoms, warned;
static float wind, turn;
static Vec3 eyeAt, flashAt, blown[4];
static unsigned long long stageEnd, nextPush, nextStrike, flashEnd, nextSecond, nextRandom;
static std::vector<int> tired;

static float power() { return strength == 0 ? 0.6f : strength == 1 ? 1.0f : 1.6f; }
static float force() { return kind && stage >= 0 ? STAGES[kind][stage].force : 0; }

static void setGrip(int car) {
    if (car == grip) return;
    if (grip && g::DOES_ENTITY_EXIST(grip)) g::SET_OVERRIDE_TRACTION_LOSS_MULTIPLIER(grip, 1.0f);
    grip = car;
    if (car) g::SET_OVERRIDE_TRACTION_LOSS_MULTIPLIER(car, 2.5f);
}

static void stop() {
    setGrip(0);
    if (!kind) return;
    const int was = kind;
    kind = NONE; stage = -1; eye = 0; flashEnd = 0; tired.clear();
    std::fill(std::begin(column), std::end(column), 0); std::fill(std::begin(debris), std::end(debris), 0);
    stuff.clear();
    for (int &fire : fires) { if (fire) g::REMOVE_SCRIPT_FIRE(fire); fire = 0; }
    setWeather(nullptr);
    g::SET_WIND_SPEED(-1.0f); g::SET_WIND_DIRECTION(-1.0f);
    g::STOP_GAMEPLAY_CAM_SHAKING(true);
    if (was == FLOOD) g::WATER_OVERRIDE_SET_STRENGTH(0.0f);
    if (filterId != -1 && g::GET_TIMECYCLE_MODIFIER_INDEX() == filterId) { g::SET_TIMECYCLE_MODIFIER_STRENGTH(1.0f); g::CLEAR_TIMECYCLE_MODIFIER(); }
    filterId = -1;
    activityEnd();
    if (bank && !g::IS_PLAYER_DEAD(g::PLAYER_ID()) && pay(bank)) toast("Storm chaser pay: " + money(bank) + ".");
    bank = 0;
}

static void enterStage(int next) {
    stage = next;
    const Stage &s = STAGES[kind][stage];
    stageEnd = playMs() + s.seconds * 1000ULL;
    setWeather(s.weather);
    wind = s.force * power();
    if (kind == HURRICANE && stage == 5) turn += 3.14159f;      // the back side blows the other way
    g::SET_WIND_SPEED(std::min(12.0f, 12 * wind)); g::SET_WIND_DIRECTION(turn);
    if (s.force >= 0.3f) { g::SHAKE_GAMEPLAY_CAM("DRUNK_SHAKE", 0.3f * wind); g::SET_GAMEPLAY_CAM_SHAKE_AMPLITUDE(0.3f * wind); }
    else g::STOP_GAMEPLAY_CAM_SHAKING(true);
    if (kind == HURRICANE && stage) toast(stage == 4 ? "The eye of the storm. The back side is coming." : std::string(s.name) + ".");
}

static void start(int which) {
    if (!activityStart(NAMES[which], stop)) return;
    stop();
    kind = which; warned = false; turn = dice(628) / 100.0f;
    nextStrike = playMs() + 3000; nextPush = 0;
    enterStage(0);
    const Vec3 mine = myPlace();
    if (kind == TORNADO) {
        eyeAt = vec(mine.x + std::sin(turn) * 90, mine.y + std::cos(turn) * 90, mine.z);
        turn += 3.14159f;
        eye = stuff.blip(eyeAt, 1, 1, "Tornado");
    }
    if (kind == FLOOD) {
        g::WATER_OVERRIDE_SET_OCEANWAVEMINAMPLITUDE(2 * power()); g::WATER_OVERRIDE_SET_OCEANWAVEAMPLITUDE(4 * power());
        g::WATER_OVERRIDE_SET_OCEANWAVEMAXAMPLITUDE(6 * power()); g::WATER_OVERRIDE_SET_SHOREWAVEMAXAMPLITUDE(3 * power());
        g::WATER_OVERRIDE_SET_SHOREWAVEAMPLITUDE(2 * power()); g::WATER_OVERRIDE_SET_STRENGTH(1.0f);
    }
    if (kind == HEAT && g::GET_TIMECYCLE_MODIFIER_INDEX() == -1) {       // never over the player's own filter
        g::SET_TIMECYCLE_MODIFIER("drug_flying_base"); g::SET_TIMECYCLE_MODIFIER_STRENGTH(0.3f);
        filterId = g::GET_TIMECYCLE_MODIFIER_INDEX();
    }
}

static void shove(int e, float x, float y, float z) { g::APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS(e, 1, x, y, z, false, false, true, false); }

// Four times a second, at most 12 things.
static void gusts() {
    const float gust = wind * (0.4f + dice(100) / 80.0f), x = std::sin(turn) * gust * 2.5f, y = std::cos(turn) * gust * 2.5f;
    int left = 12;
    for (int car : nearbyCars(40)) if (left > 0 && g::DOES_ENTITY_EXIST(car)) { shove(car, x, y, 0.1f); --left; }
    for (int ped : nearbyPeds(30)) {
        if (left <= 0 || !alive(ped) || isMine(ped)) continue;
        if (wind >= 0.8f && !dice(8)) g::SET_PED_TO_RAGDOLL(ped, 1500, 2000, 0, false, false, false);
        shove(ped, x, y, 0.2f); --left;
    }
    if (myCar()) shove(myCar(), x * 0.5f, y * 0.5f, 0);
    else if (wind >= 1.4f && !dice(20)) g::SET_PED_TO_RAGDOLL(me(), 1200, 1500, 0, false, false, false);
}

static void suck(int e, float lift) {
    const Vec3 at = g::GET_ENTITY_COORDS(e, false);
    const float dx = eyeAt.x - at.x, dy = eyeAt.y - at.y, d = std::max(1.0f, std::hypot(dx, dy)), k = power() * 4;
    if (d < 35) shove(e, (dx + dy) / d * k, (dy - dx) / d * k, lift * power());
}

static void tornado(float dt, Vec3 mine, bool push) {
    const float away = std::hypot(mine.x - eyeAt.x, mine.y - eyeAt.y);
    if (away > 150) turn = std::atan2(mine.x - eyeAt.x, mine.y - eyeAt.y);
    else turn += (dice(101) - 50) * 0.03f * dt;
    eyeAt.x += std::sin(turn) * 7 * dt; eyeAt.y += std::cos(turn) * 7 * dt;
    if (playMs() >= nextSecond) {
        float ground = eyeAt.z;
        if (g::GET_GROUND_Z_FOR_3D_COORD(eyeAt.x, eyeAt.y, mine.z + 80, &ground, false, false)) eyeAt.z = ground;
        if (eye) g::SET_BLIP_COORDS(eye, eyeAt.x, eyeAt.y, eyeAt.z);
        if (away < 90) bank = std::min(25000, bank + static_cast<int>((away < 20 ? 400 : away < 45 ? 150 : 40) * power()));
    }
    const float spin = static_cast<float>(playMs() % 62832) / 1000.0f * 4;
    for (int i = 0; i < 12; ++i) if (column[i] && g::DOES_ENTITY_EXIST(column[i])) {
        const float a = spin + i * 2.1f, r = 1.5f + i * 0.6f;
        g::SET_ENTITY_COORDS_NO_OFFSET(column[i], eyeAt.x + std::sin(a) * r, eyeAt.y + std::cos(a) * r, eyeAt.z + 1 + i * 2.5f, false, false, false);
    }
    if (away < 50 && !warned) { warned = true; bigText("Tornado close", "Get away or hold on."); }
    else if (away > 90) warned = false;
    if (push && away < 75) {
        int left = 12;
        for (int car : nearbyCars(60)) if (left > 0 && g::DOES_ENTITY_EXIST(car)) { suck(car, 5); --left; }
        for (int ped : nearbyPeds(40)) {
            if (left <= 0 || !alive(ped) || isMine(ped)) continue;
            if (apart(g::GET_ENTITY_COORDS(ped, false), eyeAt) < 25) { g::SET_PED_TO_RAGDOLL(ped, 2000, 2500, 0, false, false, false); suck(ped, 6); --left; }
        }
        if (away < 20) {
            if (!myCar()) g::SET_PED_TO_RAGDOLL(me(), 1500, 2000, 0, false, false, false);
            suck(myCar() ? myCar() : me(), 4);
        }
    }
    hudLine("Tornado " + std::to_string(static_cast<int>(away)) + " m away", away < 50 ? PINK : WHITE);
    if (bank) hudLine("Chase pay " + money(bank), PINK);
}

static void flyDebris(float dt, Vec3 mine) {
    const float x = std::sin(turn), y = std::cos(turn);
    for (int i = 0; i < 4; ++i) {
        if (!debris[i] || !g::DOES_ENTITY_EXIST(debris[i])) continue;
        Vec3 &at = blown[i];
        at.x += x * 20 * wind * dt; at.y += y * 20 * wind * dt;
        if (std::hypot(at.x - mine.x, at.y - mine.y) > 40) {          // back upwind
            const float side = static_cast<float>(dice(31) - 15);
            at = vec(mine.x - x * 30 + y * side, mine.y - y * 30 - x * side, mine.z + 0.5f + dice(5));
        }
        g::SET_ENTITY_COORDS_NO_OFFSET(debris[i], at.x, at.y, at.z + std::sin(static_cast<float>(playMs() % 62832) / 200.0f + i), false, false, false);
    }
}

// One prop a frame. Loading a model lets frames pass, so the storm may be gone when it returns.
static void spawn(int *slots, int n, const char *model) {
    for (int i = 0; i < n; ++i) {
        if (slots[i]) continue;
        const int was = kind;
        const int e = stuff.prop(model ? model : COLUMN[i % 4], vec(eyeAt.x, eyeAt.y, eyeAt.z - 50));
        if (!e) return;
        if (kind != was) return stuff.drop(e);
        g::SET_ENTITY_COLLISION(e, false, false);
        slots[i] = e;
        return;
    }
}

static void lightning(Vec3 mine) {
    nextStrike = playMs() + static_cast<int>((3000 + dice(5000)) / power());
    const float a = dice(628) / 100.0f, far_ = 14.0f + dice(30);
    flashAt = vec(mine.x + std::sin(a) * far_, mine.y + std::cos(a) * far_, mine.z);
    if (!dice(3)) for (int car : nearbyCars(50)) {
        if (!g::DOES_ENTITY_EXIST(car) || distanceTo(car) < 12) continue;
        flashAt = g::GET_ENTITY_COORDS(car, false);
        int &fire = fires[fireAt++ % 4];
        if (fire) g::REMOVE_SCRIPT_FIRE(fire);
        fire = g::START_SCRIPT_FIRE(flashAt.x, flashAt.y, flashAt.z, 5, true);
        break;
    }
    g::ADD_EXPLOSION(flashAt.x, flashAt.y, flashAt.z, 0, 0.3f, true, false, 0.5f, false);
    flashEnd = playMs() + 150;
}

static void warnAndStart() {
    static const int PICK[] = {HURRICANE, TORNADO, FLOOD, THUNDER};
    const int which = PICK[dice(4)];
    start(which);
    if (kind) bigText("Weather alert", std::string(NAMES[which]) + " warning for your area.", 6000);
}

static void tick() {
    static unsigned long long last;
    const unsigned long long now = playMs();
    if (randoms && !kind) {
        if (!nextRandom) nextRandom = now + 300000 + dice(420000);
        else if (now >= nextRandom && !activityOn()) { nextRandom = 0; warnAndStart(); }
    } else nextRandom = 0;
    if (!kind) {
        if ((slippery && now >= nextSecond) || grip) {
            if (now < nextSecond) return;
            nextSecond = now + 1000;
            setGrip(slippery && g::GET_RAIN_LEVEL() > 0.2f ? myCar() : 0);
        }
        return;
    }
    const float dt = std::min(0.1f, static_cast<float>(now - last) / 1000.0f);
    last = now;
    if (now >= stageEnd) {
        if (stage + 1 >= 7 || !STAGES[kind][stage + 1].seconds) {
            toast(std::string("The ") + (kind == HEAT ? "heat wave" : kind == TORNADO ? "tornado" : kind == FLOOD ? "flood" : kind == SAND ? "sandstorm" : kind == THUNDER ? "thunderstorm" : "hurricane") + " has passed.");
            return stop();
        }
        enterStage(stage + 1);
    }
    const bool push = now >= nextPush;
    if (push) nextPush = now + 250;
    const Vec3 mine = myPlace();
    if (kind == TORNADO) { spawn(column, 12, nullptr); if (!kind) return; tornado(dt, mine, push); }
    else {
        std::string part = STAGES[kind][stage].name;
        if (part == NAMES[kind]) part.clear();
        else { part[0] = static_cast<char>(part[0] - 'A' + 'a'); part = ", " + part; }
        hudLine(NAMES[kind] + part, PINK);
        if (kind != HEAT) hudBar("Wind", std::min(1.0f, wind));
        if (push && wind >= 0.3f) gusts();
    }
    if ((kind == HURRICANE && force() >= 0.6f) || (kind == SAND && force() >= 0.6f)) {
        spawn(debris, 4, "prop_box_wood02a");
        if (!kind) return;
        flyDebris(dt, mine);
    } else for (int &e : debris) if (e) { stuff.drop(e); e = 0; }          // no junk left hanging in the eye
    if (now >= nextStrike && (kind == THUNDER || (kind == HURRICANE && force() >= 1))) lightning(mine);
    if (now < flashEnd) g::DRAW_LIGHT_WITH_RANGE(flashAt.x, flashAt.y, flashAt.z + 4, 255, 255, 255, 60, 20);
    if (kind == FLOOD && push) {
        float level = 0;
        const float x = mine.x + dice(61) - 30, y = mine.y + dice(61) - 30;
        if (g::GET_WATER_HEIGHT(x, y, mine.z, &level)) g::MODIFY_WATER(x, y, 12, 1.5f * power());
    }
    if (kind == HEAT) {
        if (push) { tired = nearbyPeds(30); if (tired.size() > 12) tired.resize(12); }
        for (int ped : tired) if (g::DOES_ENTITY_EXIST(ped)) g::SET_PED_MOVE_RATE_OVERRIDE(ped, 0.7f);
        g::SET_PED_MOVE_RATE_OVERRIDE(me(), 0.85f);
    }
    if (now >= nextSecond) {
        nextSecond = now + 1000;
        setGrip(kind == FLOOD || (slippery && force() >= 0.6f && kind != SAND) ? myCar() : 0);
    }
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Storms";
        p.items = {
            action("Hurricane", "Builds up, goes calm in the eye, then returns.", [] { start(HURRICANE); }),
            action("Tornado", "Wanders around. Stay close to earn money.", [] { start(TORNADO); }),
            action("Flood", "Big waves, heavy rain and slippery roads.", [] { start(FLOOD); }),
            action("Thunderstorm", "Lightning strikes near you and sets fires.", [] { start(THUNDER); }),
            action("Heat wave", "Hazy sun and tired people.", [] { start(HEAT); }),
            action("Sandstorm", "Thick dust, hard wind and flying junk.", [] { start(SAND); }),
            action("Quit the storm", "Puts the weather back.", [] { if (kind) stop(); else toast("No storm is running."); }),
            choice("Strength", "How hard the next storm hits.", &strength, {"Gentle", "Strong", "Extreme"}, [] {}),
            toggle("Slippery roads", "Rain makes your car slide.", &slippery),
            toggle("Random storms", "A storm rolls in now and then, with a warning.", &randoms),
        };
        remember("ModStormsSlippery", &slippery); remember("ModStormsRandom", &randoms);
        rememberNumber("ModStormsStrength", &strength, 3);
    }
    return p;
}
}
const Mod stormsMod = {"Storms", "Hurricanes, tornadoes, floods and lightning.", In::World, page, tick, stop};
