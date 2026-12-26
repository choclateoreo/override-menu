// Extra car tricks: paint, plates, saved cars, flying, jumping, rockets, autopilot.
#include "features.h"
#include "natives.h"
#include <algorithm>
#include <cmath>
#include <sstream>

static const struct Paint { const char *name; int id; } PAINTS[] = {{"Black", 0}, {"White", 111}, {"Red", 27}, {"Orange", 38}, {"Yellow", 88}, {"Lime", 92}, {"Dark green", 49}, {"Blue", 64},
    {"Bright blue", 70}, {"Purple", 145}, {"Hot pink", 135}, {"Chrome", 120}, {"Gold", 158}, {"Brushed gold", 159}, {"Brushed steel", 117}, {"Matte black", 12}, {"Matte white", 131}, {"Matte red", 39}, {"Matte green", 55}};
static int mainPaint, secondPaint, power, smoke, driveStyle;
static bool rainbow, flyCar, jumpCar, rockets, speedo;
static int rainbowCar, poweredCar;
static constexpr int SLOTS = 9, MODS = 50;

static void withCar(void (*job)(int)) { if (const int car = myCar()) job(car); else toast("Get in a car first."); }
static void setPaint(int car) {
    rainbow = false;
    g::CLEAR_VEHICLE_CUSTOM_PRIMARY_COLOUR(car); g::CLEAR_VEHICLE_CUSTOM_SECONDARY_COLOUR(car);
    g::SET_VEHICLE_COLOURS(car, PAINTS[mainPaint].id, PAINTS[secondPaint].id);
}
static void setPower(int car) { static const float MORE[] = {0, 50, 150, 400}; g::MODIFY_VEHICLE_TOP_SPEED(car, MORE[power]); poweredCar = power ? car : 0; }
static void setSmoke(int car) {
    static const int C[][3] = {{255, 255, 255}, {255, 30, 30}, {255, 140, 0}, {255, 230, 0}, {40, 255, 60}, {40, 120, 255}, {190, 50, 255}, {255, 80, 190}, {5, 5, 5}};
    g::SET_VEHICLE_MOD_KIT(car, 0); g::TOGGLE_VEHICLE_MOD(car, 20, true);
    g::SET_VEHICLE_TYRE_SMOKE_COLOR(car, C[smoke][0], C[smoke][1], C[smoke][2]);
}
static void flip(int car) { const float h = g::GET_ENTITY_HEADING(car); g::SET_ENTITY_ROTATION(car, 0, 0, h, 2, true); g::SET_VEHICLE_ON_GROUND_PROPERLY(car, 5.0f); }

void fireRocket(const Vec3 &from, const Vec3 &to) {
    const unsigned rocket = joaat("weapon_vehicle_rocket");
    if (!g::HAS_WEAPON_ASSET_LOADED(rocket)) return g::REQUEST_WEAPON_ASSET(rocket, 31, 0);
    g::SHOOT_SINGLE_BULLET_BETWEEN_COORDS(from.x, from.y, from.z, to.x, to.y, to.z, 250, true, rocket, me(), true, false, 200.0f);
}

// --- autopilot ---
static bool driving;
static void driveTo() {
    const int car = myCar();
    if (!car) return toast("Get in a car first.");
    const float speed = driveStyle ? 60.0f : 24.0f;
    const int style = driveStyle ? 786468 : 786603;
    if (g::IS_WAYPOINT_ACTIVE()) {
        const Vec3 at = g::GET_BLIP_INFO_ID_COORD(g::GET_FIRST_BLIP_INFO_ID(g::GET_WAYPOINT_BLIP_ENUM_ID()));
        g::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(me(), car, at.x, at.y, at.z, speed, style, 20);
        toast("Driving to your marker. Pick Stop driving to take over.");
    } else { g::TASK_VEHICLE_DRIVE_WANDER(me(), car, speed, style); toast("No marker, so just cruising around."); }
    driving = true;
}
static void stopDriving() { if (driving) g::CLEAR_PED_TASKS(me()); driving = false; }

