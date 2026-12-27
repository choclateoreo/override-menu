#include "menu.h"
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>

Item action(std::string label, std::string hint, std::function<void()> run) {
    Item i; i.label = std::move(label); i.hint = std::move(hint); i.run = std::move(run); return i;
}
Item toggle(std::string label, std::string hint, bool *on, std::function<void()> run) {
    Item i = action(std::move(label), std::move(hint), std::move(run)); i.kind = Item::Toggle; i.on = on; return i;
}
Item choice(std::string label, std::string hint, int *index, std::vector<std::string> options, std::function<void()> run, bool onEnter) {
    Item i = action(std::move(label), std::move(hint), std::move(run));
    i.kind = Item::Choice; i.index = index; i.options = std::move(options); i.applyOnEnter = onEnter; return i;
}
Item link(std::string label, std::string hint, Page *page) {
    Item i = action(std::move(label), std::move(hint), {}); i.kind = Item::Link; i.link = page; return i;
}

namespace {
constexpr int ROWS = 11;
constexpr float ROW = 0.033f, HEAD = 0.052f, SUB = 0.027f, FOOT = 0.052f, LEFT = 0.018f, TOP = 0.03f;
struct Colour { int r, g, b; };
constexpr Colour ACCENT{255, 178, 36}, DANGER{255, 76, 76}, TEXT{236, 238, 242}, DIM{146, 152, 163};

Page *page = nullptr;
float glow = -1;                               // where the highlight is drawn, slides toward the selected row
unsigned long long lastDraw = 0;

struct Held { bool down = false; unsigned long long since = 0, next = 0; };
Held up, down, left, right, enter, back, openKey, setKey;
bool waiting = false;                          // F6 was pressed: the next key gets the highlighted row
bool letters[256];

// True on the press, then repeats while held, faster after a second and a half.
bool pulse(Held &h, bool held) {
    const auto now = nowMs();
    if (!held) { h.down = false; return false; }
    if (!h.down) { h.down = true; h.since = now; h.next = now + 380; return true; }
    if (now < h.next) return false;
    h.next = now + (now - h.since > 1500 ? 30 : 80);
    return true;
}
bool pressed(Held &h, bool held) { const bool first = held && !h.down; h.down = held; return first; }
bool usingPad() { return !g::IS_USING_KEYBOARD_AND_MOUSE(2); }
bool switching() { return !usingPad() && keyDown(0x12); }   // Alt: the game's character switch, which always comes first
bool pad(int control) { return g::IS_CONTROL_PRESSED(2, control) || g::IS_DISABLED_CONTROL_PRESSED(2, control); }
void sound(const char *name) { g::PLAY_SOUND_FRONTEND(-1, name, "HUD_FRONTEND_DEFAULT_SOUNDSET", false); }

void fill(Page &p) {
    if (p.open) p.open(p);
    p.sel = p.items.empty() ? 0 : std::clamp(p.sel, 0, static_cast<int>(p.items.size()) - 1);
    p.top = std::clamp(p.top, 0, std::max(0, static_cast<int>(p.items.size()) - ROWS));
}
void show(Page *next) { page = next; glow = -1; waiting = false; if (page) fill(*page); }

void rect(float x, float y, float w, float h, Colour c, int a) { g::DRAW_RECT(x + w / 2, y + h / 2, w, h, c.r, c.g, c.b, a, false); }

void typeInto(Page &p) {
    bool changed = false;
    const auto key = [&](int vk, char c) {
        const bool now = keyDown(vk);
        if (now && !letters[vk] && p.text.size() < 24) { p.text += c; changed = true; }
        letters[vk] = now;
    };
    for (int c = 'A'; c <= 'Z'; ++c) key(c, static_cast<char>(c + 32));
    for (int c = '0'; c <= '9'; ++c) key(c, static_cast<char>(c));
    key(0x20, ' '); key(0xBD, '-');
    if (changed) { p.sel = p.top = 0; fill(p); }
}

void move(Page &p, int by) {
    const int n = static_cast<int>(p.items.size());
    if (n < 2) return;
    p.sel = (p.sel + by + n) % n;
    if (p.sel < p.top) p.top = p.sel;
    if (p.sel >= p.top + ROWS) p.top = p.sel - ROWS + 1;
    sound("NAV_UP_DOWN");
}
void change(Item &i, int by) {
    if (i.kind == Item::Toggle) { *i.on = !*i.on; settingsSave(); }
    else if (i.kind == Item::Choice && !i.options.empty()) {
        const int n = static_cast<int>(i.options.size());
        *i.index = (*i.index + by + n) % n;
    } else return;
    sound("NAV_LEFT_RIGHT");
    if (i.kind == Item::Choice && i.applyOnEnter) return;
    if (const auto run = i.run) run();         // copied: running it may rebuild the page
}
void use(Item &i) {
    if (i.kind == Item::Toggle) return change(i, 1);
    sound("SELECT");
    if (i.kind == Item::Link) { i.link->parent = page; i.link->sel = i.link->top = 0; return show(i.link); }
    if (const auto run = i.run) run();
    if (page) fill(*page);                     // labels can depend on what just happened
}
void goBack() { sound("BACK"); show(page->parent); }

// The next key goes to the highlighted row.
void pickKey() {
    Item &i = page->items[page->sel];
    const int vk = keyPicked();
    if (pressed(setKey, keyDown(0x75))) waiting = false;
    else if (keyDown(0x08)) {
        back = {true, nowMs(), nowMs() + 500}; waiting = false;
        toast(keyClear(*page, i) ? i.label + " has no key now." : "It had no key.");
    } else if (vk < 0) toast("GTA or the menu needs that key. Try another.");
    else if (vk) { letters[vk] = true; waiting = false; keySave(vk, *page, i); sound("SELECT"); }
}

// RB alone also opens the menu after a second. RB is the handbrake, so not while you're driving.
bool rbUsed = false;                           // this press already did something
bool heldRb(bool rb) {
    static unsigned long long since = 0;
    if (!rb) rbUsed = false;
    const int car = myCar();
    if (!rb || rbUsed || page || (car && (g::GET_ENTITY_SPEED(car) > 1 || pad(71) || pad(72)))) { since = nowMs(); return false; }
    return nowMs() - since >= 1000;
}

// Stops the game reacting to the buttons that are driving the menu.
void quietControls() {
    if (switching()) return;
    if (!usingPad()) g::DISABLE_CONTROL_ACTION(0, 166, true);   // F5 alone would also switch to Michael
    if (!page) {
        if (usingPad() && pad(206)) for (int c : {47, 51, 52, 74}) g::DISABLE_CONTROL_ACTION(0, c, true);
        return;
    }
    if (!usingPad()) g::DISABLE_CONTROL_ACTION(0, 167, true);   // and F6 to Franklin
    if ((page->typing || waiting) && !usingPad()) { g::DISABLE_ALL_CONTROL_ACTIONS(0); g::DISABLE_ALL_CONTROL_ACTIONS(2); return; }
    for (int c : {18, 20, 27, 42, 43, 74, 85, 172, 173, 174, 175, 176, 177, 199, 200}) g::DISABLE_CONTROL_ACTION(0, c, true);
    if (usingPad()) for (int c : {19, 21, 45, 47, 51, 52, 80, 140, 263}) g::DISABLE_CONTROL_ACTION(0, c, true);
}
} // namespace

