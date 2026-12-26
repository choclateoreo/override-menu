// Body moves: Lean, sit, whistle, hands up, limp when hurt.
#include "mods.h"
#include "natives.h"
#include <cmath>

namespace {                                    // several of these files use the same names
enum Act { NONE, LEAN, SIT, HANDS, FOLD, AID, BREATH, IDLE };
static bool lean, prompts = true, styles = true, breath, idles = true, stumbles, vault = true, aid = true;
static bool sprinting, high;
static int step, vaultRay, *ownWalk;           // ownWalk: the Player page's Walk style, which wins
static Vec3 leanSpot;
static Act act;
static bool low, canLean, winded;
static const char *style;                      // the walk we put on, nullptr when none
static float rate = 1, wallHeading;
static int ray, bench;
static unsigned long long look, stillSince, sprinted, actAt, stumbleAt, vaultAt, glanceAt, aidAt;

static void end() {
    if (act == NONE) return;
    if (act != IDLE) posed = false;
    act = NONE; g::CLEAR_PED_TASKS(me()); stillSince = 0;
}
static bool chosen() {
    if (!ownWalk)
        for (Item &i : playerPage().items) if (i.label == "Walk style") ownWalk = i.index;
    return ownWalk && *ownWalk;
}
static void unstyle() {
    if (style && !chosen()) g::RESET_PED_MOVEMENT_CLIPSET(me(), 0.5f);
    style = nullptr; rate = 1;
}
static void stop() {
    end(); unstyle();
    low = canLean = winded = sprinting = high = false; ray = vaultRay = bench = step = 0; sprinted = 0;
}
static bool free_() { return !myCar() && !g::IS_PED_RAGDOLL(me()) && !g::IS_PED_SWIMMING(me()) && !g::IS_PED_FALLING(me()); }
static void scenario(const char *name) { g::TASK_START_SCENARIO_IN_PLACE(me(), name, 0, true); }
static bool start(Act what) {
    if (!needSix()) return false;
    if (!free_()) { toast("Stand on your own two feet first."); return false; }
    if (posed && (act == NONE || act == IDLE)) { toast("Finish what you're doing first."); return false; }
    end(); act = what; posed = true; actAt = playMs(); step = 0;
    return true;
}
static void sit() {
    if (!start(SIT)) return;
    if (!bench || !g::DOES_ENTITY_EXIST(bench)) return scenario("WORLD_HUMAN_PICNIC");
    const Vec3 mine = myPlace(), local = g::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(bench, mine.x, mine.y, mine.z);
    // The end of the bench you're by, not always the middle. Not teleported, so you step in and sit down.
    const Vec3 at = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(bench, std::fmax(-0.6f, std::fmin(0.6f, local.x)), 0, 0.5f);
    g::TASK_START_SCENARIO_AT_POSITION(me(), "PROP_HUMAN_SEAT_BENCH", at.x, at.y, at.z, g::GET_ENTITY_HEADING(bench) + 180, -1, true, false);
}
// Step up to the wall and turn your back to it, then the scenario plays its own way in.
static void leanOn() {
    if (!start(LEAN)) return;
    g::TASK_GO_STRAIGHT_TO_COORD(me(), leanSpot.x, leanSpot.y, leanSpot.z, 1.0f, 1500, wallHeading, 0.1f);
}
static void handsUp() { if (start(HANDS)) g::TASK_HANDS_UP(me(), -1, 0, -1, 0); }
static void fold() {
    if (!start(FOLD)) return;
    static constexpr const char *DICT = "amb@world_human_hang_out_street@female_arms_crossed@base";
    const bool ready = loadAnim(DICT);
    if (act != FOLD) return;
    if (!ready) return end();
    play(me(), DICT, "base", 49);
}
static void wave() {
    if (!needSix() || !free_()) return;
    end(); gesture(me(), "gesture_hello");
}
static void whistle() {
    if (!needSix() || !free_()) return;
    if (!posed) gesture(me(), "gesture_come_here_soft");
    int dogs = 0;
    for (const int p : nearbyPeds(20)) {
        g::TASK_LOOK_AT_ENTITY(p, me(), 4000, 0, 2);
        const unsigned m = g::GET_ENTITY_MODEL(p);
        for (const char *d : {"a_c_retriever", "a_c_shepherd", "a_c_husky", "a_c_rottweiler", "a_c_poodle", "a_c_pug", "a_c_westy", "a_c_chop"})
            if (m == joaat(d)) { g::TASK_GO_TO_ENTITY(p, me(), 8000, 1.5f, 2, 0, 0); ++dogs; break; }
    }
    toast(dogs ? "You whistle. A dog comes running." : "You whistle. People look over.");
    for (Item &i : partnerMod.page().items) if (i.label == "Call your partner") { i.run(); break; }
}

// Probes answer a frame or so after they're asked.
static int ahead(float far, float height) {
    const Vec3 a = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 0, 0, height), b = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 0, far, height);
    return g::START_SHAPE_TEST_LOS_PROBE(a.x, a.y, a.z, b.x, b.y, b.z, 1 | 2 | 16, me(), 7);
}
static void probe() {
    if (!ray) { ray = ahead(1.0f, -0.15f); return; }
    int hit = 0; Vec3 where{}, normal{}; int what = 0;
    const int state = g::GET_SHAPE_TEST_RESULT(ray, &hit, &where, &normal, &what);
    if (state == 1) return;
    ray = 0; canLean = state == 2 && hit && std::abs(normal.z) < 0.3f;
    if (!canLean) return;
    wallHeading = std::atan2(-normal.x, normal.y) * 57.29578f;       // your back to the wall, however you walked up
    leanSpot = vec(where.x + normal.x * 0.4f, where.y + normal.y * 0.4f, myPlace().z);
}
// Something in the way at the knees and nothing at the head: hop it instead of stopping dead.
static void hop(unsigned long long t) {
    int hit = 0; Vec3 where{}, normal{}; int what = 0;
    const int state = g::GET_SHAPE_TEST_RESULT(vaultRay, &hit, &where, &normal, &what);
    if (state == 1) return;
    vaultRay = 0;
    if (state != 2 || !sprinting || !free_()) return;
    if (!high) { if (hit && normal.z < 0.4f) {      // a hill or stairs is not a wall
 high = true; vaultRay = ahead(2.2f, 0.7f); } return; }
    if (!hit) { g::TASK_CLIMB(me(), true); vaultAt = t + 2000; }
}
static void around() {
    bench = 0;
    if (!prompts) return;
    const Vec3 mine = myPlace();
    for (const char *model : {"prop_bench_01a", "prop_bench_05", "prop_bench_09"})
        if ((bench = g::GET_CLOSEST_OBJECT_OF_TYPE(mine.x, mine.y, mine.z, 1.8f, joaat(model), false, false, false)) != 0) break;
}

