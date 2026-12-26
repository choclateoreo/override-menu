// Ramps, loops and props to drop in front of you.
#include "features.h"
#include "natives.h"

static const struct Thing { const char *name, *model; bool loose; } THINGS[] = {
    {"Small ramp", "prop_mp_ramp_01", false}, {"Medium ramp", "prop_mp_ramp_02", false}, {"Big ramp", "prop_mp_ramp_03", false},
    {"Stunt jump", "stt_prop_ramp_jump_m", false}, {"Huge stunt jump", "stt_prop_ramp_jump_xxl", false}, {"Loop", "stt_prop_ramp_adj_loop", false}, {"Flip ramp", "stt_prop_ramp_adj_flip_m", false},
    {"Spiral", "stt_prop_ramp_spiral_l", false}, {"Speed pad", "stt_prop_track_speedup", false}, {"Giant bowling ball", "stt_prop_stunt_bowling_ball", true}, {"Giant bowling pin", "stt_prop_stunt_bowling_pin", true},
    {"Giant soccer ball", "stt_prop_stunt_soccer_ball", true}, {"Explosive barrel", "prop_barrel_exp_01a", true}, {"Shipping container", "prop_container_01a", false}, {"Dumpster", "prop_dumpster_01a", true},
    {"Traffic cone", "prop_roadcone01a", true}, {"Barrier", "prop_barrier_work05", true}, {"UFO", "p_spinning_anus_s", false}, {"Christmas tree", "prop_xmas_tree_int", true}, {"Toilet", "prop_toilet_01", true},
};
static std::vector<int> built;
static int away = 1;

static void removeLast() { if (built.empty()) return toast("Nothing to remove."); int last = built.back(); built.pop_back(); if (g::DOES_ENTITY_EXIST(last)) g::DELETE_ENTITY(&last); }
static void removeAll() { for (int o : built) if (g::DOES_ENTITY_EXIST(o)) g::DELETE_ENTITY(&o); built.clear(); }
static void place(const Thing &t) {
    if (built.size() >= 60) return toast("That's 60. Remove some first.");
    const unsigned model = joaat(t.model);
    if (!loadModel(model)) return toast(std::string(t.name) + " isn't in your game.");
    static const float FAR_[] = {5, 12, 30, 60};
    const int from = myCar() ? myCar() : me();
    const Vec3 at = g::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(from, 0, FAR_[away], 0);
    const int o = g::CREATE_OBJECT(model, at.x, at.y, at.z, false, false, t.loose);
    g::SET_MODEL_AS_NO_LONGER_NEEDED(model);
    if (!o) return toast("Couldn't put that here.");
    g::SET_ENTITY_HEADING(o, g::GET_ENTITY_HEADING(from));
    g::PLACE_OBJECT_ON_GROUND_PROPERLY(o);
    if (t.loose) g::ACTIVATE_PHYSICS(o); else g::FREEZE_ENTITY_POSITION(o, true);
    built.push_back(o);
}
Page &buildPage() {
    static Page p;
    if (p.items.empty()) {
        p.title = "Build";
        whenOff(removeAll);
        p.items = {
            choice("How far away", "Farther is better when you're driving fast.", &away, {"Close", "Normal", "Far", "Very far"}, [] {}),
            action("Remove the last one", "Undo.", removeLast), action("Remove everything I built", "Cleans it all up.", removeAll),
        };
        for (const Thing &t : THINGS) p.items.push_back(action(t.name, "Lands in front of you, facing the way you face.", [&t] { place(t); }));
    }
    return p;
}