// --- saved cars: name|model|paint|paint|tint|mods ---
static std::string slot(int i) { return "Car" + std::to_string(i + 1); }
static void saveCar() {
    const int car = myCar();
    if (!car) return toast("Get in a car first.");
    int i = 0;
    while (i < SLOTS && !settingRead(slot(i).c_str()).empty()) ++i;
    if (i == SLOTS) return toast("All nine spots are full. Remove one first.");
    std::string name;
    for (const char c : carName(g::GET_ENTITY_MODEL(car))) if (c >= ' ' && c < 127 && c != '|' && c != '=') name += c;
    int a = 0, b = 0;
    g::GET_VEHICLE_COLOURS(car, &a, &b);
    std::ostringstream out;
    out << name << '|' << static_cast<unsigned>(g::GET_ENTITY_MODEL(car)) << '|' << a << '|' << b << '|' << g::GET_VEHICLE_WINDOW_TINT(car) << '|';
    for (int m = 0; m < MODS; ++m) out << (m ? "," : "") << g::GET_VEHICLE_MOD(car, m);
    settingWrite(slot(i).c_str(), out.str());
    toast(name + " saved.");
}
static void loadCar(const std::string &text) {
    std::istringstream in(text);
    std::string name, field;
    unsigned model = 0; int a = 0, b = 0, tint = 0; char skip = 0;
    if (!std::getline(in, name, '|') || !(in >> model >> skip >> a >> skip >> b >> skip >> tint >> skip)) return toast("That saved car is damaged.");
    const int car = spawnCar(model, name, true);
    if (!car) return;
    g::SET_VEHICLE_MOD_KIT(car, 0);
    for (int m = 0, value; m < MODS && in >> value; ++m, in >> skip) if (value >= 0 && !(m >= 17 && m <= 22)) g::SET_VEHICLE_MOD(car, m, value, false);
    g::SET_VEHICLE_COLOURS(car, a, b); g::SET_VEHICLE_WINDOW_TINT(car, tint);
}
static void fillSaved(Page &page, bool removing) {
    page.items.clear();
    if (!removing) page.items.push_back(action("Save the car I'm in", "Keeps its paint and upgrades, even after a restart.", saveCar));
    for (int i = 0; i < SLOTS; ++i) {
        const std::string text = settingRead(slot(i).c_str());
        if (text.empty()) continue;
        const std::string name = text.substr(0, text.find('|'));
        if (removing) page.items.push_back(action(name, "Enter to forget this car.", [i] { settingWrite(slot(i).c_str(), ""); }));
        else page.items.push_back(action(name, "Enter to spawn it.", [text] { loadCar(text); }));
    }
}
Page &savedCarsPage() {
    static Page p, gone;
    p.title = "Cars / My saved cars"; gone.title = "Cars / Remove a saved car";
    gone.open = [](Page &page) { fillSaved(page, true); };
    p.open = [](Page &page) { fillSaved(page, false); page.items.push_back(link("Remove a saved car", "Frees up a spot.", &gone)); };
    return p;
}

static Page &platePage() {
    static Page p;
    p.typing = true; p.prompt = "Plate: "; p.empty = "Type up to 8 letters";
    p.open = [](Page &page) {
        page.items.clear();
        if (page.text.size() > 8) page.text.resize(8);
        if (page.text.empty()) return;
        std::string plate = page.text;
        for (char &c : plate) if (c >= 'a' && c <= 'z') c -= 32;
        page.items.push_back(action("Put " + plate + " on my car", "Enter to change the plate.", [plate] {
            if (const int car = myCar()) g::SET_VEHICLE_NUMBER_PLATE_TEXT(car, plate.c_str()); else toast("Get in a car first."); }));
    };
    return p;
}
static void nearestCar() {
    int best = 0; float far_ = 60;
    for (int car : nearbyCars(60)) if (const float d = distanceTo(car); d < far_ && g::IS_VEHICLE_SEAT_FREE(car, -1, false)) { far_ = d; best = car; }
    if (best) g::SET_PED_INTO_VEHICLE(me(), best, -1); else toast("No empty car nearby.");
}