bool menuOpen() { return page != nullptr; }
void menuShow(Page &p) { p.parent = nullptr; p.sel = p.top = 0; show(&p); }
void menuPress(Page &from, int row) {
    const Item i = from.items[row];            // copied: running it may rebuild the page
    sound("SELECT");
    if (i.kind == Item::Link) return menuShow(*i.link);
    if (i.kind == Item::Toggle) { *i.on = !*i.on; settingsSave(); }
    if (i.kind == Item::Choice && !i.options.empty()) *i.index = (*i.index + 1) % static_cast<int>(i.options.size());
    if (i.run) i.run();
    if (i.kind == Item::Toggle) toast(i.label + (*i.on ? ": on" : ": off"));
    if (i.kind == Item::Choice && !i.options.empty()) toast(i.label + ": " + i.options[*i.index]);
    if (page) fill(*page);
}
bool menuTyping() { return page && page->typing; }

void drawText(const std::string &text, float x, float y, float scale, int font, int r, int gr, int b, int a, int align) {
    g::SET_TEXT_FONT(font);
    g::SET_TEXT_SCALE(0.0f, scale);
    g::SET_TEXT_COLOUR(r, gr, b, a);
    g::SET_TEXT_CENTRE(align == 1);
    g::SET_TEXT_RIGHT_JUSTIFY(align == 2);
    g::SET_TEXT_WRAP(0.0f, align == 2 ? x : 1.0f);
    g::BEGIN_TEXT_COMMAND_DISPLAY_TEXT("STRING");
    g::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME(text.c_str());
    g::END_TEXT_COMMAND_DISPLAY_TEXT(align == 2 ? 0.0f : x, y, 0);
}

