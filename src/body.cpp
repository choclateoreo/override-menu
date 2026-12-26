// Flying, turning into someone else, outfits and walks.
#include "features.h"
#include "natives.h"
#include <algorithm>
#include <cmath>

const Who WHO[40] = {
    {"Chop", "a_c_chop", true}, {"Husky", "a_c_husky", true}, {"Retriever", "a_c_retriever", true}, {"Pug", "a_c_pug", true}, {"Poodle", "a_c_poodle", true}, {"Cat", "a_c_cat_01", true},
    {"Mountain lion", "a_c_mtlion", true}, {"Coyote", "a_c_coyote", true}, {"Chimp", "a_c_chimp", true}, {"Pig", "a_c_pig", true}, {"Boar", "a_c_boar", true}, {"Cow", "a_c_cow", true},
    {"Deer", "a_c_deer", true}, {"Rabbit", "a_c_rabbit_01", true}, {"Chicken", "a_c_hen", true}, {"Rat", "a_c_rat", true},
    {"Alien", "s_m_m_movalien_01", false}, {"Bigfoot", "ig_orleans", false}, {"Zombie", "u_m_y_zombie_01", false}, {"Clown", "s_m_y_clown_01", false}, {"Mime", "s_m_y_mime", false},
    {"Space ranger", "u_m_y_rsranger_01", false}, {"Superhero", "u_m_y_imporage", false}, {"Astronaut", "s_m_m_movspace_01", false}, {"Space monkey", "u_m_y_pogo_01", false},
    {"Juggernaut", "u_m_y_juggernaut_01", false}, {"Robber in a mask", "mp_g_m_pros_01", false}, {"Cop", "s_m_y_cop_01", false}, {"SWAT", "s_m_y_swat_01", false}, {"Firefighter", "s_m_y_fireman_01", false},
    {"Soldier", "s_m_y_marine_03", false}, {"Pilot", "s_m_m_pilot_01", false}, {"Chef", "s_m_y_chef_01", false}, {"Lamar", "ig_lamardavis", false}, {"Lester", "ig_lestercrest", false},
    {"Jimmy", "ig_jimmydisanto", false}, {"Amanda", "ig_amandatownley", false}, {"Tracey", "ig_tracydisanto", false}, {"Wade", "ig_wade", false}, {"Ron", "ig_nervousron", false},
};

Vec3 lookDirection() {
    const Vec3 r = g::GET_GAMEPLAY_CAM_ROT(2);
    const float yaw = r.z * 0.0174533f, pitch = r.x * 0.0174533f;
    return vec(-std::sin(yaw) * std::cos(pitch), std::cos(yaw) * std::cos(pitch), std::sin(pitch));
}
bool holding(int control) { return !menuTyping() && (g::IS_CONTROL_PRESSED(0, control) || g::IS_DISABLED_CONTROL_PRESSED(0, control)); }

// --- flying ---
static bool fly;
static int flying, flySpeed = 1;
static void land() {
    if (flying && g::DOES_ENTITY_EXIST(flying)) { g::SET_ENTITY_COLLISION(flying, true, true); g::FREEZE_ENTITY_POSITION(flying, false); }
    flying = 0;
}
static void flyTick() {
    const int entity = fly ? (myCar() ? myCar() : me()) : 0;
    if (flying != entity) { land(); if (entity) { g::SET_ENTITY_COLLISION(entity, false, true); g::FREEZE_ENTITY_POSITION(entity, true); } flying = entity; }
    if (!entity) return;
    static const float SPEED[] = {8, 25, 70, 200};
    const float step = SPEED[flySpeed] * std::min(0.05f, g::GET_FRAME_TIME()) * (holding(21) ? 3 : 1);
    const Vec3 dir = lookDirection();
    Vec3 at = g::GET_ENTITY_COORDS(entity, false);
    const float ahead = static_cast<float>(holding(32) || holding(71)) - static_cast<float>(holding(33) || holding(72));
    const float side = static_cast<float>(holding(35)) - static_cast<float>(holding(34));
    const float flat = std::max(0.01f, std::sqrt(dir.x * dir.x + dir.y * dir.y));
    at.x += (dir.x * ahead + dir.y / flat * side) * step;
    at.y += (dir.y * ahead - dir.x / flat * side) * step;
    at.z += (dir.z * ahead + static_cast<float>(holding(22)) - static_cast<float>(holding(36))) * step;
    g::SET_ENTITY_ROTATION(entity, 0, 0, g::GET_GAMEPLAY_CAM_ROT(2).z, 2, true);
    g::SET_ENTITY_COORDS_NO_OFFSET(entity, at.x, at.y, at.z, true, true, true);
}

