// Body moves: Lean, sit, whistle, hands up, limp when hurt.
#include "mods.h"
#include "natives.h"
#include <cmath>

namespace {                                    // several of these files use the same names
enum Act { NONE, LEAN, SIT, HANDS, FOLD, COP, KNEEL, IDLE };
static bool lean = true, prompts = true, styles = true, breath = true, idles = true, stumbles;
static Act act;
static bool low, canLean, winded;
static const char *style;                      // the walk we put on, nullptr when none
static float rate = 1, wallHeading;
static int ray, bench, body;
static unsigned long long look, stillSince, sprinted, actAt, stumbleAt;

static void end() {
    if (act == NONE) return;
    if (act != IDLE) posed = false;
    act = NONE; g::CLEAR_PED_TASKS(me()); stillSince = 0;
}
static void unstyle() {
    if (style) g::RESET_PED_MOVEMENT_CLIPSET(me(), 0.5f);
    style = nullptr; rate = 1;
}
static void stop() {
    end(); unstyle();
    low = canLean = winded = false; ray = bench = body = 0; sprinted = 0;
}
static bool free_() { return !myCar() && !g::IS_PED_RAGDOLL(me()) && !g::IS_PED_SWIMMING(me()) && !g::IS_PED_FALLING(me()); }
static void scenario(const char *name) { g::TASK_START_SCENARIO_IN_PLACE(me(), name, 0, true); }
static bool start(Act what) {
    if (!needSix()) return false;
    if (!free_()) { toast("Stand on your own two feet first."); return false; }
    if (posed && (act == NONE || act == IDLE)) { toast("Finish what you're doing first."); return false; }
    end(); act = what; posed = true; actAt = playMs();
    return true;
}
static void sit() {
    if (!start(SIT)) return;
    if (bench && g::DOES_ENTITY_EXIST(bench)) {
        const Vec3 at = g::GET_ENTITY_COORDS(bench, false);
        g::TASK_START_SCENARIO_AT_POSITION(me(), "PROP_HUMAN_SEAT_BENCH", at.x, at.y, at.z + 0.5f, g::GET_ENTITY_HEADING(bench) + 180, -1, true, true);
    } else scenario("WORLD_HUMAN_PICNIC");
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
static void stance() { if (start(COP)) scenario("WORLD_HUMAN_COP_IDLES"); }
static void wave() {
    if (!needSix() || !free_()) return;
    end(); gesture(me(), "gesture_hello");
}
static void whistle() {
    if (!needSix() || !free_()) return;
    int dogs = 0;
    for (const int p : nearbyPeds(20)) {
        g::TASK_LOOK_AT_ENTITY(p, me(), 4000, 0, 2);
        const unsigned m = g::GET_ENTITY_MODEL(p);
        for (const char *d : {"a_c_retriever", "a_c_shepherd", "a_c_husky", "a_c_rottweiler", "a_c_poodle", "a_c_pug", "a_c_westy", "a_c_chop"})
            if (m == joaat(d)) { g::TASK_GO_TO_ENTITY(p, me(), 8000, 1.5f, 2, 0, 0); ++dogs; break; }
    }
    toast(dogs ? "You whistle. A dog comes running." : "You whistle. People look over.");
}

// The wall probe answers a frame or so after it's asked.
static void probe() {
    if (ray) {
        int hit = 0; Vec3 where{}, normal{}; int what = 0;
        const int state = g::GET_SHAPE_TEST_RESULT(ray, &hit, &where, &normal, &what);
        if (state == 1) return;
        ray = 0; canLean = state == 2 && hit;
        return;
    }
    const Vec3 a = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 0, 0, -0.15f), b = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me(), 0, 0.8f, -0.15f);
    wallHeading = g::GET_ENTITY_HEADING(me());
    ray = g::START_SHAPE_TEST_LOS_PROBE(a.x, a.y, a.z, b.x, b.y, b.z, 1 | 16, me(), 7);
}
static void around() {
    bench = body = 0;
    if (!prompts) return;
    const Vec3 mine = myPlace();
    for (const char *model : {"prop_bench_01a", "prop_bench_05", "prop_bench_09"})
        if ((bench = g::GET_CLOSEST_OBJECT_OF_TYPE(mine.x, mine.y, mine.z, 1.8f, joaat(model), false, false, false)) != 0) break;
    for (const int p : closestPeds(2)) if (!isMine(p) && g::IS_PED_DEAD_OR_DYING(p, true) && distanceTo(p) < 1.8f) body = p;
}

static void walk() {
    const int health = g::GET_ENTITY_HEALTH(me());
    const char *want = nullptr;
    rate = 1;
    if (health < 150) { want = "move_m@injured"; rate = health < 100 ? 0.75f : 0.75f + (health - 100) * 0.005f; }     // eases as you heal
    else if (g::GET_RAIN_LEVEL() > 0.3f) want = "move_m@hurry@a";
    else if (g::IS_PED_ARMED(me(), 4)) want = "move_m@brave";
    if (want == style) return;
    if (!want) return unstyle();
    if (!g::HAS_CLIP_SET_LOADED(want)) return g::REQUEST_CLIP_SET(want);
    g::SET_PED_MOVEMENT_CLIPSET(me(), want, 0.5f); style = want;
}

