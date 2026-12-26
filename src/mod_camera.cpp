// Camera: Movie cameras, drone, bodycam and photo mode.
#include "mods.h"
#include "natives.h"
#include <algorithm>
#include <cmath>

namespace {                                    // several of these files use the same names
enum { NORMAL, BODY, SHOULDER, CHASE, HOOD, WHEEL, HELI, SIDE, TOP, SECURITY, ORBIT };
enum { NONE, DRONE, PHOTO };
static int view, fovPick, shakePick, lookPick, tiltPick, freeMode;
static bool movie, bars, phone, blurry;
static int cam, shown, shakeOn, shot;                 // the one camera, and what it's doing now
static bool barsOn, snap;
static const char *lookOn;
static Vec3 pos, freeAt;
static float yaw, pitch, freeFov, spin;
static unsigned long long lastMs, shotUntil;
static const int FOVS[] = {0, 30, 50, 70, 90, 110};
static const float TILTS[] = {0, 10, 25, 45, -10, -25, -45};
static const char *const LOOKS[] = {nullptr, "NG_filmic01", "NG_filmnoir_BW01", "rply_saturation", "scanline_cam_cheap"};
constexpr float RAD = 0.017453f, REACH = 120;

static void setLook(const char *want) {
    if (want == lookOn) return;
    if (want) { g::SET_TIMECYCLE_MODIFIER(want); g::SET_TIMECYCLE_MODIFIER_STRENGTH(1.0f); } else { g::CLEAR_TIMECYCLE_MODIFIER(); setFilter(); }
    lookOn = want;
}
static void setBars(bool on) { if (on != barsOn) g::SET_WIDESCREEN_BORDERS(barsOn = on, 500); }
static void release() {
    if (!cam) return;
    g::RENDER_SCRIPT_CAMS(false, false, 0, true, false, 0);
    g::SET_CAM_ACTIVE(cam, false);
    g::DESTROY_CAM(cam, false);
    cam = 0; shakeOn = 0; shown = NORMAL;
}
static void endFree() {
    if (!freeMode) return;
    posed = false; modTime = false;
    if (freeMode == PHOTO) { g::SET_TIME_SCALE(1.0f); applySlowMotion(); }
    else g::CLEAR_FOCUS();
    freeMode = NONE; snap = true;
}
static void leaveFree() { endFree(); activityEnd(); }
static void stop() {
    if (freeMode) leaveFree();
    posed = false; modTime = false;
    view = fovPick = shakePick = 0; movie = bars = phone = false;
    release(); setLook(nullptr); setBars(false);
}

static bool makeCam() {
    if (cam) return true;
    cam = g::CREATE_CAM("DEFAULT_SCRIPTED_CAMERA", false);
    if (!cam) return false;
    g::SET_CAM_ACTIVE(cam, true);
    g::RENDER_SCRIPT_CAMS(true, false, 0, true, false, 0);
    snap = true;
    return true;
}
static void place(Vec3 at, float p, float roll, float y, float fov) {
    g::SET_CAM_COORD(cam, at.x, at.y, at.z);
    g::SET_CAM_ROT(cam, p, roll, y, 2);
    g::SET_CAM_FOV(cam, fov);
}
static void aim(Vec3 from, Vec3 to, float fov) {
    const float dx = to.x - from.x, dy = to.y - from.y, dz = to.z - from.z;
    place(from, std::atan2(dz, std::hypot(dx, dy)) / RAD, 0, std::atan2(-dx, dy) / RAD, fov);
}

static void startFree(int mode, const char *name) {
    if (!activityStart(name, endFree)) return;
    if (!makeCam()) { activityEnd(); toast("The camera is not available right now."); return; }
    freeAt = g::GET_GAMEPLAY_CAM_COORD();
    const Vec3 r = g::GET_GAMEPLAY_CAM_ROT(2);
    pitch = r.x; yaw = r.z; freeFov = fovPick ? float(FOVS[fovPick]) : 60.0f;
    posed = true; modTime = mode == PHOTO;
    freeMode = mode; lastMs = nowMs();
}

static float axis(int control) { return g::GET_DISABLED_CONTROL_NORMAL(0, control); }
static bool down(int control) { return g::IS_DISABLED_CONTROL_PRESSED(0, control); }
static void freeTick(float dt) {
    g::DISABLE_ALL_CONTROL_ACTIONS(0);                // your character stands still; the menu reads its own keys
    if (!menuOpen()) {
        yaw -= axis(1) * 4; pitch = std::clamp(pitch - axis(2) * 4, -89.0f, 89.0f);
        const float go = -axis(31) * 15 * dt, side = axis(30) * 15 * dt;
        const float sy = std::sin(yaw * RAD), cy = std::cos(yaw * RAD), cp = std::cos(pitch * RAD);
        freeAt.x += -sy * cp * go + cy * side;
        freeAt.y += cy * cp * go + sy * side;
        freeAt.z += std::sin(pitch * RAD) * go + (down(22) - down(21)) * 8 * dt;
        const int zoom = (down(242) || down(25)) - (down(241) || down(24));
        freeFov = std::clamp(freeFov + zoom * 60 * dt, 15.0f, 110.0f);
    }
    const Vec3 mine = myPlace();
    const float dx = freeAt.x - mine.x, dy = freeAt.y - mine.y, dz = freeAt.z - mine.z, far = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (far > REACH) freeAt = vec(mine.x + dx * REACH / far, mine.y + dy * REACH / far, mine.z + dz * REACH / far);
    const bool photo = freeMode == PHOTO;
    place(freeAt, pitch, photo ? TILTS[tiltPick] : 0, yaw, freeFov);
    if (!photo) g::SET_FOCUS_POS_AND_VEL(freeAt.x, freeAt.y, freeAt.z, 0, 0, 0);     // load the world around the drone
    else {
        g::SET_TIME_SCALE(0.0f);
        g::HIDE_HUD_AND_RADAR_THIS_FRAME();
        g::SET_CAM_DOF_STRENGTH(cam, blurry ? 1.0f : 0.0f);
        if (blurry) { g::SET_CAM_NEAR_DOF(cam, 1.0f); g::SET_CAM_FAR_DOF(cam, 12.0f); g::SET_USE_HI_DOF(); }
        if (ask(Key::E, "Next look")) lookPick = (lookPick + 1) % 5;
        if (ask(Key::R, "Tilt")) tiltPick = (tiltPick + 1) % 7;
    }
    if (ask(Key::G, "Leave")) leaveFree();
}

static void viewTick(int v, float dt) {
    const int ped = me(), car = myCar(), e = car ? car : ped;
    const auto off = [e](float x, float y, float z) { return g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(e, x, y, z); };
    const Vec3 at = g::GET_ENTITY_COORDS(e, false), head = vec(at.x, at.y, at.z + 0.5f);
    const float h = g::GET_ENTITY_HEADING(e);
    const bool fresh = snap || v != shown;
    float fov = 60;
    const auto wide = [&fov](float normal) { fov = fovPick ? float(FOVS[fovPick]) : normal; return fov; };
    spin += dt;
    switch (v) {
    case NORMAL: { const Vec3 r = g::GET_GAMEPLAY_CAM_ROT(2); place(g::GET_GAMEPLAY_CAM_COORD(), r.x, r.y, r.z, wide(50)); break; }
    case BODY: place(g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ped, 0, 0.25f, 0.4f), -5 + std::sin(spin * 3.1f), std::sin(spin * 1.7f) * 2,
                     g::GET_ENTITY_HEADING(ped), wide(95)); break;
    case SHOULDER: {
        const Vec3 r = g::GET_GAMEPLAY_CAM_ROT(2);
        const float sy = std::sin(r.z * RAD), cy = std::cos(r.z * RAD), back = car ? 4.5f : 1.3f, side = car ? 0.9f : 0.55f;
        place(vec(at.x + sy * back + cy * side, at.y - cy * back + sy * side, at.z + (car ? 1.4f : 0.65f)), r.x, 0, r.z, wide(45));
        break;
    }
    case CHASE: {
        const Vec3 want = off(0, car ? -7.0f : -4.0f, car ? 0.3f : 0.0f);
        const float k = fresh || std::hypot(want.x - pos.x, want.y - pos.y) > 30 ? 1 : 1 - std::exp(-5 * dt);
        pos = vec(pos.x + (want.x - pos.x) * k, pos.y + (want.y - pos.y) * k, pos.z + (want.z - pos.z) * k);
        aim(pos, head, wide(85));
        break;
    }
    case HOOD: aim(car ? off(0.9f, 2.8f, 0.7f) : off(0.4f, 1.3f, 0.7f), head, wide(40)); break;
    case WHEEL: place(off(car ? -1.3f : -0.6f, -1.7f, -0.25f), 2, 0, h, wide(80)); break;
    case HELI: aim(vec(at.x + std::sin(spin * 0.25f) * 25, at.y + std::cos(spin * 0.25f) * 25, at.z + 25), at, wide(35)); break;
    case SIDE: aim(vec(at.x, at.y - 14, at.z + 1), head, wide(40)); break;
    case TOP: place(vec(at.x, at.y, at.z + 35), -89.9f, 0, 0, wide(50)); break;
    case SECURITY:
        if (fresh || std::hypot(at.x - pos.x, at.y - pos.y) > 28) pos = off(9, 16, 7);     // a new corner up ahead
        aim(pos, at, wide(55));
        break;
    case ORBIT: aim(vec(at.x + std::sin(spin * 0.6f) * 6, at.y + std::cos(spin * 0.6f) * 6, at.z + 1.5f), head, wide(55)); break;
    }
    shown = v; snap = false;
}

