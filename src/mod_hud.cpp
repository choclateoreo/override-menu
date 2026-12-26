// GTA 6 screen: a quiet HUD that only shows what just changed, drawn like the wheel.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace {                                    // several of these files use the same names
struct Fade {                                  // in quickly, out slowly, by the clock so any frame rate looks the same
    unsigned long long from = 0, until = 0;
    void show(int ms) { const auto t = playMs(); if (t >= until) from = t; until = std::max(until, t + ms); }
    float a() const { const auto t = playMs(); return t >= until ? 0 : std::min({1.0f, (t - from) / 200.0f, (until - t) / 400.0f}); }
};

static bool bars = true, cashOn = true, speedOn = true, placeOn = true, hits = true, cards = true, compass;
static Fade barFade, cashFade, placeFade, hitFade, hurtFade, cardFade;
static float health = 1, armor, lastHealth = -1, lastArmor, hurtAt;
static int lastCash, change, target, targetHealth, starsWere;
static bool cashSeen, phoneWas, markerWas;
static const char *zone = "";
static char zoneWas[16];
static std::string place, cardTitle, cardText;
static unsigned long long slowAt, zoneAt;

static void stop() {
    barFade = cashFade = placeFade = hitFade = hurtFade = cardFade = {};
    lastHealth = -1; cashSeen = phoneWas = markerWas = false; zoneWas[0] = 0; target = starsWere = 0; slowAt = zoneAt = 0;
}

static int alpha(float a, int most = 255) { return static_cast<int>(a * most); }
static void box(float x, float y, float w, float h, Tint c, int a) { g::DRAW_RECT(x, y, w, h, c.r, c.g, c.b, a, false); }
static void text(const std::string &t, float x, float y, float size, Tint c, float a, int align = 0) { drawText(t, x, y, size, 4, c.r, c.g, c.b, alpha(a), align); }

static void card(const char *title, const std::string &body) { cardTitle = title; cardText = body; cardFade = {}; cardFade.show(4000); }

static void timeCard() {
    static constexpr struct { const char *type, *name; } SKY[] = {{"EXTRASUNNY", "Sunny"}, {"CLEAR", "Clear"}, {"CLOUDS", "Cloudy"}, {"OVERCAST", "Overcast"}, {"SMOG", "Hazy"},
        {"FOGGY", "Foggy"}, {"RAIN", "Rain"}, {"THUNDER", "Thunderstorm"}, {"CLEARING", "Clearing up"}, {"SNOW", "Snow"}, {"XMAS", "Snow"}};
    const unsigned now = g::GET_PREV_WEATHER_TYPE_HASH_NAME();
    const char *sky = "Fair";
    for (const auto &w : SKY) if (joaat(w.type) == now) sky = w.name;
    const int minute = g::GET_CLOCK_MINUTES();
    card(sky, std::to_string(g::GET_CLOCK_HOURS()) + (minute < 10 ? ":0" : ":") + std::to_string(minute));
}

static bool hidden() {
    static const bool *off = nullptr;          // the World page's "Hide the HUD"
    static bool looked = false;
    if (!looked) {
        looked = true;
        const auto find = [](auto &&self, Page &p, int deep) -> void {
            for (const Item &i : p.items) {
                if (i.label == "Hide the HUD") off = i.on;
                else if (i.link && deep) self(self, *i.link, deep - 1);
            }
        };
        find(find, worldPage(), 2);
    }
    return off && *off;
}