static std::vector<std::string> said;
const std::vector<std::string> &toastLog() { return said; }
void toast(const std::string &text) {
    if (said.empty() || said[0] != text) said.insert(said.begin(), text);
    if (said.size() > 10) said.pop_back();
    g::BEGIN_TEXT_COMMAND_THEFEED_POST("STRING");
    g::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME(text.c_str());
    g::END_TEXT_COMMAND_THEFEED_POST_TICKER(false, true);
}

void menuInput() {
    if (g::IS_PAUSE_MENU_ACTIVE()) return;
    const bool onPad = usingPad();
    const bool rb = onPad && pad(206);
    const bool toggled = pressed(openKey, keyDown(0x74) || (rb && !rbUsed && pad(190))) || heldRb(rb);
    if (toggled) rbUsed = rb;
    keysTick(switching() || waiting || menuTyping());
    if (switching()) { if (page) show(nullptr); return; }
    if (toggled) {
        for (Held *h : {&up, &down, &left, &right, &enter, &back}) { h->down = true; h->since = nowMs(); h->next = h->since + 500; }
        if (!page) checkForUpdate();
        sound(page ? "BACK" : "SELECT");
        return show(page ? nullptr : &mainPage());
    }
    if (!page) return;
    if (waiting) return pickKey();
    if (pressed(setKey, keyDown(0x75)) && !page->items.empty()) { waiting = true; keyPicked(); return sound("SELECT"); }
    if (page->typing) typeInto(*page);
    const auto held = [&](int vk, int control) { return keyDown(vk) || (onPad && pad(control)); };
    const bool goUp = pulse(up, held(0x26, 188)), goDown = pulse(down, held(0x28, 187));
    const bool goLeft = pulse(left, held(0x25, 189)), goRight = pulse(right, held(0x27, 190));
    const bool ok = pressed(enter, held(0x0D, 201));
    const bool deleting = page->typing && !page->text.empty() && !onPad;
    const bool undo = deleting ? pulse(back, held(0x08, 202)) : pressed(back, held(0x08, 202));
    if (undo && deleting) { page->text.pop_back(); page->sel = page->top = 0; return fill(*page); }
    if (undo) return goBack();
    if (page->items.empty()) return;
    if (goUp) move(*page, -1);
    if (goDown) move(*page, 1);
    if (goLeft) change(page->items[page->sel], -1);
    if (goRight) change(page->items[page->sel], 1);
    if (ok) use(page->items[page->sel]);
}

