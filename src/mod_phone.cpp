// Phone: A phone in your hand with maps, bank and contacts.
#include "mods.h"
#include "natives.h"
#define NOMINMAX
#include <algorithm>
#include <cstdio>
#include <windows.h>

namespace {                                    // several of these files use the same names
const char *const APPS[9] = {"Maps", "Bank", "Weather", "Camera", "Social", "Contacts", "Jobs", "Notes", "Settings"};
enum { MAPS, BANK, WEATHER, CAMERA, SOCIAL, CONTACTS, JOBS, NOTES, SETTINGS };
const char *const DICT = "cellphone@", *const ANIM = "cellphone_text_read_base";

struct Spot { int kind; float x, y, z; };
const char *const PLACES[] = {"Hospital", "Police", "Gas station", "Mod shop", "Home", "Clear route"};
const Spot SPOTS[] = {
    {0, 298, -584, 43}, {0, 340, -1396, 32}, {0, -449, -340, 34}, {0, 1839, 3672, 34}, {0, -247, 6331, 32},
    {1, 425, -979, 30}, {1, -1096, -834, 19}, {1, 360, -1584, 29}, {1, 1853, 3686, 34}, {1, -448, 6012, 31},
    {2, 265, -1261, 29}, {2, -724, -935, 19}, {2, 1208, -1402, 35}, {2, 2005, 3774, 32}, {2, 1687, 4929, 42}, {2, 175, 6602, 32}, {2, -2096, -320, 13},
    {3, -337, -137, 39}, {3, -1155, -2007, 13}, {3, 731, -1088, 22}, {3, 1175, 2640, 38}, {3, 110, 6626, 31},
};

Stuff stuff;
bool open, hold = true, posing, animated, wanted;
int app = -1, pick, big, side, generation, earned, spent, lastCash = -1;
unsigned long long changed, heldSince, sampled;
Press up, down, left, right, ok, back;

void close() {
    ++generation;
    if (!open) return;
    open = phoneOpen = false; changed = nowMs();
    if (animated) { g::STOP_ANIM_TASK(me(), DICT, ANIM, 3.0f); animated = false; }
}
void stop() {
    close();
    changed = 0; heldSince = 0; wanted = false; stuff.clear();
    if (posing) { posed = false; posing = false; }
}

void show() {
    open = true; app = -1; pick = 0; changed = nowMs(); posed = posing = true;
    up.down = down.down = left.down = right.down = ok.down = back.down = true;      // whatever is held now doesn't count
    click("SELECT");
    if (myCar() || g::IS_PED_RAGDOLL(me()) || g::IS_PED_ARMED(me(), 7)) return;
    const int run = generation;
    if (!loadAnim(DICT) || run != generation) return;
    animated = play(me(), DICT, ANIM, 49);
}

void sample() {
    const int now = cashNow();
    if (lastCash >= 0) (now > lastCash ? earned : spent) += std::abs(now - lastCash);
    lastCash = now; sampled = nowMs();
}

std::string weather() {
    static const std::pair<const char *, const char *> NAMES[] = {{"EXTRASUNNY", "Sunny"}, {"CLEAR", "Clear"}, {"CLOUDS", "Cloudy"}, {"OVERCAST", "Overcast"}, {"RAIN", "Rain"},
        {"CLEARING", "Clearing up"}, {"THUNDER", "Thunder"}, {"SMOG", "Smog"}, {"FOGGY", "Fog"}, {"XMAS", "Snow"}, {"SNOWLIGHT", "Light snow"}, {"BLIZZARD", "Blizzard"}, {"HALLOWEEN", "Spooky"}, {"NEUTRAL", "Calm"}};
    const unsigned now = g::GET_PREV_WEATHER_TYPE_HASH_NAME();
    for (const auto &[key, name] : NAMES) if (joaat(key) == now) return name;
    return "Unknown";
}
std::string timeNow() {
    char t[16]; std::snprintf(t, sizeof t, "%02d.%02d", g::GET_CLOCK_HOURS(), g::GET_CLOCK_MINUTES());
    t[2] = ':'; return t;
}

std::vector<std::string> rows() {
    switch (app) {
    case MAPS: return {PLACES, PLACES + 6};
    case BANK: return {"You have " + money(cashNow()), "Came in " + money(earned), "Went out " + money(spent), "Counted while GTA 6 mode is on"};
    case WEATHER: return {weather(), "Time " + timeNow()};
    case CONTACTS: return {"Partner", "Services"};
    case NOTES: return {activityOn() ? "Something is running" : "Nothing is running", "Phone: hold H", "Wheel: hold the wheel button", "Walk up to people to talk", "G or B goes back"};
    case SETTINGS: return {big ? "Text size: Large" : "Text size: Normal", side ? "Side: Left" : "Side: Right"};
    }
    return {};
}

void route(int kind) {
    stuff.clear();
    if (kind == 5) return toast("Route cleared.");
    Vec3 to{};
    if (kind == 4) {
        const unsigned model = g::GET_ENTITY_MODEL(me());
        to = model == joaat("player_one") ? vec(7, 537, 176) : model == joaat("player_two") ? vec(1986, 3812, 32) : vec(-852, 160, 66);
    } else {
        const Vec3 mine = myPlace(); float best = 1e9f;
        for (const Spot &s : SPOTS)
            if (const float d = std::hypot(s.x - mine.x, s.y - mine.y); s.kind == kind && d < best) { best = d; to = vec(s.x, s.y, s.z); }
    }
    stuff.blip(to, 1, 8, PLACES[kind], true);
    toast(std::string("Route set to ") + (kind == 4 ? "home" : "the nearest one") + ".");
}

void leaveFor(Page &p) { close(); menuShow(p); }

void choose() {
    click("SELECT");
    if (app < 0) {
        if (pick == CAMERA) return leaveFor(cameraMod.page());
        if (pick == SOCIAL) return leaveFor(socialMod.page());
        if (pick == JOBS) return leaveFor(jobsMod.page());
        app = pick; pick = 0;
    } else if (app == MAPS) route(pick);
    else if (app == CONTACTS) leaveFor(pick ? servicesMod.page() : partnerMod.page());
    else if (app == SETTINGS) { int &v = pick ? side : big; v = !v; settingsSave(); }
}

void control() {
    const bool pad = onPad();
    const auto down_ = [pad](int vk, int alt, int button) { return pad ? held(button) : keyDown(vk) || (alt && keyDown(alt)); };
    block({19, 20, 27, 38, 46, 47, 51, 58, 85, 86, 172, 173, 174, 175, 176, 177});
    if (pad) block({18, 21, 45, 80, 140, 201, 202});
    const bool u = up.hit(down_(VK_UP, 0, 188)), d = down.hit(down_(VK_DOWN, 0, 187)), l = left.hit(down_(VK_LEFT, 0, 189)), r = right.hit(down_(VK_RIGHT, 0, 190));
    const bool a = ok.hit(down_('E', VK_RETURN, 201)), b = back.hit(down_('G', VK_BACK, 202));
    if (!open) return;                                  // sliding away, keys stay blocked
    if (b) {
        click("BACK");
        if (app < 0) return close();
        pick = app; app = -1; return;
    }
    if (app < 0) {
        const int step = r - l + 3 * (d - u);
        if (step) { pick = (pick + step + 9) % 9; click("NAV_UP_DOWN"); }
    } else if (const int n = static_cast<int>(rows().size()); (d || u) && n) { pick = (pick + d - u + n) % n; click("NAV_UP_DOWN"); }
    if (a) choose();
}

void draw(float shown) {
    const float wide = squash(), H = 0.5f, W = 0.28f * wide, x = side ? 0.015f + W / 2 : 0.985f - W / 2, top = 0.98f - H * shown;
    const float size = big ? 1.2f : 1.0f;
    const auto box = [](float cx, float cy, float w, float h, Tint c, int a) { g::DRAW_RECT(cx, cy, w, h, c.r, c.g, c.b, a, false); };
    const auto text = [size](const std::string &t, float tx, float ty, float s, Tint c, int align = 1) { drawText(t, tx, ty, s * size, 4, c.r, c.g, c.b, 255, align); };
    box(x, top + H / 2, W + 0.008f * wide, H + 0.008f, GREY, 200);
    box(x, top + H / 2, W, H, DARK, 240);
    text(timeNow(), x - W / 2 + 0.01f * wide, top + 0.008f, 0.34f, WHITE, 0);
    text(money(cashNow()), x + W / 2 - 0.01f * wide, top + 0.008f, 0.34f, PINK, 2);
    text(app < 0 ? "Home" : APPS[app], x, top + 0.045f, 0.45f, PINK);
    if (app < 0) {
        for (int i = 0; i < 9; ++i) {
            const float cx = x + (i % 3 - 1) * 0.088f * wide, cy = top + 0.13f + (i / 3) * 0.12f;
            const bool sel = i == pick;
            box(cx, cy, 0.07f * wide, 0.07f, sel ? PINK : GREY, sel ? 255 : 90);
            text(std::string(1, APPS[i][0]), cx, cy - 0.022f, 0.55f, WHITE);
            text(APPS[i], cx, cy + 0.04f, 0.28f, sel ? PINK : WHITE);
        }
    } else {
        const std::vector<std::string> list = rows();
        const bool picks = app == MAPS || app == CONTACTS || app == SETTINGS;
        for (int i = 0; i < static_cast<int>(list.size()); ++i) {
            const float y = top + 0.1f + i * 0.048f;
            if (picks && i == pick) box(x, y + 0.017f, W - 0.012f * wide, 0.042f, PINK, 235);
            text(list[i], x, y, 0.32f, WHITE);
        }
    }
    text(onPad() ? "A open   B back" : "E open   G back", x, top + H - 0.032f, 0.28f, GREY);
}

// Closed, this is one key check and a look at the money every few seconds.
void tick() {
    const unsigned long long now = nowMs();
    if (now - sampled >= 3000) sample();
    if (menuOpen() || menuTyping()) { close(); changed = 0; }
    else if (!open && wanted) { wanted = false; if (!posed) show(); }
    else if (!open) {
        if (hold && !myCar() && keyDown('H')) {          // in a car H is the headlights. No controller button: they're all taken, so it's a row there
            if (!heldSince) heldSince = now;
            else if (heldSince != 1 && now - heldSince >= 500) { heldSince = 1; if (!handsBusy() && !posed) show(); }
        } else heldSince = 0;
    }
    const float t = changed ? std::min(1.0f, (now - changed) / 220.0f) : 1.0f, ease = 1 - (1 - t) * (1 - t) * (1 - t);
    if (!open && (!changed || t >= 1)) {
        changed = 0;
        if (posing) { posed = false; posing = false; }
        return;
    }
    control();
    if (menuOpen()) return;
    draw(open ? ease : 1 - ease);
}

Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Phone";
        remember("ModPhoneHold", &hold, true);
        rememberNumber("ModPhoneBig", &big, 2);
        rememberNumber("ModPhoneSide", &side, 2);
        p.items = {
            action("Take out the phone", "Move with arrows. E opens, G goes back.", [] { if (needSix()) { wanted = true; toast("Close the menu and your phone comes up."); } }),
            toggle("Hold to open", "Hold H on the keyboard, on foot.", &hold),
        };
    }
    return p;
}
}
const Mod phoneMod = {"Phone", "A phone in your hand with maps, bank and contacts.", In::Six, page, tick, stop};
