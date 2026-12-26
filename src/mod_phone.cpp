// Phone: A phone in your hand with maps, bank and contacts.
#include "mods.h"
#include "natives.h"
#include "six.h"
#define NOMINMAX
#include <algorithm>
#include <cstdio>
#include <windows.h>

namespace {                                    // several of these files use the same names
const char *const APPS[9] = {"Maps", "Bank", "Weather", "Camera", "Social", "Contacts", "Jobs", "Messages", "Settings"};
enum { MAPS, BANK, WEATHER, CAMERA, SOCIAL, CONTACTS, JOBS, MESSAGES, SETTINGS };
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
unsigned long long changed, heldSince, sampled, turned;   // turned: the last page change
int arrived; bool unread;                     // money that came in since you last opened the bank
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

void buzz() { g::PLAY_SOUND_FRONTEND(-1, "Menu_Accept", "Phone_SoundSet_Default", false); }

void show() {
    open = phoneOpen = true; app = -1; pick = 0; changed = nowMs(); posed = posing = true;
    up.down = down.down = left.down = right.down = ok.down = back.down = true;      // whatever is held now doesn't count
    if (unread) buzz(); else click("SELECT");
    turned = 0;
    if (myCar() || g::IS_PED_RAGDOLL(me()) || g::IS_PED_ARMED(me(), 7)) return;
    const int run = generation;
    if (!loadAnim(DICT) || run != generation) return;
    animated = play(me(), DICT, ANIM, 49);
}

void sample() {
    static int whose;
    if (me() != whose) { whose = me(); lastCash = -1; }        // another character, another wallet
    const int now = cashNow();
    if (lastCash >= 0) (now > lastCash ? earned : spent) += std::abs(now - lastCash);
    if (lastCash >= 0 && now > lastCash) { arrived = now - lastCash; unread = !(open && app == BANK); if (open) buzz(); }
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

Item *row(Page &p, const char *label) {
    for (Item &i : p.items) if (i.label == label) return &i;
    return nullptr;
}
Item *screenRow() { return row(hudMod.page(), "Screen style"); }
// Contacts and Jobs are the rows of those pages, run from here without the menu.
std::vector<const Item *> calls() {
    std::vector<const Item *> list;
    if (app == JOBS) { for (const Item &i : jobsMod.page().items) if (i.kind == Item::Action) list.push_back(&i); return list; }
    for (const char *label : {"Call your partner", "Send them home"}) if (const Item *i = row(partnerMod.page(), label)) list.push_back(i);
    for (const Item &i : servicesMod.page().items) if (i.kind == Item::Action) list.push_back(&i);
    return list;
}

std::string miles(const Vec3 &to) {
    const Vec3 mine = myPlace();
    const int tenths = static_cast<int>(std::hypot(to.x - mine.x, to.y - mine.y) / 160.9f + 0.5f);
    return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10) + " mi";
}

Vec3 nearest(int kind) {
    if (kind == 4) {
        const unsigned model = g::GET_ENTITY_MODEL(me());
        return model == joaat("player_one") ? vec(7, 537, 176) : model == joaat("player_two") ? vec(1986, 3812, 32) : vec(-852, 160, 66);
    }
    const Vec3 mine = myPlace(); Vec3 to{}; float best = 1e9f;
    for (const Spot &s : SPOTS)
        if (const float d = std::hypot(s.x - mine.x, s.y - mine.y); s.kind == kind && d < best) { best = d; to = vec(s.x, s.y, s.z); }
    return to;
}

std::vector<std::string> rows() {
    switch (app) {
    case MAPS: return {PLACES, PLACES + 6};
    case BANK: return {"You have " + money(cashNow()), "Came in " + money(earned), "Went out " + money(spent), "Counted while GTA 6 mode is on"};
    case WEATHER: return {weather(), "Time " + timeNow()};
    case CONTACTS: case JOBS: { std::vector<std::string> list; for (const Item *i : calls()) list.push_back(i->label); return list; }
    case SETTINGS: {
        const Item *screen = screenRow(), *busy = row(sixPage(), "How much happens");
        return {big ? "Text size: Large" : "Text size: Normal", side ? "Side: Left" : "Side: Right",
                "GTA 6 screen: " + (screen ? screen->options[*screen->index] : "Full"),
                "Happens: " + (busy ? busy->options[*busy->index] : "Normal")};
    }
    }
    return {};
}

void route(int kind) {
    stuff.clear();
    if (kind == 5) return toast("Route cleared.");
    stuff.blip(nearest(kind), 1, 8, PLACES[kind], true);
    toast(std::string("Route set to ") + (kind == 4 ? "home" : "the nearest one") + ".");
}

void leaveFor(Page &p) { close(); menuShow(p); }

void flip(Item &i) {
    if (i.kind == Item::Toggle) *i.on = !*i.on;
    else *i.index = (*i.index + 1) % static_cast<int>(i.options.size());
    if (i.run) i.run();
}

void choose() {
    click("SELECT");
    if (app < 0) {
        if (pick == CAMERA) return leaveFor(cameraMod.page());
        if (pick == SOCIAL) return leaveFor(socialMod.page());
        app = pick; pick = 0; turned = nowMs();
        if (app == BANK) unread = false;
    } else if (app == MAPS) route(pick);
    else if (app == CONTACTS || app == JOBS) {
        const auto list = calls();
        if (pick >= static_cast<int>(list.size())) return;
        const auto run = list[pick]->run;
        close();                               // put it away first: the call may take a few frames
        run();
    } else if (app == SETTINGS) {
        if (pick < 2) { int &v = pick ? side : big; v = !v; }
        else if (Item *i = pick == 2 ? screenRow() : row(sixPage(), "How much happens")) flip(*i);
        settingsSave();
    }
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
        pick = app; app = -1; turned = nowMs(); return;
    }
    if (app < 0) {
        const int step = r - l + 3 * (d - u);
        if (step) { pick = (pick + step + 9) % 9; click("NAV_UP_DOWN"); }
    } else if (const int n = static_cast<int>(rows().size()); (d || u) && n) { pick = (pick + d - u + n) % n; click("NAV_UP_DOWN"); }
    if (a) choose();
}