static float distanceFlat(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
// How you carry yourself: hurt first, then the law, the sky and the hour.
static void walk(unsigned long long t, float speed) {
    if (chosen()) { style = nullptr; rate = 1; return; }
    const int health = g::GET_ENTITY_HEALTH(me());
    const char *want = nullptr;
    rate = 1;
    if (health < 150) { want = "move_m@injured"; rate = health < 100 ? 0.75f : 0.75f + (health - 100) * 0.005f; }     // eases as you heal
    else if (g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) > 0) {
        want = "move_m@shadyped@a";
        if (!posed && speed > 0.5f && speed < 3 && t >= glanceAt) {      // a look over your shoulder
            glanceAt = t + 4000 + dice(3000);
            const Vec3 back = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), dice(2) ? 2.0f : -2.0f, -3, 0.6f);
            g::TASK_LOOK_AT_COORD(me(), back.x, back.y, back.z, 1500, 16, 2);
        }
    } else if (g::GET_RAIN_LEVEL() > 0.3f) want = "move_m@hurry@a";
    else if (const unsigned sky = g::GET_PREV_WEATHER_TYPE_HASH_NAME(); sky == joaat("SNOW") || sky == joaat("XMAS") || sky == joaat("BLIZZARD") || sky == joaat("SNOWLIGHT") || myPlace().z > 450) want = "move_m@hurry@b";
    else if (g::IS_PED_ARMED(me(), 4)) want = "move_m@brave";
    else if (g::GET_CLOCK_HOURS() < 5) want = "move_m@tired";
    if (want == style) return;
    if (!want) return unstyle();
    if (!g::HAS_CLIP_SET_LOADED(want)) return g::REQUEST_CLIP_SET(want);
    g::SET_PED_MOVEMENT_CLIPSET(me(), want, 0.5f); style = want;
}
// The poses that run by the clock.
static void posing(unsigned long long t) {
    if (act == LEAN && !step && (distanceFlat(myPlace(), leanSpot) < 0.3f || t > actAt + 1500)) { step = 1; scenario("WORLD_HUMAN_LEANING"); }
    if (act == AID && t > actAt + 5000) {
        end(); aidAt = t + 90000;
        if (g::GET_ENTITY_HEALTH(me()) < 160) g::SET_ENTITY_HEALTH(me(), 160, 0, 0);
        toast("Patched up. That will hold for now.");
    }
    if (act == BREATH && t > actAt + 6000) end();     // the pose blends out by itself
}