// What changed. Cheap things every frame, the rest a few times a second.
static void sense(int ped, int car) {
    const int most = g::GET_ENTITY_MAX_HEALTH(ped);
    health = std::clamp((g::GET_ENTITY_HEALTH(ped) - 100) / std::max(1.0f, most - 100.0f), 0.0f, 1.0f);
    armor = std::clamp(g::GET_PED_ARMOUR(ped) / 100.0f, 0.0f, 1.0f);
    const bool hurt = lastHealth >= 0 && (health < lastHealth - 0.001f || armor < lastArmor - 0.001f);
    if (lastHealth >= 0 && (std::fabs(health - lastHealth) > 0.001f || std::fabs(armor - lastArmor) > 0.001f)) barFade.show(4000);
    lastHealth = health; lastArmor = armor;
    if (health < 0.99f || g::IS_PED_SHOOTING(ped) || g::IS_PED_IN_MELEE_COMBAT(ped)) barFade.show(3000);

    if (hits && hurt) for (const int p : closestPeds(60)) {
        if (!g::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(ped, p, true)) continue;
        const Vec3 them = g::GET_ENTITY_COORDS(p, false), mine = myPlace();
        hurtAt = std::atan2(mine.x - them.x, them.y - mine.y) - g::GET_GAMEPLAY_CAM_ROT(2).z * 0.0174533f;
        hurtFade = {}; hurtFade.show(1200);
        g::CLEAR_ENTITY_LAST_DAMAGE_ENTITY(ped);
        break;
    }
    if (hits && !car && held(25)) {            // aiming: watch whoever is in the sights
        int at = 0;
        if (g::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(g::PLAYER_ID(), &at) && g::IS_ENTITY_A_PED(at)) {
            const int now = g::GET_ENTITY_HEALTH(at);
            if (at == target && now < targetHealth) { hitFade = {}; hitFade.show(450); }
            target = at; targetHealth = now;
        }
    } else if (target && g::DOES_ENTITY_EXIST(target) && g::GET_ENTITY_HEALTH(target) < targetHealth) { hitFade = {}; hitFade.show(450); target = 0; }

    if (playMs() < slowAt) return;
    slowAt = playMs() + 250;
    const bool first = !cashSeen;              // a marker that was already there is not news
    const int cash = cashNow();
    if (cashSeen && cash != lastCash) {
        change = cashFade.a() > 0 ? change + cash - lastCash : cash - lastCash;
        cashFade.show(4000);
    }
    lastCash = cash; cashSeen = true;
    if (cards) {
        const bool phone = g::IS_PED_RUNNING_MOBILE_PHONE_TASK(ped), marker = g::IS_WAYPOINT_ACTIVE();
        const int stars = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
        if (!first && marker && !markerWas) card("Objective", "Get to your map marker.");
        if (starsWere && !stars && nowMs() - calmedAt > 1000) card("All clear", "You lost the police.");
        if (phone && !phoneWas) timeCard();
        phoneWas = phone; markerWas = marker; starsWere = stars;
    }
    if (!placeOn || playMs() < zoneAt) return;
    zoneAt = playMs() + 1500;
    const Vec3 at = myPlace();
    zone = g::GET_NAME_OF_ZONE(at.x, at.y, at.z);
    if (!zone || !std::strncmp(zone, zoneWas, sizeof zoneWas - 1)) return;
    strncpy_s(zoneWas, zone, _TRUNCATE);
    const char *name = g::GET_FILENAME_FOR_AUDIO_CONVERSATION(zoneWas);
    if (!name || !std::strcmp(name, "NULL")) return;
    place = name; placeFade = {}; placeFade.show(4500);
}