// --- turning into someone else ---
struct Clothes { int part[12][3], prop[8][2]; };
static unsigned mine, turned;                   // your real model, and what you are now (0: yourself)
static Clothes outfit;
static bool changing;
static Clothes wearing() {
    Clothes c{};
    for (int i = 0; i < 12; ++i) { c.part[i][0] = g::GET_PED_DRAWABLE_VARIATION(me(), i); c.part[i][1] = g::GET_PED_TEXTURE_VARIATION(me(), i); c.part[i][2] = g::GET_PED_PALETTE_VARIATION(me(), i); }
    for (int i = 0; i < 8; ++i) { c.prop[i][0] = g::GET_PED_PROP_INDEX(me(), i, 0); c.prop[i][1] = g::GET_PED_PROP_TEXTURE_INDEX(me(), i); }
    return c;
}
static void wear(const Clothes &c) {
    for (int i = 0; i < 12; ++i) g::SET_PED_COMPONENT_VARIATION(me(), i, c.part[i][0], c.part[i][1], c.part[i][2]);
    for (int i = 0; i < 8; ++i) if (c.prop[i][0] >= 0) g::SET_PED_PROP_INDEX(me(), i, c.prop[i][0], c.prop[i][1], true, 0); else g::CLEAR_PED_PROP(me(), i, 0);
}
static bool become(unsigned model) {
    if (changing) return false;
    changing = true;                            // loading runs frames, which can land back here
    const bool ok = loadModel(model);
    if (ok) {
        const auto guns = gunsOwned();
        g::SET_PLAYER_MODEL(g::PLAYER_ID(), model);
        g::SET_PED_DEFAULT_COMPONENT_VARIATION(me());
        g::SET_MODEL_AS_NO_LONGER_NEEDED(model);
        gunsGive(guns);
    }
    changing = false;
    return ok;
}
static void beMyself() {
    if (!turned) return;
    if (g::GET_ENTITY_MODEL(me()) == static_cast<int>(turned) && become(mine)) wear(outfit);
    turned = 0;
}
static void turnInto(const Who &w) {
    if (g::GET_MISSION_FLAG()) return toast("Finish the mission first.");
    if (myCar()) return toast("Get out of the car first.");
    if (!turned) { mine = g::GET_ENTITY_MODEL(me()); outfit = wearing(); }
    if (become(joaat(w.model))) turned = joaat(w.model); else toast(std::string(w.name) + " isn't in your game.");
}
static void bodyWatch() {
    if (!turned || changing) return;
    if (g::GET_ENTITY_MODEL(me()) != static_cast<int>(turned)) turned = 0;           // switched character
    else if (g::IS_PLAYER_DEAD(g::PLAYER_ID()) || g::GET_MISSION_FLAG() || (!menuOpen() && holding(19))) beMyself(); // the game hangs if a stranger dies, starts a mission or switches character
}

// --- walks ---
static int walk;
static const char *WALKS[] = {nullptr, "move_m@drunk@verydrunk", "move_m@injured", "move_f@sexy@a", "move_m@gangster@a", "move_m@swagger@b", "move_m@brave", "move_p_m_zero_rucksack"};
static void setWalk() {
    if (!WALKS[walk]) return g::RESET_PED_MOVEMENT_CLIPSET(me(), 0.5f);
    g::REQUEST_CLIP_SET(WALKS[walk]);
    for (const auto end = nowMs() + 2000; !g::HAS_CLIP_SET_LOADED(WALKS[walk]);) { if (nowMs() > end) return toast("That walk didn't load."); frame(); }
    g::SET_PED_MOVEMENT_CLIPSET(me(), WALKS[walk], 0.5f);
}

void bodyTick() { bodyWatch(); flyTick(); }

Page &becomePage() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Player / Turn into";
        p.items.push_back(action("Back to myself", "Your own body, clothes and guns.", beMyself));
        for (const Who &w : WHO) p.items.push_back(action(w.name, "You turn back when you die or start a mission.", [&w] { turnInto(w); }));
    }
    return p;
}
void bodyItems(Page &p) {
    session(&fly);
    whenOff([] { fly = false; land(); beMyself(); if (walk) { walk = 0; setWalk(); } });
    p.items.insert(p.items.begin(), {
        toggle("Fly through everything", "Walk where you look. Space up, Ctrl down, Shift fast.", &fly),
        choice("Flying speed", "Works for the car you're in too.", &flySpeed, {"Slow", "Normal", "Fast", "Crazy"}, [] {}),
        link("Turn into someone else", "Animals, aliens, heroes, story characters.", &becomePage()),
        link("Moves", "Push-ups, yoga, party and more.", &movesPage()),
    });
    p.items.push_back(choice("Walk style", "How you walk around.", &walk, {"Normal", "Very drunk", "Hurt", "Strut", "Gangster", "Swagger", "Brave", "Backpack"}, setWalk));
    p.items.push_back(action("Random clothes", "Something different every time.", [] { g::SET_PED_RANDOM_COMPONENT_VARIATION(me(), 0); }));
}