static void tick() {
    static unsigned long long wait;
    if (nowMs() < wait) return;
    if (!view && !movie && !fovPick && !shakePick && !phone && !bars && !freeMode && !cam && !barsOn && !lookOn) return;
    // the menu isn't run while paused, so hand the camera back as the pause menu is opened
    if (g::IS_DISABLED_CONTROL_PRESSED(2, 199) || g::IS_DISABLED_CONTROL_PRESSED(2, 200)) {
        if (freeMode) leaveFree();
        release(); setLook(nullptr); wait = nowMs() + 500; return;     // your choices come back afterwards
    }
    setBars(bars);
    const unsigned long long now = nowMs();
    const float dt = std::min((now - lastMs) / 1000.0f, 0.1f);       // real time: photo mode stops the game's clock
    lastMs = now;
    setLook(freeMode == PHOTO && lookPick ? LOOKS[lookPick] : phone ? LOOKS[4] : nullptr);
    int v = view;
    const bool filming = movie && !freeMode && myCar();
    if (filming) {
        static const int SHOTS[] = {CHASE, WHEEL, HELI, HOOD, SECURITY, ORBIT, TOP};
        if (now >= shotUntil) { shot = (shot + 1) % 7; shotUntil = now + 6000; }
        v = SHOTS[shot];
    }
    if (!freeMode && !v && !fovPick && !shakePick && !phone) { release(); return; }
    if (!makeCam()) return;
    if (freeMode) freeTick(dt); else viewTick(v, dt);
    const int shake = freeMode == PHOTO ? 0 : shakePick ? shakePick : phone ? 1 : 0;
    if (cam && shake != shakeOn) {
        static const char *const SHAKES[] = {"HAND_SHAKE", "ROAD_VIBRATION_SHAKE", "SKY_DIVING_SHAKE"};
        if (shake) g::SHAKE_CAM(cam, SHAKES[shake - 1], 1.0f); else g::STOP_CAM_SHAKING(cam, true);
        shakeOn = shake;
    }
}

static Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Camera";
        session(&movie); session(&bars); session(&phone); session(&blurry);
        const auto none = [] {};
        p.items = {
            choice("Camera view", "Pick how you see the game.", &view,
                {"Normal", "Bodycam", "Shoulder", "Movie chase", "Hood close-up", "Wheel cam", "News helicopter", "Side scroller", "Top down", "Security camera", "Orbit"}, none),
            toggle("Movie mode", "Changes angles by itself while you drive.", &movie),
            action("Drone", "Fly the camera around while you stand still.", [] { startFree(DRONE, "Drone"); }),
            action("Photo mode", "Freeze the world and frame a picture.", [] { startFree(PHOTO, "Photo mode"); }),
            choice("Field of view", "How wide the camera sees.", &fovPick, {"Auto", "30", "50", "70", "90", "110"}, none),
            choice("Camera shake", "Add some movement to the picture.", &shakePick, {"Off", "Handheld", "Rough road", "Wild"}, none),
            toggle("Black bars", "The wide movie frame.", &bars),
            toggle("Phone video", "Shaky, grainy, like a phone clip.", &phone),
            choice("Photo look", "The colors in photo mode.", &lookPick, {"Normal", "Film", "Black and white", "Rich", "Grainy"}, none),
            choice("Photo tilt", "Lean the camera in photo mode.", &tiltPick, {"Level", "10 right", "25 right", "45 right", "10 left", "25 left", "45 left"}, none),
            toggle("Photo blur", "Soft background in photo mode.", &blurry),
        };
    }
    return p;
}
}
const Mod cameraMod = {"Camera", "Movie cameras, drone, bodycam and photo mode.", In::Main, page, tick, stop};