static void tick() {
    const auto t = playMs();
    // The crouch in six.cpp owns the walk while you're down.
    if (crouching() && !low) { style = nullptr; rate = 1; }
    low = crouching();
    if (act == IDLE && posed) act = NONE;          // someone else has the body now, leave their tasks alone
    if (act != NONE) {
        const bool moved = std::abs(g::GET_DISABLED_CONTROL_NORMAL(0, 30)) > 0.3f || std::abs(g::GET_DISABLED_CONTROL_NORMAL(0, 31)) > 0.3f || held(22) || held(24) || held(25);
        if (!free_() || (moved && t > actAt + 500)) return end();
        if (act != IDLE && act != BREATH && ask(Key::G, act == SIT || act == AID ? "Stand up" : "Stop")) return end();
        posing(t);
        if (act != IDLE && act != NONE) return;
    }
    if (rate < 1) g::SET_PED_MOVE_RATE_OVERRIDE(me(), rate);
    if (vaultRay) hop(t);
    if (t >= look) {
        look = t + 250;
        if (!free_()) { sprinting = false; if (myCar()) unstyle(); canLean = false; bench = 0; stillSince = 0; return; }
        const float speed = g::GET_ENTITY_SPEED(me());
        if (drunk) { style = nullptr; rate = 1; } else if (styles && !low) walk(t, speed); else if (!low) unstyle();
        if (speed > 0.2f) stillSince = 0; else if (!stillSince) stillSince = t;
        const bool sprint = sprinting = g::IS_PED_SPRINTING(me());
        if (vault && sprint && !vaultRay && t >= vaultAt && !menuOpen()) { high = false; vaultRay = ahead(2.2f, -0.45f); }
        if (sprint) sprinted += 250; else if (speed > 0.5f) sprinted = sprinted > 250 ? sprinted - 250 : 0;
        if (sprinted >= 8000) winded = true;
        if (winded && speed < 0.5f && breath && !posed && !low && !handsBusy() && !activityOn() && !g::IS_PED_ARMED(me(), 7)) {
            winded = false; sprinted = 0;
            act = BREATH; posed = true; actAt = t;
            const bool ready = loadAnim("move_m@_idles@out_of_breath");          // frames run here, so look again after
            if (act != BREATH) return;
            if (!ready) return end();
            play(me(), "move_m@_idles@out_of_breath", "idle_a", 1);          // bent over, hands on knees
            return;
        }
        if (stumbles && sprint && t >= stumbleAt)
            for (const int p : closestPeds(2))
                if (alive(p) && !isMine(p) && distanceTo(p) < 1.1f) { g::SET_PED_TO_RAGDOLL(me(), 600, 900, 2, false, false, false); stumbleAt = t + 5000; break; }
        if (stillSince && !posed && !low) {
            around();
            if (lean && !g::IS_PED_ARMED(me(), 7)) probe(); else canLean = false;
            if (idles && act == NONE && t > stillSince + 20000 && !handsBusy() && !menuOpen() && !activityOn() && !g::IS_PED_USING_ANY_SCENARIO(me()) && g::IS_PLAYER_CONTROL_ON(g::PLAYER_ID())) { act = IDLE; actAt = t; scenario("WORLD_HUMAN_STAND_IMPATIENT"); }
        } else { canLean = false; bench = 0; }
    }
    if (posed || low || !stillSince || t < stillSince + 700 || activityOn()) return;       // only once you've really stopped
    if (aid && t >= aidAt && g::GET_ENTITY_HEALTH(me()) < 130 && g::GET_PLAYER_WANTED_LEVEL(g::PLAYER_ID()) == 0) {
        if (ask(Key::E, "Patch yourself up") && start(AID)) scenario("CODE_HUMAN_MEDIC_KNEEL");
    } else if (bench) { if (ask(Key::E, "Sit")) sit(); }
    else if (canLean && lean && ask(Key::E, "Lean")) leanOn();
}

Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Body moves";
        remember("ModMovesLean", &lean, true); remember("ModMovesPrompts", &prompts, true); remember("ModMovesStyles", &styles, true);
        remember("ModMovesBreath", &breath, true); remember("ModMovesIdle", &idles, true); remember("ModMovesStumble", &stumbles);
        remember("ModMovesVault", &vault, true); remember("ModMovesAid", &aid, true);
        p.items = {
            action("Sit down", "On a bench if one is close. G to stand.", sit),
            action("Hands up", "Move or press G to lower them.", handsUp),
            action("Whistle", "Calls your partner. Dogs come over.", whistle),
            action("Wave", "A friendly hello.", wave),
            action("Fold arms", "Stand with your arms crossed.", fold),
            toggle("Lean on walls", "Walk up to a wall with empty hands.", &lean),
            toggle("Benches", "A choice to sit when you stop at one.", &prompts),
            toggle("Walk by mood", "Hurt, wanted, rain, cold and night.", &styles),
            toggle("Vault at a sprint", "Hop low walls and car hoods on the run.", &vault),
            toggle("First aid", "Badly hurt and standing still? Patch up.", &aid),
            toggle("Out of breath", "Catch your breath after a long run.", &breath),
            toggle("Idle habits", "Fidget after 20 seconds standing still.", &idles),
            toggle("Stumbles", "Running into people trips you up.", &stumbles),
        };
    }
    return p;
}
}
const Mod movesMod = {"Body moves", "Lean, sit, whistle, hands up, limp when hurt.", In::Six, page, tick, stop};
