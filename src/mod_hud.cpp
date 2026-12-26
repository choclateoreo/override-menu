// GTA 6 screen: a quiet HUD that only shows what just changed, drawn like the wheel.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {                                    // several of these files use the same names
struct Fade {                                  // in quickly, out slowly, by the clock so any frame rate looks the same
    unsigned long long from = 0, until = 0;
    void show(int ms) { const auto t = playMs(); if (t >= until) from = t; until = std::max(until, t + ms); }
    float a() const { const auto t = playMs(); return t >= until ? 0 : std::min({1.0f, (t - from) / 200.0f, (until - t) / 400.0f}); }
};

static bool bars = true, cashOn = true, speedOn = true, placeOn = true, hits = true, cards = true, compass;
static int style;                              // 0 full, 1 minimal, 2 the game's own screen
static Fade barFade, cashFade, placeFade, hitFade, killFade, hurtFade, cardFade, goalFade;
static float health = 1, armor, lastHealth = -1, lastArmor, hurtAt, toGoal, goalWay;
static int lastCash, fromCash, change, target, targetHealth, starsWere, who;
static unsigned long long countAt, slowAt, placeAt;
static bool cashSeen, phoneWas, markerWas;
static unsigned streetWas; static std::string zone; static char zoneWas[16];
static std::string cardTitle, cardText;

static void stop() {
    barFade = cashFade = placeFade = hitFade = killFade = hurtFade = cardFade = goalFade = {};
    lastHealth = -1; cashSeen = phoneWas = markerWas = false; zoneWas[0] = 0; streetWas = 0; zone.clear(); target = starsWere = who = 0; toGoal = 0; slowAt = placeAt = 0;
}

static int alpha(float a, int most = 255) { return static_cast<int>(a * most); }
static void box(float x, float y, float w, float h, Tint c, int a) { g::DRAW_RECT(x, y, w, h, c.r, c.g, c.b, a, false); }
// Rounded ends from thin slices that never overlap, so see-through ones stay even. x is the left edge.
static void pill(float x, float y, float w, float h, float round, Tint c, int a) {
    const float e = std::min(w / 2, round * squash()), r = std::min(round, h / 2);
    const int steps = round > 0.008f ? 5 : 2;
    box(x + w / 2, y, w - 2 * e, h, c, a);
    for (int i = 0; i < steps; ++i) {
        const float in = (i + 0.5f) / steps, tall = h - 2 * r * (1 - std::sqrt(1 - (1 - in) * (1 - in)));
        for (const float at : {x + e * in, x + w - e * in}) box(at, y, e / steps, tall, c, a);
    }
}
static void soft(float x, float y, float w, float h, float round, float a) {      // the soft dark edge that keeps things readable on bright ground
    pill(x - 0.004f * squash(), y, w + 0.008f * squash(), h + 0.008f, round + 0.003f, DARK, alpha(a, 70));
    pill(x - 0.002f * squash(), y, w + 0.004f * squash(), h + 0.004f, round + 0.001f, DARK, alpha(a, 150));
}
static void text(const std::string &t, float x, float y, float size, Tint c, float a, int align = 0) {
    g::SET_TEXT_DROPSHADOW(2, 0, 0, 0, alpha(a));
    drawText(t, x, y, size, 4, c.r, c.g, c.b, alpha(a), align);
}
static void street(unsigned hash, float x, float y, float a) {      // the game holds street names by hash
    g::SET_TEXT_FONT(4); g::SET_TEXT_SCALE(0.0f, 0.5f); g::SET_TEXT_COLOUR(WHITE.r, WHITE.g, WHITE.b, alpha(a));
    g::SET_TEXT_CENTRE(false); g::SET_TEXT_RIGHT_JUSTIFY(false); g::SET_TEXT_WRAP(0.0f, 1.0f); g::SET_TEXT_DROPSHADOW(2, 0, 0, 0, alpha(a));
    g::BEGIN_TEXT_COMMAND_DISPLAY_TEXT("STRING");
    g::ADD_TEXT_COMPONENT_SUBSTRING_TEXT_LABEL_HASH_KEY(hash);
    g::END_TEXT_COMMAND_DISPLAY_TEXT(x, y, 0);
}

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
    if (ped != who) { stop(); who = ped; }      // another character has other money and health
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
    if (hits && !car) {                        // whoever was in your sights last: did that hurt, or finish them?
        if (target && g::DOES_ENTITY_EXIST(target)) {
            const int now = g::GET_ENTITY_HEALTH(target);
            if (now < targetHealth) {
                const bool down = g::IS_PED_DEAD_OR_DYING(target, true);
                Fade &mark = down ? killFade : hitFade;
                mark = {}; mark.show(down ? 900 : 450);
                if (down) target = 0;
            }
            targetHealth = now;
        }
        int at = 0;
        if (!held(25)) target = 0;
        else if (g::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(g::PLAYER_ID(), &at) && at != target && g::IS_ENTITY_A_PED(at) && !g::IS_PED_DEAD_OR_DYING(at, true))
            target = at, targetHealth = g::GET_ENTITY_HEALTH(at);
    }

    if (playMs() < slowAt) return;
    slowAt = playMs() + 250;
    const int cash = cashNow();
    if (cashSeen && cash != lastCash) {
        const bool up = cashFade.a() > 0;
        change = up ? change + cash - lastCash : cash - lastCash;
        fromCash = lastCash; countAt = playMs();
        cashFade.show(4000);
    }
    lastCash = cash; cashSeen = true;
    if (style) return;
    if (cards) {
        const bool phone = g::IS_PED_RUNNING_MOBILE_PHONE_TASK(ped);
        const int stars = g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID());
        if (starsWere && !stars && nowMs() - calmedAt > 1000) card("Out of sight", "They lost you for now.");
        if (phone && !phoneWas) timeCard();
        phoneWas = phone; starsWere = stars;
    }
    const Vec3 at = myPlace();
    const bool marker = g::IS_WAYPOINT_ACTIVE();
    toGoal = 0;
    if (marker) {
        const Vec3 to = g::GET_BLIP_INFO_ID_COORD(g::GET_FIRST_BLIP_INFO_ID(8));
        toGoal = std::hypot(to.x - at.x, to.y - at.y) / 1609.34f;
        goalWay = std::atan2(to.x - at.x, to.y - at.y) * 57.2958f;
        if (!markerWas) goalFade.show(6000);
    }
    markerWas = marker;
    if (!placeOn || playMs() < placeAt) return;
    placeAt = playMs() + 1500;
    int road = 0, crossing = 0;
    g::GET_STREET_NAME_AT_COORD(at.x, at.y, at.z, &road, &crossing);
    const char *code = g::GET_NAME_OF_ZONE(at.x, at.y, at.z);
    const bool newZone = code && std::strncmp(code, zoneWas, sizeof zoneWas - 1);
    if (newZone) {
        strncpy_s(zoneWas, code, _TRUNCATE);
        const char *name = g::GET_FILENAME_FOR_AUDIO_CONVERSATION(zoneWas);
        zone = name && std::strcmp(name, "NULL") ? name : "";
    }
    if (newZone || static_cast<unsigned>(road) != streetWas) {
        streetWas = road;
        placeFade = {}; placeFade.show(4500);
    }
}

