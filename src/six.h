#pragma once
// Shared by the parts of GTA 6 mode.
#include <initializer_list>
struct Tint { int r, g, b; };
constexpr Tint PINK{255, 92, 158}, WHITE{240, 240, 245}, GREY{120, 124, 134}, DARK{16, 14, 24};
struct Press { bool down = false; bool hit(bool now) { const bool first = now && !down; down = now; return first; } };
bool onPad();
bool held(int control);
void block(std::initializer_list<int> controls);
// Round things, from the only shape the game gives us that surely works. All sizes are screen heights; a circle is w = h = 2 * r.
void smooth(float x, float y, float w, float h, float r, Tint c, int a = 255);
void taper(float x, float y, float w, float h, float to, Tint c, int a = 255);     // straight sides, w wide at the top and `to` at the bottom
float squash();                                // one height, as a width
bool play(int ped, const char *dict, const char *name, int flag, int ms = -1);
void click(const char *name);
void optionRow(float y, const char *key, const char *label);      // bottom right, one choice
void crime(int stars, bool alarm, bool found = false);       // an alarm tells the police by itself, anything else needs a witness. found: an officer is looking at you
bool handsBusy();                              // the wheel is open, or you're holding someone

// Turn to the sweet spot and hold it there. For locks, keys and safes.
struct Dial {
    float aim = 0, sweet = 0, fill = 0;
    void start();
    bool turn(float dt, float slack, float seconds, float x, float y);     // draws it, true when done
};
void breakInTick(float dt); void breakInStop(); bool atLockedCar();
void storeTick(float dt); void storeStop(); bool inStore();
