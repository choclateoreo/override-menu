// Fires you can see from far away. The game stops drawing its flames at a distance, so past that point we draw our own.
#include "features.h"
#include "natives.h"
#include <algorithm>
#include <cmath>

static bool farFires = true;
struct Blaze { Vec3 at; unsigned long long seen; float glow; };      // seen: when the game last said it burns there. glow: 0 to 1
static std::vector<Blaze> blazes;
static constexpr float NEAR_ = 60, FULL = 110;                       // our flames fade in between these, while the game's own go out
static constexpr size_t MOST = 8;

static float gap(Vec3 a, Vec3 b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }

// The game only tells us the fire closest to a point, so we ask around you, one point at a time.
static void look(Vec3 mine, unsigned long long now) {
    static int turn = 0, check = 0;
    turn = (turn + 1) % 17;
    const float a = turn * 0.7854f, out = turn == 0 ? 0.0f : turn <= 8 ? 60.0f : 180.0f;
    Vec3 at;
    if (g::GET_CLOSEST_FIRE_POS(&at, mine.x + std::sin(a) * out, mine.y + std::cos(a) * out, mine.z)) {
        const auto same = std::find_if(blazes.begin(), blazes.end(), [&](const Blaze &b) { return gap(b.at, at) < 5; });
        if (same != blazes.end()) same->seen = now;
        else if (blazes.size() < MOST) blazes.push_back({at, now, 0});
    }
    if (blazes.empty()) return;
    Blaze &b = blazes[++check % blazes.size()];
    if (g::GET_NUMBER_OF_FIRES_IN_RANGE(b.at.x, b.at.y, b.at.z, 5) > 0) b.seen = now;
}
static void flame(const Blaze &b, float show, unsigned long long now) {
    static constexpr struct { float side, wide, tall; int r, g, b, a; } TONGUES[] = {
        {0, 2.6f, 4.2f, 255, 70, 10, 110}, {-0.8f, 1.6f, 3.0f, 255, 110, 20, 120}, {0.8f, 1.5f, 3.3f, 255, 120, 20, 120}, {0, 1.3f, 2.3f, 255, 210, 90, 190}};
    const float t = now % 600000 / 1000.0f, own = b.at.x + b.at.y;   // own: two fires never flicker together
    int i = 0;
    for (const auto &f : TONGUES) {
        const float wave = std::sin(t * 9 + own + i * 2.1f) * 0.18f + std::sin(t * 17 + own * 2 + i) * 0.1f, tall = f.tall * (1 + wave);
        g::DRAW_MARKER(0, b.at.x + f.side, b.at.y + f.side * 0.6f, b.at.z + tall / 2, 0, 0, 0, 180 + wave * 25, wave * 25, 0, f.wide, f.wide, tall, f.r, f.g, f.b,
                       static_cast<int>(f.a * show), false, false, 2, false, nullptr, nullptr, false);      // a cone, turned to point up
        ++i;
    }
    g::DRAW_LIGHT_WITH_RANGE(b.at.x, b.at.y, b.at.z + 2, 255, 120, 30, 18, (2.5f + std::sin(t * 13 + own)) * show);
}
void firesTick() {
    if (!farFires) return blazes.clear();
    if (g::IS_PAUSE_MENU_ACTIVE()) return;
    static unsigned long long next = 0, last = 0;
    const auto now = nowMs();
    const float dt = std::min(0.1f, (now - last) / 1000.0f);
    last = now;
    const bool looking = now >= next;
    if (!looking && blazes.empty()) return;
    const Vec3 mine = g::GET_ENTITY_COORDS(me(), false);
    if (looking) { next = now + 100; look(mine, now); }
    if (blazes.empty()) return;
    // Far from you the game throws burning things away early, so those burn on for a minute.
    const auto burning = [&](const Blaze &b) { return now - b.seen < 2000 || (now - b.seen < 60000 && gap(b.at, mine) > 200); };
    const Vec3 eye = g::GET_FINAL_RENDERED_CAM_COORD();
    const float zoom = g::GET_FINAL_RENDERED_CAM_FOV() / 50;                     // through a scope the game draws its own again
    for (Blaze &b : blazes) {
        b.glow = std::clamp(b.glow + (burning(b) ? dt : -dt), 0.0f, 1.0f);
        const float show = b.glow * std::clamp((gap(b.at, eye) * zoom - NEAR_) / (FULL - NEAR_), 0.0f, 1.0f);
        if (show > 0) flame(b, show, now);
    }
    std::erase_if(blazes, [&](const Blaze &b) { return b.glow <= 0 && !burning(b); });
}
void fireItems(Page &world) {
    remember("FarFires", &farFires, true);
    world.items.push_back(toggle("See fires from far away", "Flames don't vanish when you walk away.", &farFires));
}
