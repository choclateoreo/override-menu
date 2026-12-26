#include "data.h"
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <set>

static bool sitInside = true, replaceOld = true, upgraded, unbreakable, boost;
static int spawned, protectedCar;
static const char *CLASSES[] = {"Super", "Sports", "Sports classics", "Muscle", "Coupes", "Sedans", "Compacts", "SUVs", "Off-road",
    "Open wheel", "Motorcycles", "Bicycles", "Vans", "Emergency", "Military", "Planes", "Helicopters", "Boats", "Trucks", "Industrial",
    "Service", "Utility and trailers"};

static void maxOut(int car) {
    g::SET_VEHICLE_MOD_KIT(car, 0);
    for (int type = 0; type < 50; ++type) {
        if (type == 14 || (type >= 17 && type <= 22)) continue;      // horns, and the on/off mods below
        if (const int n = g::GET_NUM_VEHICLE_MODS(car, type); n > 0) g::SET_VEHICLE_MOD(car, type, n - 1, false);
    }
    g::TOGGLE_VEHICLE_MOD(car, 18, true);                            // turbo
    g::TOGGLE_VEHICLE_MOD(car, 22, true);                            // xenon lights
    g::SET_VEHICLE_WINDOW_TINT(car, 1);
}
static void protect(int car, bool on) {
    g::SET_ENTITY_INVINCIBLE(car, on, false);
    g::SET_ENTITY_PROOFS(car, on, on, on, on, on, on, false, false);
    g::SET_VEHICLE_TYRES_CAN_BURST(car, !on);
    g::SET_VEHICLE_WHEELS_CAN_BREAK(car, !on);
    g::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(car, !on);
}

int spawnCar(unsigned model, const std::string &name, bool online) {
    if (!loadModel(model)) { toast(name + " isn't in your game."); return 0; }
    if (online && !allowOnlineCars()) toast("Story mode may delete this online car.");
    const int ped = me();
    const bool wasInMine = spawned && myCar() == spawned;
    const float speed = wasInMine ? g::GET_ENTITY_SPEED(spawned) : 0, heading = g::GET_ENTITY_HEADING(ped);
    const bool inFront = !sitInside || (myCar() && !(wasInMine && replaceOld));
    const Vec3 at = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ped, 0, inFront ? 7.0f : 0.0f, 0.5f);
    if (spawned && g::DOES_ENTITY_EXIST(spawned)) {
        if (replaceOld) g::DELETE_ENTITY(&spawned);
        else g::SET_ENTITY_AS_NO_LONGER_NEEDED(&spawned);
    }
    const int car = g::CREATE_VEHICLE(model, at.x, at.y, at.z, heading, false, false, false);
    g::SET_MODEL_AS_NO_LONGER_NEEDED(model);
    if (!car || !g::DOES_ENTITY_EXIST(car)) { toast("The game couldn't make that one. Try a more open spot."); return spawned = 0; }
    spawned = car;
    g::SET_VEHICLE_ON_GROUND_PROPERLY(car, 5.0f);
    g::SET_VEHICLE_HAS_BEEN_OWNED_BY_PLAYER(car, true);
    g::SET_VEHICLE_DIRT_LEVEL(car, 0);
    if (upgraded) maxOut(car);
    if (!sitInside) return car;
    g::SET_PED_INTO_VEHICLE(ped, car, -1);
    g::SET_VEHICLE_ENGINE_ON(car, true, true, false);
    if (g::IS_THIS_MODEL_A_HELI(model)) g::SET_HELI_BLADES_FULL_SPEED(car);
    if (speed > 1) g::SET_VEHICLE_FORWARD_SPEED(car, speed);
    return car;
}
static void spawn(unsigned model, const std::string &name, bool online) { spawnCar(model, name, online); }