void menuDraw() {
    const auto now = nowMs();
    const float dt = std::min(0.1f, (now - lastDraw) / 1000.0f);
    lastDraw = now;
    if (!page || g::IS_PAUSE_MENU_ACTIVE()) return;
    const Page &p = *page;
    const float aspect = g::GET_ASPECT_RATIO(false);
    const float squash = aspect > 0.5f ? 1.7778f / aspect : 1.0f;   // same shape on wide and ultrawide screens
    const float w = 0.245f * squash, edge = 0.0085f * squash, x0 = LEFT * squash, x1 = x0 + w;
    const int count = static_cast<int>(p.items.size()), rows = std::clamp(count, 1, ROWS);
    float y = TOP;

    rect(x0, y, w, HEAD, {10, 11, 14}, 245);
    rect(x0, y + HEAD - 0.0025f, w, 0.0025f, ACCENT, 255);
    drawText("OVERRIDE", x0 + edge, y + 0.006f, 0.62f, 4, TEXT.r, TEXT.g, TEXT.b, 255);
    if (chaosLeft() > 0) drawText("CHAOS " + std::to_string(chaosLeft()), x1 - edge, y + 0.013f, 0.42f, 4, DANGER.r, DANGER.g, DANGER.b, 255, 2);
    y += HEAD;
    rect(x0, y, w, SUB, {20, 22, 27}, 240);
    const bool blink = now / 500 % 2;
    drawText(p.typing ? p.prompt + p.text + (blink ? "_" : "") : p.title, x0 + edge, y + 0.002f, 0.29f, 0, DIM.r, DIM.g, DIM.b, 255);
    if (count) drawText(std::to_string(p.sel + 1) + " / " + std::to_string(count), x1 - edge, y + 0.002f, 0.29f, 0, DIM.r, DIM.g, DIM.b, 255, 2);
    y += SUB;
    rect(x0, y, w, ROW * rows, {14, 16, 20}, 222);

    if (!count) drawText(p.typing && p.text.empty() ? p.empty : std::string("Nothing here"), x0 + edge, y + 0.0045f, 0.33f, 0, DIM.r, DIM.g, DIM.b, 255);
    else {
        const float want = static_cast<float>(p.sel - p.top);
        glow = glow < 0 ? want : glow + (want - glow) * (1 - std::exp(-dt * 24));
        const Colour bar = p.items[p.sel].danger ? DANGER : ACCENT;
        rect(x0, y + ROW * glow, w, ROW, {46, 50, 60}, 235);
        rect(x0, y + ROW * glow, 0.0022f * squash, ROW, bar, 255);
    }
    for (int row = 0; row < rows && row < count; ++row) {
        const Item &i = p.items[p.top + row];
        const bool sel = p.top + row == p.sel;
        const float ry = y + ROW * row, ty = ry + 0.0045f;
        const Colour c = i.danger ? DANGER : TEXT;
        const std::string key = keyOf(p, i);
        drawText(key.empty() ? i.label : i.label + "  [" + key + "]", x0 + edge, ty, 0.33f, 0, c.r, c.g, c.b, sel ? 255 : 205);
        const Colour side = sel ? ACCENT : DIM;
        if (i.kind == Item::Toggle) {
            const float tw = 0.019f * squash, th = 0.0145f, tx = x1 - edge - tw, tyy = ry + (ROW - th) / 2, pad_ = 0.0022f;
            rect(tx, tyy, tw, th, *i.on ? ACCENT : Colour{62, 66, 76}, 255);
            const float kw = (th - 2 * pad_) / std::max(0.5f, aspect), kx = *i.on ? tx + tw - kw - pad_ / aspect : tx + pad_ / aspect;
            rect(kx, tyy + pad_, kw, th - 2 * pad_, *i.on ? Colour{20, 20, 22} : Colour{190, 194, 202}, 255);
        } else if (i.kind == Item::Choice && !i.options.empty()) {
            const auto &o = i.options[*i.index];
            drawText(sel ? "< " + o + " >" : o, x1 - edge, ty, 0.33f, 0, side.r, side.g, side.b, 255, 2);
        } else if (i.kind == Item::Link) drawText(">", x1 - edge, ty, 0.33f, 0, side.r, side.g, side.b, 255, 2);
        else if (!i.tag.empty()) drawText(i.tag, x1 - edge, ty + 0.0025f, 0.26f, 0, side.r, side.g, side.b, 255, 2);
    }
    if (count > ROWS) {                        // scroll bar
        const float track = ROW * ROWS, size = track * ROWS / count;
        rect(x1 - 0.0012f * squash, y + (track - size) * p.top / (count - ROWS), 0.0012f * squash, size, ACCENT, 200);
    }
    y += ROW * rows;
    rect(x0, y, w, FOOT, {10, 11, 14}, 240);
    if (waiting) drawText("Press a key for this. Backspace takes its key off, F6 stops.", x0 + edge, y + 0.0035f, 0.28f, 0, ACCENT.r, ACCENT.g, ACCENT.b, 255);
    else if (count) drawText(p.items[p.sel].hint, x0 + edge, y + 0.0035f, 0.28f, 0, 196, 200, 208, 255);
    drawText(usingPad() ? "D-pad move    A choose    B back" : "Arrows move   Enter choose   Backspace back   F6 save to a key",
             x0 + edge, y + 0.027f, 0.25f, 0, 110, 116, 128, 255);
}

void frame() {
    if (extra) extra->tick();                  // first, so what it draws sits behind the menu
    const double began = exactMs();
    playerTick(); bodyTick(); carTick(); garageTick(); crashTick(); gunTick(); peopleTick(); lifeTick(); sixTick(); modsTick(); firesTick(); worldTick(); chaosTick();
    // Once a minute, note how long all of that takes, so slowness can be seen from outside the game.
    static double total = 0, worst = 0;
    static int count = 0;
    static unsigned long long note = nowMs() + 60000;
    const double took = exactMs() - began;
    total += took; worst = std::max(worst, took); ++count;
    if (nowMs() > note) {
        settingWrite("MenuMicroseconds", std::to_string(static_cast<int>(total / count * 1000)) + " average, " + std::to_string(static_cast<int>(worst * 1000)) + " worst");
        total = worst = 0; count = 0; note = nowMs() + 60000;
    }
    menuDraw();
    quietControls();
    scriptWait(0);
}
