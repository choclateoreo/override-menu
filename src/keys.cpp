// Cheats saved to a key: F6 on a row, then the key. Kept in Override.ini as Key<number>=page|row.
#include "features.h"
#include "natives.h"
#include <map>

// control: what GTA itself does with that key (recording clips, picking a character), so it can be stopped.
static constexpr struct { int vk; const char *name; int control; } KEYS[] = {
    {0x70, "F1", 288}, {0x71, "F2", 289}, {0x72, "F3", 170}, {0x73, "F4", 0}, {0x76, "F7", 168}, {0x77, "F8", 169}, {0x78, "F9", 56}, {0x79, "F10", 57}, {0x7A, "F11", 344}, {0x7B, "F12", 0},
    {'B', "B", 0}, {'H', "H", 0}, {'I', "I", 0}, {'J', "J", 0}, {'K', "K", 0}, {'L', "L", 0}, {'M', "M", 0}, {'N', "N", 0}, {'O', "O", 0}, {'U', "U", 0}, {'X', "X", 0}, {'Y', "Y", 0}, {'Z', "Z", 0},
    {0x60, "Num 0", 0}, {0x61, "Num 1", 0}, {0x62, "Num 2", 0}, {0x63, "Num 3", 0}, {0x64, "Num 4", 0}, {0x65, "Num 5", 0}, {0x66, "Num 6", 0}, {0x67, "Num 7", 0}, {0x68, "Num 8", 0}, {0x69, "Num 9", 0},
    {0x6A, "Num *", 0}, {0x6B, "Num +", 0}, {0x6D, "Num -", 0}, {0x6E, "Num .", 0}, {0x6F, "Num /", 0},
    {0x2D, "Insert", 0}, {0x2E, "Delete", 0}, {0x24, "Home", 0}, {0x23, "End", 0}, {0x21, "Page Up", 0}, {0x22, "Page Down", 0},
    {0xBA, ";", 0}, {0xBB, "=", 0}, {0xBC, ",", 0}, {0xBD, "-", 0}, {0xBE, ".", 0}, {0xBF, "/", 0}, {0xDB, "[", 0}, {0xDC, "\\", 0}, {0xDD, "]", 0}, {0xDE, "'", 0}};
static const char *TAKEN = "ACDEFGPQRSTVW0123456789 \t\r";           // moving, talking, guns, the camera, and the menu's own
struct Bound { std::string page, row; bool down = false; };
static std::map<int, Bound> bound;

static int index(int vk) { for (int i = 0; i < static_cast<int>(std::size(KEYS)); ++i) if (KEYS[i].vk == vk) return i; return -1; }
static std::string pageName(const Page &p) { return &p == &mainPage() ? "Main" : p.title; }        // the main page's title has the version in it
static std::string rowName(const Item &i) { return i.label == "STOP THE CHAOS" ? "CHAOS" : i.label; }
static void write(int vk, const std::string &what) { settingWrite(("Key" + std::to_string(vk)).c_str(), what); }
// A row can sit on a page of search results, so the page only counts where both are known.
static bool same(const Bound &b, const Page &p, const Item &i) { return b.row == rowName(i) && (p.typing || &p == &keysPage() || b.page == pageName(p)); }

void keysLoad() {
    for (const auto &k : KEYS) {
        const std::string text = settingRead(("Key" + std::to_string(k.vk)).c_str());
        if (const size_t bar = text.find('|'); bar != std::string::npos) bound[k.vk] = {text.substr(0, bar), text.substr(bar + 1)};
    }
}
std::string keyOf(const Page &p, const Item &i) {
    for (const auto &[vk, b] : bound) if (same(b, p, i)) return KEYS[index(vk)].name;
    return "";
}
bool keyClear(const Page &p, const Item &i) {
    for (const auto &[vk, b] : bound) if (same(b, p, i)) { write(vk, ""); bound.erase(vk); return true; }
    return false;
}
void keySave(int vk, const Page &p, const Item &i) {
    std::string home = pageName(p);
    if (p.typing || &p == &keysPage()) eachRow([&](Page &q, const Item &j) { const bool found = j.label == i.label && j.hint == i.hint; if (found) home = pageName(q); return found; });
    keyClear(p, i);
    const auto old = bound.find(vk);
    toast(std::string(KEYS[index(vk)].name) + " is now " + rowName(i) + "." + (old != bound.end() ? " It was " + old->second.row + "." : ""));
    bound[vk] = {home, rowName(i), true};
    write(vk, home + "|" + rowName(i));
}
int keyPicked() {
    static bool was[256];
    int got = 0;
    for (const auto &k : KEYS) { const bool now = keyDown(k.vk); if (now && !was[k.vk]) got = k.vk; was[k.vk] = now; }
    for (const char *c = TAKEN; *c; ++c) { const int vk = *c; const bool now = keyDown(vk); if (now && !was[vk]) got = -1; was[vk] = now; }
    return got;
}
static void run(const Bound b) {
    Page *home = nullptr;
    eachRow([&](Page &p, const Item &i) {
        if (rowName(i) != b.row) return false;
        const bool exact = pageName(p) == b.page;
        if (exact || !home) home = &p;
        return exact;
    });
    if (home && home->open) home->open(*home);                 // what a row does can depend on what's going on right now
    if (home) for (size_t i = 0; i < home->items.size(); ++i) if (rowName(home->items[i]) == b.row) return menuPress(*home, static_cast<int>(i));
    toast(b.row + " isn't in the menu right now.");
}
void keysTick(bool quiet) {
    int go = 0;
    for (auto &[vk, b] : bound) {
        const bool now = keyDown(vk);
        if (const int c = KEYS[index(vk)].control; c && !quiet) g::DISABLE_CONTROL_ACTION(0, c, true);
        if (now && !b.down && !quiet) go = vk;
        b.down = now;
    }
    if (go) run(bound[go]);
}

Page &keysPage() {
    static Page p;
    if (!p.open) {
        p.title = "Your keys";
        p.open = [](Page &page) {
            page.items = {action("How to add one", "Highlight any cheat, press F6, then the key you want.", [] { toast("Highlight any cheat, press F6, then press the key you want."); })};
            for (const auto &[vk, b] : bound)
                page.items.push_back(action(b.row, "Enter runs it. F6 then Backspace takes the key off.", [b] { run(b); }));
        };
    }
    return p;
}