static Item carItem(const Car &c) {
    Item i = action(c.name, c.online ? "From GTA Online. Enter to spawn." : "Enter to spawn.", [&c] { spawn(joaat(c.model), c.name, c.online); });
    if (c.online) i.tag = "ONLINE";
    return i;
}
static std::string label(const char *key) {
    const char *text = key ? g::GET_FILENAME_FOR_AUDIO_CONVERSATION(key) : nullptr;
    return text && *text && std::string(text) != "NULL" ? text : "";
}
std::string carName(unsigned model) {
    const std::string make = label(g::GET_MAKE_NAME_FROM_VEHICLE_MODEL(model)), car = label(g::GET_DISPLAY_NAME_FROM_VEHICLE_MODEL(model));
    return car.empty() ? "Unknown car" : make.empty() ? car : make + " " + car;
}
static Page &classPage(int cls) {
    static Page pages[std::size(CLASSES)];
    Page &p = pages[cls];
    p.title = std::string("Cars / ") + CLASSES[cls];
    p.open = [cls](Page &page) {
        if (!page.items.empty()) return;
        for (const Car &c : CARS) if (c.cls == cls && g::IS_MODEL_IN_CDIMAGE(joaat(c.model))) page.items.push_back(carItem(c));
    };
    return p;
}
// Online cars newer than the built-in list. The game knows them, so ask it.
static Page &newestPage() {
    static Page p;
    p.title = "Cars / Newest online cars";
    p.open = [](Page &page) {
        if (!page.items.empty()) return;
        std::set<unsigned> known;
        for (const Car &c : CARS) known.insert(joaat(c.model));
        for (int i = 0, n = std::min(g::GET_NUM_DLC_VEHICLES(), 2000); i < n; ++i) {
            const unsigned model = g::GET_DLC_VEHICLE_MODEL(i);
            if (!known.insert(model).second || !g::IS_MODEL_IN_CDIMAGE(model) || !g::IS_MODEL_A_VEHICLE(model)) continue;
            const std::string name = carName(model);
            Item item = action(name, "From GTA Online. Enter to spawn.", [model, name] { spawn(model, name, true); });
            item.tag = "ONLINE";
            page.items.push_back(item);
        }
    };
    return p;
}
static Page &searchPage() {
    static Page p;
    p.typing = true;
    p.open = [](Page &page) {
        page.items.clear();
        if (page.text.empty()) return;
        for (const Car &c : CARS) {
            if (page.items.size() >= 60) break;
            if (std::string(c.find).find(page.text) != std::string::npos && g::IS_MODEL_IN_CDIMAGE(joaat(c.model))) page.items.push_back(carItem(c));
        }
        const std::string typed = page.text;           // add-on cars, by exact model name
        if (page.items.empty() && g::IS_MODEL_IN_CDIMAGE(joaat(typed.c_str())) && g::IS_MODEL_A_VEHICLE(joaat(typed.c_str())))
            page.items.push_back(action(typed, "Not in the list, but your game has it.", [typed] { spawn(joaat(typed.c_str()), typed, true); }));
    };
    return p;
}

bool carIsProtected() { return unbreakable; }
void dropProtection() { if (unbreakable) { unbreakable = false; settingsSave(); toast("Unbreakable car is now off."); } }

void carTick() {
    static unsigned long long next = 0;
    const int car = myCar();
    if (car && nowMs() > next) { next = nowMs() + 1000; allowOnlineCars(); }   // loading a save switches it back off
    const int want = unbreakable ? car : 0;
    if (protectedCar && protectedCar != want) { if (g::DOES_ENTITY_EXIST(protectedCar)) protect(protectedCar, false); protectedCar = 0; }
    if (want) protect(protectedCar = want, true);
    // Works with the menu open too, and reads E itself: some cars use the horn button for something else.
    if (boost && car && !menuTyping() && (keyDown('E') || g::IS_CONTROL_PRESSED(0, 86) || g::IS_DISABLED_CONTROL_PRESSED(0, 86))) {
        const float now = g::GET_ENTITY_SPEED(car);
        if (now < 130) g::SET_VEHICLE_FORWARD_SPEED(car, std::max(now + 1.0f, now + 60.0f * g::GET_FRAME_TIME()));
    }
}

static void withCar(void (*job)(int)) { if (const int car = myCar()) job(car); else toast("Get in a car first."); }

Page &carPage() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Cars";
        remember("SitInside", &sitInside, true); remember("ReplaceOldCar", &replaceOld, true); remember("SpawnUpgraded", &upgraded);
        remember("UnbreakableCar", &unbreakable); remember("Boost", &boost);
        p.items = {
            link("Search", "Type a name, like zentorno or police. Needs a keyboard.", &searchPage()),
            action("Repair", "Fixes and washes the car you're in.", [] { withCar([](int c) {
                g::SET_VEHICLE_FIXED(c); straighten(c); g::SET_VEHICLE_DIRT_LEVEL(c, 0); g::SET_VEHICLE_ENGINE_HEALTH(c, 1000); g::SET_VEHICLE_ENGINE_ON(c, true, true, false); }); }),
            action("Max upgrades", "Best engine, brakes, turbo, armor and body parts.", [] { withCar(maxOut); }),
            toggle("Unbreakable car", "No damage, no flat tires.", &unbreakable),
            toggle("Boost", "Hold E to rocket forward. Controller: click the left stick.", &boost),
            toggle("Sit inside when spawning", "Puts you in the driver's seat.", &sitInside),
            toggle("Remove the last spawned car", "Keeps the street clean when you spawn another.", &replaceOld),
            toggle("Spawn fully upgraded", "Every car you spawn comes maxed out.", &upgraded),
            link("Newest online cars", "The latest GTA Online cars your game has.", &newestPage()),
        };
        crashItems(p); garageItems(p); modLinks(p, In::Cars);
        for (int c = 0; c < static_cast<int>(std::size(CLASSES)); ++c) p.items.push_back(link(CLASSES[c], "Story and online, A to Z.", &classPage(c)));
    }
    return p;
}
