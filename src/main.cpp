#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <set>

struct Saved { std::string key; bool *on; bool keep; };
static std::vector<Saved> saved;
static std::vector<std::pair<std::string, int *>> numbers;
void remember(const char *key, bool *on, bool keep) {
    const std::string value = settingRead(key);
    if (!value.empty()) *on = value == "1";
    saved.push_back({key, on, keep});
}
void rememberNumber(const char *key, int *value, int below) {
    const std::string text = settingRead(key);
    if (text.size() == 1 && text[0] >= '0' && text[0] < '0' + below) *value = text[0] - '0';   // one digit is all any setting needs
    numbers.emplace_back(key, value);
}
static std::vector<bool *> sessions;
static std::vector<std::function<void()>> undos;
void session(bool *on) { sessions.push_back(on); }
void whenOff(std::function<void()> undo) { undos.push_back(std::move(undo)); }
void runWhenOff() { for (bool *on : sessions) *on = false; for (const auto &undo : undos) undo(); }
const Extra *extra = nullptr;

void settingsSave() {
    for (const auto &s : saved) settingWrite(s.key.c_str(), *s.on ? "1" : "0");
    for (const auto &[key, value] : numbers) settingWrite(key.c_str(), std::to_string(*value));
}

static bool rows(Page &from, std::set<Page *> &seen, const std::function<bool(Page &, const Item &)> &hit) {
    if (from.typing || &from == &keysPage() || !seen.insert(&from).second) return false;
    if (from.items.empty() && from.open) from.open(from);
    for (const Item &i : from.items) if (hit(from, i) || (i.kind == Item::Link && rows(*i.link, seen, hit))) return true;
    return false;
}
void eachRow(const std::function<bool(Page &, const Item &)> &hit) { std::set<Page *> seen; rows(mainPage(), seen, hit); }
static Page &everythingPage() {
    static Page p;
    p.typing = true; p.empty = "Type anything, like ramp or zombie";
    p.open = [](Page &page) {
        std::vector<Item> found;
        if (!page.text.empty()) eachRow([&](Page &, const Item &i) {
            std::string low = i.label;
            for (char &c : low) if (c >= 'A' && c <= 'Z') c += 32;
            if (low.find(page.text) != std::string::npos) found.push_back(i);
            return found.size() >= 60;
        });
        page.items = std::move(found);
    };
    return p;
}

static Page &funPage() {
    static Page p;
    if (p.items.empty()) { p.title = "Jobs and games"; modLinks(p, In::Fun); }
    return p;
}
Page &mainPage() {
    static Page p;
    p.title = std::string("Story mode menu ") + VERSION;
    if (!p.open) p.open = [](Page &page) {
        page.items = {
            link("Player", "God mode, flying, turn into animals, money.", &playerPage()),
            link("Cars", "Any car, online ones too. Paint, tricks, saved cars.", &carPage()),
            link("Weapons", "All weapons, special guns, gravity gun.", &gunPage()),
            link("People", "Street fights, zombies, bodyguards, pets.", &peoplePage()),
            link("World", "Weather, time, disasters, traffic.", &worldPage()),
            link("Teleport", "Your marker, famous places, your own spots.", &teleportPage()),
            link("GTA 6 mode", "The wheel, trunk, six stars, talking to people, fuel.", &sixPage()),
            link("Jobs and games", "Races, heists, police work, businesses, zombies.", &funPage()),
            link("Build", "Ramps, loops and giant balls.", &buildPage()),
            link("Search everything", "Find any feature or car by name. Needs a keyboard.", &everythingPage()),
            link("Your keys", "Cheats you saved to a key.", &keysPage()),
            action(chaosLeft() ? "STOP THE CHAOS" : "CHAOS", chaosLeft() ? "Puts everything back to normal." : "Pure nonsense. You can't die while it runs.", chaosToggle),
            choice("Chaos length", "How long CHAOS runs.", &chaosLength, {"45 seconds", "2 minutes", "5 minutes"}, [] {}),
            action("Turn everything off", "Every cheat off and the world back to normal.", [] {
                for (auto &s : saved) if (!s.keep) *s.on = false;
                settingsSave(); cheatsOff(); toast("Everything is off.");
            }),
        };
        std::find_if(page.items.begin(), page.items.end(), [](const Item &i) { return i.kind == Item::Action; })->danger = true;
        Page more; modLinks(more, In::Main);
        page.items.insert(page.items.begin() + 9, more.items.begin(), more.items.end());
        if (extra) page.items.insert(page.items.begin() + 9, link(extra->label, extra->hint, &extra->page()));
        if (const auto found = updateReady(); !found.empty())
            page.items.insert(page.items.begin(), action("New version ready: " + found, "Close GTA and it installs by itself.", [] { toast("Close GTA and it installs by itself."); }));
    };
    return p;
}

void scriptMain() {
    playerPage(); carPage(); gunPage(); teleportPage(); worldPage(); peoplePage(); buildPage(); sixPage(); modsLoad(); keysLoad();   // loads the saved settings
    if (extra) extra->page();
    while (g::IS_SCREEN_FADED_OUT()) scriptWait(100);
    checkForUpdate();
    toast(std::string("OVERRIDE ") + VERSION + " is ready. Press F5, or hold RB for one second.");
    for (bool told = false;;) {
        if (!told && !updateReady().empty()) { told = true; toast("New version " + updateReady() + " found. It installs when you close GTA."); }
        menuInput(); frame();
    }
}