static void draw(int car) {
    const float k = 1.7778f * squash();        // 1 on a 16:9 screen; the map is bottom left
    if (const float a = barFade.a(); bars && a > 0) {
        const float w = 0.14f * k, left = 0.016f * k;
        const auto bar = [&](float y, float full, Tint c) {
            box(left + w / 2, y, w, 0.008f, DARK, alpha(a, 190));
            if (full > 0) box(left + w * full / 2, y, w * full, 0.008f, c, alpha(a));
        };
        bar(0.790f, health, health < 0.3f ? PINK : WHITE);
        if (armor > 0) bar(0.777f, armor, GREY);
    }
    if (const float a = cashFade.a(); cashOn && a > 0) {
        const float x = 0.985f + (1 - std::min(1.0f, (playMs() - cashFade.from) / 250.0f)) * 0.06f;
        text(money(lastCash), x, 0.140f, 0.5f, WHITE, a, 2);
        text((change < 0 ? "-" : "+") + money(std::abs(change)), x, 0.172f, 0.4f, change < 0 ? WHITE : PINK, a, 2);
    }
    if (speedOn && car) {
        const int mph = static_cast<int>(g::GET_ENTITY_SPEED(car) * 2.23694f);
        text(std::to_string(mph), 0.172f * k, 0.925f, 0.75f, WHITE, 1);
        text("mph", 0.172f * k, 0.968f, 0.3f, GREY, 1);
    }
    if (const float a = placeFade.a(); placeOn && a > 0) text(place, 0.172f * k, 0.88f, 0.55f, WHITE, a);
    if (const float a = hitFade.a(); hits && a > 0)
        for (const float dx : {-1.0f, 1.0f}) for (const float dy : {-1.0f, 1.0f}) box(0.5f + dx * 0.012f * squash(), 0.5f + dy * 0.012f, 0.004f * squash(), 0.004f, WHITE, alpha(a));
    if (const float a = hurtFade.a(); hits && a > 0)
        for (const float side : {-0.12f, 0.0f, 0.12f}) box(0.5f - std::sin(hurtAt + side) * 0.13f * squash(), 0.5f - std::cos(hurtAt + side) * 0.13f, 0.007f * squash(), 0.007f, PINK, alpha(a));
    if (const float a = cardFade.a(); cards && a > 0) {
        const float w = 0.2f * k;
        box(0.5f, 0.12f, w, 0.064f, DARK, alpha(a, 210));
        box(0.5f - w / 2, 0.12f, 0.004f * k, 0.064f, PINK, alpha(a));
        text(cardTitle, 0.5f, 0.092f, 0.42f, PINK, a, 1);
        text(cardText, 0.5f, 0.12f, 0.36f, WHITE, a, 1);
    }
    if (compass) {
        static constexpr const char *WAY[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
        const float facing = -g::GET_GAMEPLAY_CAM_ROT(2).z;
        box(0.5f, 0.033f, 0.22f * k, 0.028f, DARK, 150);
        box(0.5f, 0.05f, 0.002f * k, 0.008f, PINK, 255);
        for (int i = 0; i < 8; ++i) {
            const float off = std::remainder(i * 45.0f - facing, 360.0f);
            if (std::fabs(off) < 80) text(WAY[i], 0.5f + off / 80 * 0.1f * k, 0.019f, 0.36f, i ? WHITE : PINK, 1 - std::fabs(off) / 120, 1);
        }
    }
}

static void tick() {
    const int car = myCar();
    sense(me(), car);
    if (hidden() || handsBusy()) return;
    if (cashOn) g::HIDE_HUD_COMPONENT_THIS_FRAME(3);      // the game's own money and area name
    if (placeOn) g::HIDE_HUD_COMPONENT_THIS_FRAME(7);
    draw(car);
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "GTA 6 screen";
        const struct { const char *label, *hint, *key; bool *on, keep; } ROWS[] = {
            {"Health bars", "Above the map, only when it matters.", "ModHudBars", &bars, true},
            {"Money", "Shows your cash when it changes.", "ModHudCash", &cashOn, true},
            {"Speed", "Your speed beside the map while driving.", "ModHudSpeed", &speedOn, true},
            {"Area names", "Names each area as you enter it.", "ModHudPlace", &placeOn, true},
            {"Hit markers", "Shows your hits and where you're hit from.", "ModHudHits", &hits, true},
            {"Message cards", "Markers, lost police and your phone.", "ModHudCards", &cards, true},
            {"Compass", "A direction strip at the top.", "ModHudCompass", &compass, false}};
        for (const auto &r : ROWS) {
            remember(r.key, r.on, r.keep);
            p.items.push_back(toggle(r.label, r.hint, r.on));
        }
        p.items.push_back(action("Check the time", "Shows the time and the weather.", [] { if (needSix()) timeCard(); }));
    }
    return p;
}
}
const Mod hudMod = {"GTA 6 screen", "Health, money, speed and place names in the new style.", In::Six, page, tick, stop};