bool carIsFlying() { return flyCar && holding(76); }
void garageTick() {
    const int car = myCar();
    if (rainbowCar && (!rainbow || rainbowCar != car)) {
        if (g::DOES_ENTITY_EXIST(rainbowCar)) { g::CLEAR_VEHICLE_CUSTOM_PRIMARY_COLOUR(rainbowCar); g::CLEAR_VEHICLE_CUSTOM_SECONDARY_COLOUR(rainbowCar); }
        rainbowCar = 0;
    }
    if (!car) { driving = false; return; }
    if (power && poweredCar != car) setPower(car);
    if (rainbow) {
        rainbowCar = car;
        const float t = nowMs() % 6000 / 6000.0f * 6.28318f;
        const auto wave = [t](float shift) { return static_cast<int>(127.5f + 127.5f * std::sin(t + shift)); };
        g::SET_VEHICLE_CUSTOM_PRIMARY_COLOUR(car, wave(0), wave(2.09f), wave(4.19f)); g::SET_VEHICLE_CUSTOM_SECONDARY_COLOUR(car, wave(3.14f), wave(5.23f), wave(1.05f));
    }
    if (flyCar && holding(76)) {                // handbrake: Space, or RB
        const Vec3 d = lookDirection();
        const float speed = holding(71) ? 95.0f : 40.0f;
        g::SET_ENTITY_ROTATION(car, g::GET_GAMEPLAY_CAM_ROT(2).x, 0, g::GET_GAMEPLAY_CAM_ROT(2).z, 2, true);
        g::SET_ENTITY_VELOCITY(car, d.x * speed, d.y * speed, d.z * speed + 1);
    }
    static bool jumpHeld = false, fireHeld = false;
    const bool jump = jumpCar && holding(73), fire = rockets && holding(47);
    if (jump && !jumpHeld) { const Vec3 v = g::GET_ENTITY_VELOCITY(car); g::SET_ENTITY_VELOCITY(car, v.x, v.y, v.z + 9); }
    if (fire && !fireHeld) for (float side : {-0.9f, 0.9f}) fireRocket(g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car, side, 3.2f, 0.4f), g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car, side, 150, 0.4f));
    jumpHeld = jump; fireHeld = fire;
    if (speedo) drawText(std::to_string(static_cast<int>(g::GET_ENTITY_SPEED(car) * 2.23694f)) + " MPH", 0.5f, 0.9f, 0.7f, 4, 255, 178, 36, 240, 1);
}
void garageItems(Page &p) {
    remember("Speedometer", &speedo); remember("CarJump", &jumpCar); remember("CarFly", &flyCar); remember("CarRockets", &rockets); session(&rainbow);
    whenOff([] { stopDriving(); if (power) { power = 0; if (const int car = myCar()) setPower(car); } });
    std::vector<std::string> names;
    for (const Paint &x : PAINTS) names.push_back(x.name);
    static Page paint, tricks;
    paint.title = "Cars / Paint and plate"; tricks.title = "Cars / Tricks";
    paint.items = {
        choice("Main color", "Changes right away.", &mainPaint, names, [] { withCar(setPaint); }), choice("Second color", "Changes right away.", &secondPaint, names, [] { withCar(setPaint); }),
        toggle("Rainbow paint", "Never stops changing.", &rainbow),
        choice("Tire smoke", "Do a burnout to see it.", &smoke, {"White", "Red", "Orange", "Yellow", "Green", "Blue", "Purple", "Pink", "Black"}, [] { withCar(setSmoke); }),
        link("License plate", "Write anything. Needs a keyboard.", &platePage()),
    };
    tricks.items = {
        toggle("Flying car", "Hold Space (RB) to fly where you look. Add gas to go faster.", &flyCar),
        toggle("Car jump", "Tap X (A on a controller) to hop.", &jumpCar), toggle("Car rockets", "Press G (D-pad left) to fire two rockets.", &rockets),
        choice("Engine power", "Raises the top speed.", &power, {"Normal", "Strong", "Stupid", "Insane"}, [] { withCar(setPower); }),
        toggle("Speedometer", "Shows your speed on screen.", &speedo),
        action("Drive me to my marker", "Autopilot. Cruises around if there's no marker.", driveTo), choice("Autopilot style", "For the next trip.", &driveStyle, {"Careful", "Crazy"}, [] {}),
        action("Stop driving", "You take the wheel again.", stopDriving), action("Flip it upright", "For when you land on the roof.", [] { withCar(flip); }),
        action("Get in the nearest car", "Puts you behind the wheel.", nearestCar),
        action("Open all doors", "Trunk and hood too.", [] { withCar([](int c) { for (int d = 0; d < 6; ++d) g::SET_VEHICLE_DOOR_OPEN(c, d, false, false); }); }),
        action("Close all doors", "Everything shut.", [] { withCar([](int c) { g::SET_VEHICLE_DOORS_SHUT(c, false); }); }),
        action("Blow it up", "Get out first, or turn on god mode.", [] { if (int c = g::GET_PLAYERS_LAST_VEHICLE(); c && g::DOES_ENTITY_EXIST(c)) g::EXPLODE_VEHICLE(c, true, false); else toast("You haven't driven anything yet."); }),
    };
    const auto spot = p.items.begin() + 1;
    p.items.insert(spot, {link("My saved cars", "Keep your favorites with paint and upgrades.", &savedCarsPage()), link("Paint and plate", "Colors, rainbow, tire smoke, license plate.", &paint), link("Tricks", "Flying, jumping, rockets, autopilot.", &tricks)});
}