static void tick() {
    static Press crouch;
    const auto t = playMs();
    // Keeps step with the crouch in six.cpp, which owns the walk while you're down.
    if (crouch.hit(held(36) && crouchOn && !menuOpen())) { low = !low; if (low) { style = nullptr; rate = 1; } }
    if (act == IDLE && posed) act = NONE;          // someone else has the body now, leave their tasks alone
    if (act != NONE) {
        const bool moved = std::abs(g::GET_DISABLED_CONTROL_NORMAL(0, 30)) > 0.3f || std::abs(g::GET_DISABLED_CONTROL_NORMAL(0, 31)) > 0.3f || held(22) || held(24) || held(25);
        if (!free_() || (moved && t > actAt + 500)) return end();
        if (act != IDLE && ask(Key::G, act == SIT || act == KNEEL ? "Stand up" : "Stop")) return end();
        if (act == KNEEL && t > actAt + 5000) { end(); toast("No pulse. Best not be seen here."); }
        if (act != IDLE) return;
    }
    if (rate < 1) g::SET_PED_MOVE_RATE_OVERRIDE(me(), rate);
    if (t >= look) {
        look = t + 250;
        if (!free_()) { if (myCar()) unstyle(); low = false; canLean = false; bench = body = 0; stillSince = 0; return; }
        const float speed = g::GET_ENTITY_SPEED(me());
        if (drunk) { style = nullptr; rate = 1; } else if (styles && !low) walk(); else if (!low) unstyle();
        if (speed > 0.2f) stillSince = 0; else if (!stillSince) stillSince = t;
        const bool sprint = g::IS_PED_SPRINTING(me());
        if (sprint) sprinted += 250; else if (speed > 0.5f) sprinted = sprinted > 250 ? sprinted - 250 : 0;
        if (sprinted >= 8000) winded = true;
        if (winded && speed < 0.5f && breath && !posed) { if (play(me(), "re@construction", "out_of_breath", 49, 4000)) { winded = false; sprinted = 0; } }
        if (stumbles && sprint && t >= stumbleAt)
            for (const int p : closestPeds(2))
                if (alive(p) && !isMine(p) && distanceTo(p) < 1.1f) { g::SET_PED_TO_RAGDOLL(me(), 600, 900, 2, false, false, false); stumbleAt = t + 5000; break; }
        if (stillSince && !posed && !low) {
            around();
            if (lean && !g::IS_PED_ARMED(me(), 7)) probe(); else canLean = false;
            if (idles && act == NONE && t > stillSince + 20000 && !handsBusy() && !menuOpen() && !activityOn() && !g::IS_PED_USING_ANY_SCENARIO(me()) && g::IS_PLAYER_CONTROL_ON(g::PLAYER_ID())) { act = IDLE; actAt = t; scenario("WORLD_HUMAN_STAND_IMPATIENT"); }
        } else { canLean = false; bench = body = 0; }
    }
    if (posed || low || !stillSince || activityOn()) return;
    if (body && g::DOES_ENTITY_EXIST(body)) { if (ask(Key::E, "Check the body") && start(KNEEL)) scenario("CODE_HUMAN_MEDIC_KNEEL"); }
    else if (bench) { if (ask(Key::E, "Sit")) sit(); }
    else if (canLean && lean && ask(Key::E, "Lean") && start(LEAN)) { g::SET_ENTITY_HEADING(me(), wallHeading + 180); scenario("WORLD_HUMAN_LEANING"); }
}

Page &page() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Body moves";
        remember("ModMovesLean", &lean, true); remember("ModMovesPrompts", &prompts, true); remember("ModMovesStyles", &styles, true);
        remember("ModMovesBreath", &breath, true); remember("ModMovesIdle", &idles, true); remember("ModMovesStumble", &stumbles);
        p.items = {
            action("Sit down", "On a bench if one is close. G to stand.", sit),
            action("Hands up", "Move or press G to lower them.", handsUp),
            action("Whistle", "People look and dogs come over.", whistle),
            action("Wave", "A friendly hello.", wave),
            action("Fold arms", "Stand with your arms crossed.", fold),
            action("Cop stance", "Stand like you're on duty.", stance),
            toggle("Lean on walls", "Walk up to a wall with empty hands.", &lean),
            toggle("Benches and bodies", "Choices to sit or check a body.", &prompts),
            toggle("Walk by mood", "Limp when hurt, hurry in rain.", &styles),
            toggle("Out of breath", "Catch your breath after a long run.", &breath),
            toggle("Idle habits", "Fidget after 20 seconds standing still.", &idles),
            toggle("Stumbles", "Running into people trips you up.", &stumbles),
        };
    }
    return p;
}
}
const Mod movesMod = {"Body moves", "Lean, sit, whistle, hands up, limp when hurt.", In::Six, page, tick, stop};
