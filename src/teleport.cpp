#include "features.h"
#include "natives.h"
#include <algorithm>
#include <cstdio>

static const struct Place { const char *name; float x, y, z; } PLACES[] = {
    {"Michael's house", -852.4f, 160.0f, 65.6f}, {"Franklin's house", 7.1f, 536.6f, 176.0f}, {"Trevor's trailer", 1985.7f, 3812.2f, 32.2f},
    {"Maze Bank roof", -75.0f, -818.2f, 326.2f}, {"Mount Chiliad", 425.4f, 5614.3f, 766.5f}, {"Vinewood sign", 711.4f, 1198.1f, 348.5f},
    {"Airport runway", -1336.0f, -3044.0f, 13.9f}, {"Fort Zancudo", -2047.4f, 3132.1f, 32.8f}, {"Sandy Shores airfield", 1747.0f, 3273.7f, 41.1f},
    {"Del Perro Pier", -1850.1f, -1231.8f, 13.0f}, {"Strip club", 126.1f, -1278.7f, 29.3f}, {"Casino", 925.3f, 46.1f, 81.1f},
    {"Observatory", -438.8f, 1076.1f, 352.4f}, {"Humane Labs", 3617.0f, 3738.0f, 28.7f}, {"Paleto Bay", -275.5f, 6225.8f, 31.5f},
    {"Grove Street", 104.0f, -1937.5f, 20.8f}, {"FIB roof", 150.1f, -754.6f, 262.9f}, {"Prison yard", 1679.0f, 2513.7f, 45.6f}, {"Quarry", 2954.2f, 2783.5f, 41.0f},
    {"Wind farm", 2354.0f, 1830.3f, 101.1f}, {"Los Santos Customs", -365.4f, -131.8f, 37.7f}, {"Golf course", -1336.7f, 59.1f, 55.2f}, {"Chumash beach", -3192.6f, 1100.0f, 20.2f},
    {"Docks", 1204.6f, -3117.8f, 5.5f}, {"Vinewood Bowl", 686.2f, 577.9f, 130.5f},
};

static void put(int entity, float x, float y, float z) { g::SET_ENTITY_COORDS_NO_OFFSET(entity, x, y, z, false, false, true); }
static void waitFor(unsigned ms, bool (*done)(int), int entity) {
    for (const auto end = nowMs() + ms; nowMs() < end && !(done && done(entity));) frame();
}
static Vec3 before;
static bool canGoBack;
static void leaving() { before = g::GET_ENTITY_COORDS(me(), false); canGoBack = true; }
static void toPlace(const Place &place) {
    leaving();
    const int entity = myCar() ? myCar() : me();
    g::FREEZE_ENTITY_POSITION(entity, true);
    put(entity, place.x, place.y, place.z + 1);
    g::REQUEST_COLLISION_AT_COORD(place.x, place.y, place.z);
    waitFor(4000, [](int e) { return g::HAS_COLLISION_LOADED_AROUND_ENTITY(e); }, entity);
    float ground = 0;
    if (g::GET_GROUND_Z_FOR_3D_COORD(place.x, place.y, place.z + 3, &ground, false, false) && std::abs(ground - place.z) < 15)
        put(entity, place.x, place.y, ground + 1);
    g::FREEZE_ENTITY_POSITION(entity, false);
}
static void toMarker() {
    if (!g::IS_WAYPOINT_ACTIVE()) return toast("Put a marker on the map first.");
    leaving();
    const Vec3 at = g::GET_BLIP_INFO_ID_COORD(g::GET_FIRST_BLIP_INFO_ID(g::GET_WAYPOINT_BLIP_ENUM_ID()));
    const int entity = myCar() ? myCar() : me();
    g::FREEZE_ENTITY_POSITION(entity, true);
    float ground = 0, water = 0;
    bool found = false;
    for (float z = 850; z >= 0 && !found; z -= 50) {     // the map only loads its ground near you, so step down through the sky
        put(entity, at.x, at.y, z);
        g::REQUEST_COLLISION_AT_COORD(at.x, at.y, z);
        waitFor(90, nullptr, entity);
        found = g::GET_GROUND_Z_FOR_3D_COORD(at.x, at.y, z, &ground, false, false) && ground != 0;
    }
    if (g::GET_WATER_HEIGHT(at.x, at.y, 300, &water) && (!found || water > ground)) { ground = water; found = true; }
    put(entity, at.x, at.y, found ? ground + 1.2f : 600);
    g::FREEZE_ENTITY_POSITION(entity, false);
    if (!found) { g::GIVE_WEAPON_TO_PED(me(), joaat("gadget_parachute"), 1, false, false); toast("Couldn't find the ground. You have a parachute."); }
}
static void goBackThere() {
    if (!canGoBack) return toast("You haven't teleported yet.");
    const Vec3 to = before;
    toPlace({"", to.x, to.y, to.z});
}
static void hop(float by) { const int e = myCar() ? myCar() : me(); const Vec3 a = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(e, 0, by, 0.3f); put(e, a.x, a.y, a.z); }
// Your own spots, saved as "x y z".
static std::string spot(int i) { return "Spot" + std::to_string(i + 1); }
static Page &spotsPage() {
    static Page p;
    p.title = "Teleport / My spots";
    p.open = [](Page &page) {
        page.items.clear();
        for (int i = 0; i < 9; ++i) {
            const std::string text = settingRead(spot(i).c_str());
            float x = 0, y = 0, z = 0;
            if (sscanf_s(text.c_str(), "%f %f %f", &x, &y, &z) == 3)
                page.items.push_back(action("Go to spot " + std::to_string(i + 1), "Your car comes too.", [x, y, z] { toPlace({"", x, y, z}); }));
        }
        static int slot = 0;
        page.items.push_back(choice("Save where I am as spot", "Left and right to pick, Enter to save.", &slot, {"1", "2", "3", "4", "5", "6", "7", "8", "9"}, [] {
            const Vec3 a = g::GET_ENTITY_COORDS(me(), false);
            char text[80]; snprintf(text, sizeof text, "%.1f %.1f %.1f", a.x, a.y, a.z);
            settingWrite(spot(slot).c_str(), text);
            toast("Spot " + std::to_string(slot + 1) + " saved.");
        }, true));
    };
    return p;
}
Page &teleportPage() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Teleport";
        p.items.push_back(action("To my map marker", "Set a map marker first. Your car comes too.", toMarker));
        p.items.push_back(link("My spots", "Save places and come back any time.", &spotsPage()));
        p.items.push_back(action("Go back", "Where you were before the last teleport.", goBackThere));
        p.items.push_back(action("Step through the wall", "Moves you a few steps ahead, through anything.", [] { hop(4); }));
        for (const Place &place : PLACES) p.items.push_back(action(place.name, "Enter to go there. Your car comes too.", [&place] { toPlace(place); }));
    }
    return p;
}