static void draw(int car) {
    const float wide = squash(), k = 1.7778f * wide;      // k is 1 on a 16:9 screen; the map is bottom left
    const bool full = !style, on = style != 2;
    if (const float a = barFade.a(); bars && on && a > 0) {
        const float w = 0.14f * k, left = 0.016f * k;
        const bool low = health < 0.3f;
        const float beat = low ? 0.5f + 0.5f * std::sin(playMs() % 900 / 900.0f * 6.2832f) : 0;
        const auto bar = [&](float y, float h, float part, Tint c) {
            soft(left, y, w, h, h / 2, a);
            if (part > 0) pill(left, y, w * part, h, h / 2, c, alpha(a));
        };
        if (low) pill(left - 0.006f * wide, 0.790f, w + 0.012f * wide, 0.022f, 0.01f, PINK, alpha(a * beat, 90));
        bar(0.790f, 0.010f, health, low ? PINK : WHITE);
        if (armor > 0) bar(0.774f, 0.006f, armor, GREY);
    }
    if (const float a = cashFade.a(); cashOn && on && a > 0) {
        const float w = 0.115f * k, right = 0.985f + (1 - std::min(1.0f, (playMs() - cashFade.from) / 250.0f)) * 0.14f;
        const float t = std::min(1.0f, (playMs() - countAt) / 800.0f), eased = 1 - (1 - t) * (1 - t);
        pill(right - w, 0.140f, w, 0.076f, 0.014f, DARK, alpha(a, 205));
        text(money(fromCash + static_cast<int>((lastCash - fromCash) * eased)), right - 0.009f * k, 0.104f, 0.55f, WHITE, a, 2);
        text((change < 0 ? "-" : "+") + money(std::abs(change)), right - 0.009f * k, 0.142f, 0.38f, change < 0 ? WHITE : PINK, a, 2);
    }
    const float x = 0.170f * k;                   // the column beside the map
    if (speedOn && on && car) {
        const float mph = g::GET_ENTITY_SPEED(car) * 2.23694f;
        const int gear = g::GET_VEHICLE_CURRENT_DRIVE_GEAR(car);
        text(std::to_string(static_cast<int>(mph)), x, 0.900f, 0.8f, WHITE, 1);
        text("mph", x, 0.950f, 0.3f, WHITE, 0.75f);
        if (full) {
            text(gear > 0 ? "gear " + std::to_string(gear) : "reverse", x + 0.026f * k, 0.950f, 0.3f, WHITE, 0.75f);
            const float w = 0.075f * k, part = std::min(1.0f, mph / 150);
            soft(x, 0.979f, w, 0.005f, 0.0025f, 1);
            if (part > 0) pill(x, 0.979f, w * part, 0.005f, 0.0025f, part > 0.66f ? PINK : WHITE, 255);
        }
    }
    if (full && toGoal >= 0.1f) if (const float a = car ? 1.0f : goalFade.a(); a > 0) {
        char away[32]; std::snprintf(away, sizeof away, "Marker  %.1f mi", toGoal);
        text(away, x, 0.800f, 0.34f, PINK, a);
    }
    if (const float a = placeFade.a(); full && placeOn && a > 0) {
        if (streetWas) street(streetWas, x, 0.828f, a);
        text(zone, x, 0.862f, streetWas ? 0.34f : 0.5f, WHITE, streetWas ? a * 0.75f : a);
    }
    const bool kill = killFade.a() > 0;
    if (const float a = kill ? killFade.a() : hitFade.a(); hits && on && a > 0) {       // an X: small and white for a hit, wide and pink for a kill
        const float from = kill ? 0.010f : 0.008f, size = kill ? 0.0045f : 0.003f;
        for (const float dx : {-1.0f, 1.0f}) for (const float dy : {-1.0f, 1.0f}) for (int i = 0; i < (kill ? 4 : 3); ++i) {
            const float d = from + i * size * 0.9f;
            box(0.5f + dx * d * wide, 0.5f + dy * d, size * wide, size, kill ? PINK : WHITE, alpha(a));
        }
    }
    if (const float a = hurtFade.a(); hits && on && a > 0)
        for (int i = -5; i <= 5; ++i) {            // a short arc toward whoever it was, thickest in the middle
            const float turn = hurtAt + i * 0.05f, size = 0.009f - 0.001f * std::abs(i);
            box(0.5f - std::sin(turn) * 0.13f * wide, 0.5f - std::cos(turn) * 0.13f, size * wide, size, PINK, alpha(a, 235 - 30 * std::abs(i)));
        }
    if (const float a = cardFade.a(); a > 0) {
        const float w = 0.2f * k;
        pill(0.5f - w / 2, 0.122f, w, 0.070f, 0.014f, DARK, alpha(a, 215));
        pill(0.5f - 0.015f * k, 0.150f, 0.03f * k, 0.004f, 0.002f, PINK, alpha(a));
        text(cardTitle, 0.5f, 0.091f, 0.42f, PINK, a, 1);
        text(cardText, 0.5f, 0.120f, 0.36f, WHITE, a, 1);
    }
    if (full && compass) {
        static constexpr const char *WAY[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
        const float facing = -g::GET_GAMEPLAY_CAM_ROT(2).z, half = 0.11f * k;
        const auto where = [&](float deg) { return std::remainder(deg - facing, 360.0f); };
        for (int i = 0; i < 24; ++i) {
            const float off = where(i * 15.0f);
            if (std::fabs(off) >= 80) continue;
            const float at = 0.5f + off / 80 * half, a = 1 - std::fabs(off) / 90;
            if (i % 3) box(at, 0.033f, 0.0016f * k, 0.008f, WHITE, alpha(a, 170));
            else text(WAY[i / 3], at, 0.018f, 0.34f, i ? WHITE : PINK, a, 1);
        }
        pill(0.5f - 0.006f * k, 0.052f, 0.012f * k, 0.004f, 0.002f, WHITE, 230);
        if (toGoal >= 0.1f) if (const float off = where(goalWay); std::fabs(off) < 80) pill(0.5f + off / 80 * half - 0.004f * k, 0.060f, 0.008f * k, 0.008f, 0.004f, PINK, 255);
    }
}

static void tick() {
    const int car = myCar();
    sense(me(), car);
    if (hidden() || handsBusy()) return;
    if (style != 2) {
        if (cashOn) g::HIDE_HUD_COMPONENT_THIS_FRAME(3);      // the game's own money, area name and street name
        if (placeOn && !style) { g::HIDE_HUD_COMPONENT_THIS_FRAME(7); g::HIDE_HUD_COMPONENT_THIS_FRAME(9); }
    } else if (cardFade.a() <= 0) return;                     // Off: only a card you asked for
    draw(car);
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "GTA 6 screen";
        rememberNumber("ModHudStyle", &style, 3);
        p.items.push_back(choice("Screen style", "Everything, just the basics, or the game's own.", &style, {"Full", "Minimal", "Off"}, [] { stop(); }));
        const struct { const char *label, *hint, *key; bool *on, keep; } ROWS[] = {
            {"Health bars", "Above the map, only when it matters.", "ModHudBars", &bars, true},
            {"Money", "Shows your cash when it changes.", "ModHudCash", &cashOn, true},
            {"Speed", "Your speed beside the map while driving.", "ModHudSpeed", &speedOn, true},
            {"Area names", "Names the street and area you're on.", "ModHudPlace", &placeOn, true},
            {"Hit markers", "Shows your hits and where you're hit from.", "ModHudHits", &hits, true},
            {"Message cards", "Lost police, and the time on your phone.", "ModHudCards", &cards, true},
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