// Everything is drawn from the wheel's rectangles. Sizes are in screen heights; squash() turns them into widths.
void box(float cx, float cy, float w, float h, Tint c, int a = 255) { g::DRAW_RECT(cx, cy, w * squash(), h, c.r, c.g, c.b, a, false); }
void rounded(float cx, float cy, float w, float h, float r, Tint c) {
    const int steps = r > 0.02f ? 9 : 5;
    for (int i = 0; i <= steps; ++i) {         // slices that follow a quarter circle
        const float t = 1 - (i + 0.5f) / steps, in = i == steps ? 0.0f : r * (1 - std::sqrt(1 - t * t));
        box(cx, cy, w - 2 * in, h - 2 * r * i / steps, c);
    }
}
Tint blend(float t) { const auto mix = [t](int a, int b) { return static_cast<int>(a + (b - a) * t); }; return {mix(DARK.r, PINK.r), mix(DARK.g, PINK.g), mix(DARK.b, PINK.b)}; }

struct Bit { int app; float x, y, w, h; int ink; };      // ink: 0 white, 1 the accent, 2 a hole
constexpr Bit ART[] = {
    {MAPS, 0, -.12f, .42f, .34f, 1}, {MAPS, 0, -.12f, .32f, .44f, 1}, {MAPS, 0, .14f, .2f, .12f, 1}, {MAPS, 0, .25f, .08f, .1f, 1}, {MAPS, 0, -.12f, .14f, .14f, 0},
    {BANK, -.22f, .11f, .15f, .3f, 0}, {BANK, 0, .02f, .15f, .48f, 0}, {BANK, .22f, -.07f, .15f, .66f, 1}, {BANK, 0, .31f, .66f, .05f, 0},
    {WEATHER, 0, 0, .28f, .36f, 1}, {WEATHER, 0, 0, .36f, .28f, 1}, {WEATHER, 0, -.29f, .07f, .12f, 0}, {WEATHER, 0, .29f, .07f, .12f, 0}, {WEATHER, -.29f, 0, .12f, .07f, 0}, {WEATHER, .29f, 0, .12f, .07f, 0},
    {WEATHER, -.23f, -.23f, .08f, .08f, 0}, {WEATHER, .23f, -.23f, .08f, .08f, 0}, {WEATHER, -.23f, .23f, .08f, .08f, 0}, {WEATHER, .23f, .23f, .08f, .08f, 0},
    {CAMERA, -.14f, -.21f, .22f, .1f, 0}, {CAMERA, 0, .05f, .68f, .44f, 0}, {CAMERA, 0, .05f, .3f, .3f, 2}, {CAMERA, 0, .05f, .16f, .16f, 1},
    {SOCIAL, -.15f, -.11f, .24f, .24f, 1}, {SOCIAL, .15f, -.11f, .24f, .24f, 1}, {SOCIAL, 0, .02f, .56f, .18f, 1}, {SOCIAL, 0, .16f, .36f, .11f, 1}, {SOCIAL, 0, .25f, .16f, .08f, 1},
    {CONTACTS, 0, -.15f, .26f, .28f, 0}, {CONTACTS, 0, .11f, .4f, .08f, 1}, {CONTACTS, 0, .22f, .58f, .16f, 1},
    {JOBS, 0, -.22f, .28f, .06f, 0}, {JOBS, -.11f, -.17f, .06f, .08f, 0}, {JOBS, .11f, -.17f, .06f, .08f, 0}, {JOBS, 0, .08f, .68f, .44f, 0}, {JOBS, 0, .05f, .68f, .04f, 2}, {JOBS, 0, .05f, .13f, .13f, 1},
    {MESSAGES, 0, -.06f, .62f, .42f, 0}, {MESSAGES, -.16f, .2f, .14f, .14f, 0}, {MESSAGES, 0, -.14f, .42f, .06f, 1}, {MESSAGES, -.06f, 0, .3f, .06f, 2},
    {SETTINGS, 0, 0, .42f, .42f, 0}, {SETTINGS, 0, -.27f, .14f, .14f, 0}, {SETTINGS, 0, .27f, .14f, .14f, 0}, {SETTINGS, -.27f, 0, .14f, .14f, 0}, {SETTINGS, .27f, 0, .14f, .14f, 0},
    {SETTINGS, -.2f, -.2f, .13f, .13f, 0}, {SETTINGS, .2f, -.2f, .13f, .13f, 0}, {SETTINGS, -.2f, .2f, .13f, .13f, 0}, {SETTINGS, .2f, .2f, .13f, .13f, 0}, {SETTINGS, 0, 0, .18f, .18f, 2},
};

