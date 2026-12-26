// Looks: clothes get filthy and bloody, you wash or change, outfits are kept, and barbers count.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <iterator>

namespace {                                    // several of these files use the same names
constexpr int PARTS[] = {3, 4, 5, 6, 7, 8, 9, 10, 11}, PROPS[] = {0, 1, 2, 6, 7};      // never the head, beard or hair
struct Clothes { int part[9][2], prop[5][2]; };
struct Person { float dirt; bool blood, told, saved, hairTold; Clothes before; unsigned sig, hair; int cut; };       // cut: the day of the last haircut
static Person who_[3];
static constexpr struct { float x, y, z; } HOMES[] = {{-813.6f, 179.4f, 72.2f}, {-14.3f, -1438.6f, 31.1f}, {7.5f, 538.5f, 176.0f}, {1973.0f, 3818.6f, 33.4f}},
    BARBERS[] = {{-814.3f, -183.8f, 37.6f}, {136.8f, -1708.4f, 29.3f}, {-1282.6f, -1116.8f, 7}, {1931.5f, 3729.7f, 32.8f}, {-278.1f, 6228.5f, 31.7f}, {1212.8f, -472.9f, 66.2f}, {-32.9f, -152.3f, 57.1f}};
static bool fresh = true, faded;
static int slot, sweating, health, last = -1, run_;                 // run_ goes up on every stop, for code that waits
static float sweat, soak;
static unsigned long long nextLook, showUntil, showerAt, changedAt;
static Stuff stuff;

static int who() {                             // Michael, Franklin, Trevor, or -1
    const unsigned m = g::GET_ENTITY_MODEL(me());
    return m == joaat("player_zero") ? 0 : m == joaat("player_one") ? 1 : m == joaat("player_two") ? 2 : -1;
}
static int today() { return g::GET_CLOCK_YEAR() * 372 + g::GET_CLOCK_MONTH() * 31 + g::GET_CLOCK_DAY_OF_MONTH(); }
static int number(const std::string &s) {      // damaged or missing reads as 0
    int v = 0;
    for (char c : s) if (c >= '0' && c <= '9' && v < 100000000) v = v * 10 + c - '0';
    return v;
}
static std::string hairKey(int w) { return "ModLooksHair" + std::to_string(w); }

static Clothes wearing() {
    Clothes c{};
    for (int i = 0; i < 9; ++i) { c.part[i][0] = g::GET_PED_DRAWABLE_VARIATION(me(), PARTS[i]); c.part[i][1] = g::GET_PED_TEXTURE_VARIATION(me(), PARTS[i]); }
    for (int i = 0; i < 5; ++i) { c.prop[i][0] = g::GET_PED_PROP_INDEX(me(), PROPS[i], 0); c.prop[i][1] = g::GET_PED_PROP_TEXTURE_INDEX(me(), PROPS[i]); }
    return c;
}
static void putProp(int anchor, int drawable, int texture) {
    if (drawable >= 0 && drawable < g::GET_NUMBER_OF_PED_PROP_DRAWABLE_VARIATIONS(me(), anchor)) g::SET_PED_PROP_INDEX(me(), anchor, drawable, std::max(0, texture), true, 0);
    else g::CLEAR_PED_PROP(me(), anchor, 0);
}
static bool fits(const Clothes &c) {           // all of it, before any of it goes on, so nothing ends up missing
    for (int i = 0; i < 9; ++i) {
        const int d = c.part[i][0], t = c.part[i][1];
        if (d < 0 || t < 0 || d >= g::GET_NUMBER_OF_PED_DRAWABLE_VARIATIONS(me(), PARTS[i]) || t >= g::GET_NUMBER_OF_PED_TEXTURE_VARIATIONS(me(), PARTS[i], d)) return false;
    }
    return true;
}
static void wear(const Clothes &c) {
    for (int i = 0; i < 9; ++i) g::SET_PED_COMPONENT_VARIATION(me(), PARTS[i], c.part[i][0], c.part[i][1], 0);
    for (int i = 0; i < 5; ++i) putProp(PROPS[i], c.prop[i][0], c.prop[i][1]);
}
// The character you're playing, or -1 with a word why. Remembers what you had on before the first change.
static int ready(bool changing = true) {
    if (!needSix()) return -1;
    const int w = who();
    if (w < 0) { toast("Only Michael, Franklin or Trevor can do that."); return -1; }
    if (changing && !who_[w].saved) { who_[w].before = wearing(); who_[w].saved = true; }
    return w;
}

// --- outfits, saved as "who, then drawable and texture of every part and prop" ---
static std::string pack(int w, const Clothes &c) {
    std::string s = std::to_string(w);
    for (const auto &p : c.part) s += " " + std::to_string(p[0]) + " " + std::to_string(p[1]);
    for (const auto &p : c.prop) s += " " + std::to_string(p[0]) + " " + std::to_string(p[1]);
    return s;
}
static bool unpack(const std::string &s, int *w, Clothes *c) {
    int v[29], n = 0; size_t i = 0;
    while (i < s.size() && n < 29) {
        const bool minus = s[i] == '-';
        if (minus) ++i;
        if (i >= s.size() || s[i] < '0' || s[i] > '9') return false;
        int x = 0;
        while (i < s.size() && s[i] >= '0' && s[i] <= '9') { x = x * 10 + s[i++] - '0'; if (x > 999) return false; }
        v[n++] = minus ? -x : x;
        if (i < s.size() && s[i++] != ' ') return false;
    }
    if (n != 29 || i < s.size()) return false;
    *w = v[0];
    for (int k = 0; k < 9; ++k) { c->part[k][0] = v[1 + 2 * k]; c->part[k][1] = v[2 + 2 * k]; }
    for (int k = 0; k < 5; ++k) { c->prop[k][0] = v[19 + 2 * k]; c->prop[k][1] = v[20 + 2 * k]; }
    return true;
}
static std::string slotKey() { return "ModLooksOutfit" + std::to_string(slot); }
static void saveOutfit() {
    const int w = ready(false);
    if (w < 0) return;
    settingWrite(slotKey().c_str(), pack(w, wearing()));
    toast("Outfit saved.");
}
static void wearOutfit() {
    if (!needSix()) return;
    const std::string s = settingRead(slotKey().c_str());
    if (s.empty() || s == "0") return toast("Nothing saved here yet.");
    int w = 0; Clothes c{};
    if (!unpack(s, &w, &c)) return toast("That outfit is damaged. Save it again.");
    if (w != who()) return toast("That outfit belongs to someone else.");
    if (!fits(c)) return toast("That outfit doesn't fit anymore.");
    if (ready() < 0) return;
    wear(c); toast("Changed.");
}
static void surprise() {
    if (ready() < 0) return;
    int changed = 0;
    for (int part : {3, 4, 6}) {                   // shirt, pants, shoes
        const int n = g::GET_NUMBER_OF_PED_DRAWABLE_VARIATIONS(me(), part);
        if (n <= 0) continue;
        for (int tries = 0; tries < 6; ++tries) {
            const int d = dice(n), textures = g::GET_NUMBER_OF_PED_TEXTURE_VARIATIONS(me(), part, d), t = textures > 0 ? dice(textures) : -1;
            if (t < 0 || !g::IS_PED_COMPONENT_VARIATION_VALID(me(), part, d, t)) continue;
            g::SET_PED_COMPONENT_VARIATION(me(), part, d, t, 0); ++changed; break;
        }
    }
    toast(changed ? "Surprise. Put my clothes back undoes it." : "Nothing else to wear.");
}
static void restore() {
    const int w = ready(false);
    if (w < 0) return;
    if (!who_[w].saved) return toast("You're still wearing your own clothes.");
    wear(who_[w].before); who_[w].saved = false; toast("Your clothes are back.");
}

// --- hats and glasses, with a move of the hands ---
static int lastProp[3][2] = {{-1, -1}, {-1, -1}, {-1, -1}};
static void onOff(int anchor) {                    // 0 hat, 1 glasses
    const int w = ready(false);
    if (w < 0) return;
    if (!anchor && g::IS_PED_WEARING_HELMET(me())) return toast("Take the helmet off on the wheel first.");
    const bool on = g::GET_PED_PROP_INDEX(me(), anchor, 0) >= 0;
    const int count = g::GET_NUMBER_OF_PED_PROP_DRAWABLE_VARIATIONS(me(), anchor);
    if (!on && count <= 0) return toast(anchor ? "No glasses to put on." : "No hat to put on.");
    ready();
    if (!myCar()) {
        const char *dict = anchor ? "clothingspecs" : on ? "veh@common@fp_helmet@" : "missheistdockssetup1hardhat@";
        const char *name = anchor ? "try_glasses_neutral_b" : on ? "take_off_helmet_stand" : "put_on_hat";
        const int mine = run_;
        if (loadAnim(dict) && mine == run_) play(me(), dict, name, 48, 1500);
        if (mine != run_) return;
    }
    if (on) { lastProp[w][anchor] = g::GET_PED_PROP_INDEX(me(), anchor, 0); g::CLEAR_PED_PROP(me(), anchor, 0); }
    else putProp(anchor, lastProp[w][anchor] >= 0 && lastProp[w][anchor] < count ? lastProp[w][anchor] : 0, 0);
}

// --- dirt, blood and washing ---
static void unsoil() { for (int zone : {0, 4, 5}) g::CLEAR_PED_DAMAGE_DECAL_BY_ZONE(me(), zone, "ALL"); }
static void clean(Person &p) {
    const bool was = p.told || p.blood;
    p.dirt = 0; p.blood = p.told = false; soak = 0;
    unsoil(); g::CLEAR_PED_BLOOD_DAMAGE(me()); g::CLEAR_PED_ENV_DIRT(me());
    if (was) showUntil = 0;
}
static void soil() {
    for (int zone : {0, 4, 5}) g::APPLY_PED_DAMAGE_DECAL(me(), zone, 0.5f, 0.5f, 0, 1, 1, 0, true, "basic_dirt_cloth");
}
static std::string hairLine(int w) {
    const int cut = number(settingRead(hairKey(w).c_str())), days = cut ? today() - cut : 0;
    return days <= 0 ? "Hair freshly cut" : days > 6 ? "Hair needs a barber" : "Hair cut " + std::to_string(days) + (days == 1 ? " day ago" : " days ago");
}
static void check_() {
    const int w = ready(false);
    if (w < 0) return;
    const Person &p = who_[w];
    toast(std::string(p.blood ? "Blood on your clothes. " : p.dirt >= 60 ? "Filthy clothes. " : p.dirt >= 25 ? "A bit dusty. " : "Clean clothes. ") + hairLine(w) + ".");
}
static void barber() {
    if (!needSix()) return;
    if (!stuff.blips.empty()) { stuff.clear(); return toast("Barber route cleared."); }
    const Vec3 mine = myPlace();
    Vec3 best{}; float far_ = 1e9f;
    for (const auto &b : BARBERS) if (const float d = apart(mine, vec(b.x, b.y, b.z)); d < far_) { far_ = d; best = vec(b.x, b.y, b.z); }
    stuff.blip(best, 71, 8, "Barber", true);
    toast("The nearest barber is on your map.");
}

// People nearby notice. Rare, and only when there is something to say.
static void comments(const Person &p) {
    const bool bad = p.blood || p.dirt >= 60, sharp = !bad && changedAt && playMs() - changedAt < 120000;
    if ((!bad && !sharp) || myCar()) return;
    for (int ped : closestPeds(4)) {
        if (isMine(ped) || !alive(ped) || !g::IS_PED_HUMAN(ped)) continue;
        if (!mayHappen(180)) return;
        say(ped, bad ? "GENERIC_SHOCKED_MED" : "GENERIC_HI");
        toast(p.blood ? "Someone stares at the blood on you." : bad ? "Someone wrinkles their nose at your clothes." : "Someone likes your new outfit.");
        changedAt = 0;
        return;
    }
}

static void showerEnd() {
    showerAt = 0;
    if (faded) { faded = false; posed = false; g::DO_SCREEN_FADE_IN(800); }
}
static void stop() {
    ++run_;
    showerEnd(); stuff.clear();
    if (last >= 0) {                               // only if we ran
        if (sweating) g::SET_PED_SWEAT(me(), 0);
        if (who_[last].told) unsoil();
        for (auto &p : who_) { p.dirt = 0; p.blood = p.told = false; p.sig = p.hair = 0; }
    }
    sweat = soak = 0; sweating = health = 0; last = -1; nextLook = showUntil = changedAt = 0;
}
static void tick() {
    const auto t = playMs();
    if (showerAt) {
        block({30, 31, 22, 21, 24, 25, 23});
        if (t - showerAt < 2500) return;
        const int w = who();
        if (w >= 0) { clean(who_[w]); sweat = 0; }
        showerEnd(); toast("Washed and fresh.");
        return;
    }
    if (!fresh && stuff.blips.empty()) { if (last >= 0) stop(); return; }
    // The line and the shower prompt have to be drawn every frame.
    if (last >= 0 && t < showUntil) {
        const Person &p = who_[last];
        hudLine(p.blood ? "Blood on your clothes" : "Filthy clothes", PINK);
    }
    static bool atHome;
    if (atHome && last >= 0 && (who_[last].blood || who_[last].dirt >= 25) && ask(Key::R, "Take a shower")) {
        showerAt = t; faded = posed = true; g::DO_SCREEN_FADE_OUT(600);
        return;
    }
    if (t < nextLook) return;
    nextLook = t + 500;
    if (!stuff.blips.empty()) {
        const Vec3 mine = myPlace();
        for (const auto &b : BARBERS) if (apart(mine, vec(b.x, b.y, b.z)) < 6) { stuff.clear(); break; }
    }
    atHome = false;
    if (!fresh) return;
    const int w = who(), ped = me();
    if (w < 0) { last = -1; return; }
    if (w != last) { who_[w].cut = number(settingRead(hairKey(w).c_str())); last = w; health = 0; sweat = soak = 0; sweating = 0; showUntil = 0; }
    Person &p = who_[w];

    // New clothes are clean clothes, and a new haircut starts the hair over. Both also catch the game's own shops and barbers.
    unsigned sig = 17;
    for (int part : {3, 4, 6, 8, 11}) sig = sig * 31 + g::GET_PED_DRAWABLE_VARIATION(ped, part) * 64 + g::GET_PED_TEXTURE_VARIATION(ped, part);
    sig |= 1;
    const unsigned hair = (g::GET_PED_DRAWABLE_VARIATION(ped, 2) * 64 + g::GET_PED_TEXTURE_VARIATION(ped, 2)) * 2 + 1;
    if (p.sig && sig != p.sig) { clean(p); changedAt = t; }
    p.sig = sig;
    if ((p.hair && hair != p.hair) || !p.cut) settingWrite(hairKey(w).c_str(), std::to_string(p.cut = today()));
    if (p.hair && hair != p.hair) { p.hairTold = false; changedAt = t; toast("Fresh cut. Looking sharp."); }
    p.hair = hair;

    const bool car = myCar(), swim = g::IS_PED_SWIMMING(ped) || (!car && g::IS_ENTITY_IN_WATER(ped) && g::GET_ENTITY_SUBMERGED_LEVEL(ped) > 0.4f);
    const bool running = !car && !swim && (g::IS_PED_RUNNING(ped) || g::IS_PED_SPRINTING(ped));
    const int hp = g::GET_ENTITY_HEALTH(ped);
    if (health && hp <= health - 15) p.blood = true;
    health = hp;
    sweat = std::clamp(sweat + (running ? 2.0f : swim ? -100.0f : -0.7f), 0.0f, 100.0f);
    const int wet = sweat > 60 ? 1 : sweat < 30 ? 0 : sweating;
    if (wet != sweating) { sweating = wet; g::SET_PED_SWEAT(ped, wet ? 100.0f : 0.0f); }
    p.dirt = std::min(100.0f, p.dirt + (running ? 0.25f : 0.0f) + (g::IS_PED_RAGDOLL(ped) ? 3.0f : 0.0f) + (g::IS_PED_IN_MELEE_COMBAT(ped) ? 1.0f : 0.0f));
    if (swim && (p.blood || p.dirt > 0)) {
        if ((soak += 0.5f) >= 3) { clean(p); toast("The water washed you off."); }
    } else soak = 0;
    static int shown[3];
    const int state = p.blood ? 2 : p.dirt >= 60 ? 1 : 0;
    if (state > shown[w]) {
        if (!p.told) { p.told = true; soil(); }
        showUntil = t + 8000;
        toast(state == 2 ? "You have blood on you. Wash up or change." : "Your clothes are filthy. Wash up or change.");
    }
    shown[w] = state;
    static unsigned long long nextComment;
    if (t >= nextComment) { nextComment = t + 2000; comments(p); }
    if (!p.hairTold && today() - p.cut > 6 && mayHappen(120)) { p.hairTold = true; toast("Your hair could use a barber."); }
    if (!car && !activityOn() && (p.blood || p.dirt >= 25) && g::GET_ENTITY_SPEED(ped) < 0.5f && !g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID())) {
        const Vec3 mine = myPlace();
        for (const auto &h : HOMES) atHome |= apart(mine, vec(h.x, h.y, h.z)) < 6;
    }
}
static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Looks";
        remember("ModLooksFresh", &fresh, true);
        p.items = {
            toggle("Dirt and sweat", "Get filthy, wash in water or at home, or change.", &fresh),
            action("How do I look", "Your clothes and your hair.", check_),
            choice("Outfit slot", "Which outfit the next two rows use.", &slot, {"Everyday", "Night out", "Beach", "Work", "Getaway", "Best"}, [] {}),
            action("Save outfit", "Keep what you're wearing in this slot.", saveOutfit),
            action("Wear outfit", "Change into the outfit in this slot.", wearOutfit),
            action("Surprise outfit", "A new shirt, pants and shoes.", surprise),
            action("Hat", "Take it off or put it on.", [] { onOff(0); }),
            action("Glasses", "Take them off or put them on.", [] { onOff(1); }),
            action("Put my clothes back", "What you had on before this page.", restore),
            action("Find a barber", "Route to the nearest one. Press again to clear.", barber),
        };
    }
    return p;
}
}
const Mod looksMod = {"Looks", "Outfits, dirt, sweat and haircuts.", In::Six, page, tick, stop};