void icon(int which, float cx, float cy, bool sel) {
    constexpr float S = 0.068f;
    const Tint back_ = sel ? PINK : DARK;
    rounded(cx, cy, S, S, 0.014f, back_);
    for (const Bit &b : ART)
        if (b.app == which) box(cx + b.x * S * squash(), cy + b.y * S, b.w * S, b.h * S, b.ink == 0 ? WHITE : b.ink == 2 ? back_ : sel ? DARK : PINK);
}

void draw(float shown) {
    constexpr float H = 0.57f, W = 0.3f;
    const float wide = squash(), x = side ? 0.015f + W * wide / 2 : 0.985f - W * wide / 2, top = 0.985f - H * shown;
    const float size = big ? 1.15f : 1.0f;
    const auto text = [size](const std::string &t, float tx, float ty, float s, Tint c, int align = 1) { drawText(t, tx, ty, s * size, 4, c.r, c.g, c.b, 255, align); };
    const float left_ = x - (W / 2 - 0.018f) * wide, right_ = x + (W / 2 - 0.018f) * wide;

    rounded(x, top + H / 2, W + 0.008f, H + 0.008f, 0.028f, GREY);                       // the rim
    rounded(x, top + H / 2, W, H, 0.026f, DARK);
    for (int i = 0; i < 9; ++i) box(x, top + 0.04f + i * 0.054f + 0.027f, W - 0.012f, 0.055f, blend(i * 0.055f));   // wallpaper
    box(x, top + 0.013f, 0.08f, 0.016f, {0, 0, 0});                                     // the notch

    text(timeNow(), left_, top + 0.009f, 0.3f, WHITE, 0);
    for (int i = 0; i < 4; ++i) box(right_ - (0.062f - i * 0.008f) * wide, top + 0.029f - 0.002f * i, 0.005f, 0.005f + 0.004f * i, WHITE);   // signal
    box(right_ - 0.012f * wide, top + 0.025f, 0.026f, 0.013f, GREY); box(right_ - 0.016f * wide, top + 0.025f, 0.015f, 0.009f, WHITE);        // battery
    box(right_ + 0.003f * wide, top + 0.025f, 0.003f, 0.006f, GREY);

    const float slide = turned ? 1 - std::min(1.0f, (nowMs() - turned) / 160.0f) : 0.0f;      // a new page comes in from the side
    const float cx0 = x + (app < 0 ? -0.03f : 0.03f) * slide * wide;
    if (app < 0) {
        for (int i = 0; i < 9; ++i) {
            const float cx = cx0 + (i % 3 - 1) * 0.089f * wide, cy = top + 0.095f + (i / 3) * 0.112f;
            const bool sel = i == pick;
            if (sel) rounded(cx, cy, 0.078f, 0.078f, 0.018f, WHITE);
            icon(i, cx, cy, sel);
            if (i == BANK && unread) rounded(cx + 0.033f * wide, cy - 0.033f, 0.018f, 0.018f, 0.005f, PINK);
            text(APPS[i], cx, cy + 0.04f, 0.27f, WHITE);
        }
        rounded(x, top + 0.45f, W - 0.035f, 0.056f, 0.012f, DARK);
        text(unread ? "Bank" : "Cash", left_ + 0.01f * wide, top + 0.436f, 0.3f, GREY, 0);
        text(unread ? "+" + money(arrived) : money(cashNow()), right_ - 0.01f * wide, top + 0.434f, 0.36f, PINK, 2);
    } else {
        icon(app, left_ + 0.034f * wide, top + 0.084f, true);
        text(APPS[app], cx0 + 0.02f * wide, top + 0.067f, 0.48f, WHITE);
        if (app == MESSAGES) {                 // the last things the menu told you, newest first
            float y = top + 0.132f;
            for (const std::string &all : toastLog()) {
                std::vector<std::string> lines;
                for (std::string rest = all; !rest.empty();) {
                    const size_t space = rest.rfind(' ', 34), cut = rest.size() <= 34 ? rest.size() : space == std::string::npos ? 34 : space;
                    lines.push_back(rest.substr(0, cut)); rest.erase(0, cut + (cut < rest.size() && rest[cut] == ' '));
                }
                const float tall = 0.018f + 0.022f * lines.size();
                if (y + tall > top + H - 0.05f) break;
                rounded(cx0, y + tall / 2, W - 0.035f, tall, 0.01f, DARK);
                for (size_t i = 0; i < lines.size(); ++i) text(lines[i], cx0 - (W / 2 - 0.03f) * wide, y + 0.007f + 0.022f * i, 0.28f, WHITE, 0);
                y += tall + 0.007f;
            }
            if (toastLog().empty()) text("Nothing new.", cx0, y, 0.3f, WHITE);
        }
        const std::vector<std::string> list = rows();
        const int count = static_cast<int>(list.size()), first = std::max(0, std::min(pick - 3, count - 7));
        const bool picks = app == MAPS || app == CONTACTS || app == JOBS || app == SETTINGS;
        for (int i = first; i < count && i < first + 7; ++i) {
            const float y = top + 0.132f + (i - first) * 0.048f;
            const bool sel = picks && i == pick;
            rounded(cx0, y + 0.018f, W - 0.035f, 0.043f, 0.01f, sel ? PINK : DARK);
            text(list[i], cx0 - (W / 2 - 0.03f) * wide, y + 0.006f, 0.3f, WHITE, 0);
            if (app == MAPS && i < 5) text(miles(nearest(i)), cx0 + (W / 2 - 0.03f) * wide, y + 0.006f, 0.28f, sel ? WHITE : GREY, 2);
        }
        if (app == CONTACTS || app == JOBS) {          // what the picked row does, on two lines
            const auto about = calls();
            if (pick < static_cast<int>(about.size())) {
                std::string one = about[pick]->hint, two;
                if (const size_t cut = one.rfind(' ', 32); one.size() > 32 && cut != std::string::npos) { two = one.substr(cut + 1); one.resize(cut); }
                rounded(x, top + 0.492f, W - 0.035f, 0.05f, 0.01f, DARK);
                text(one, x, top + 0.47f, 0.26f, WHITE); text(two, x, top + 0.492f, 0.26f, WHITE);
            }
        }
    }
    rounded(x, top + H - 0.028f, W - 0.035f, 0.028f, 0.008f, DARK);
    text(onPad() ? "A open   B back" : "E open   G back", x, top + H - 0.042f, 0.27f, WHITE);
    box(x, top + H - 0.008f, 0.09f, 0.004f, WHITE);                                       // the home bar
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
