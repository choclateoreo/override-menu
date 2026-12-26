#pragma once
// The bigger extras. Each one is a file of its own, src/mod_<name>.cpp, and mods.cpp runs them all.
#include "features.h"
#include "six.h"
enum class In { Six, Fun, Player, Cars, Guns, World, Main };   // which page links to it. Six: also only runs while GTA 6 mode is on
struct Mod {
    const char *label, *hint;                  // its row on that page
    In where;
    Page &(*page)();                           // fills itself once, and calls remember()/session() for its settings
    void (*tick)();                            // every frame, never during a mission, a cutscene or CHAOS, or while you're dead. Must cost nothing when idle.
    void (*stop)();                            // end what's running and delete what it made. Also called when one of those starts. Must be fine to call twice.
};
extern const Mod jobsMod, racesMod, heistsMod, copsMod, empireMod, gamesMod, powersMod, stuntsMod, gadgetsMod, stormsMod, cameraMod, socialMod, wildlifeMod, streetlifeMod, partnerMod, dailyMod, movesMod, hudMod, chatterMod, policeMod, beachMod, phoneMod, drivingMod, nightMod, servicesMod, burgleMod, looksMod, aliveMod, storyMod, lootMod;
void modsLoad(); void modsTick();
void modLinks(Page &page, In where);           // adds the rows for that page
bool sixIsOn();
bool oneLongGun();                             // the wheel is on, so one long gun is on your back and the rest wait in your trunk
extern bool wearingBag;                        // the loot bag is on your back
void sixGroups(Page &page);                    // the GTA 6 mode page: its pages in four groups
std::string howFar(float meters);              // "250 feet", "1.3 miles"
float pace();                                  // "How much happens": 2 calm, 1 normal, 0.5 busy. Multiply the wait between things that happen by themselves
bool mayHappen(int seconds);                   // ask right before something starts by itself (a scene, a call, a visitor, a chase). True at most once per that many seconds
                                               // (times pace); from 60 up all pages share one wait of 90 s. Never during an activity, a chase, a talk or a pose

// Only one big thing at a time (a job, a race, a heist, a minigame). Starting one stops the other. False, with a toast, during a mission.
bool activityStart(const char *name, void (*stop)());
void activityEnd();                            // forget it, doesn't call stop
bool activityOn();                             // any of them

// On screen, call every frame while it should show.
void hudLine(const std::string &text, Tint colour = WHITE);          // stacked at the right, under the ammo. Under 60 letters
void hudBar(const char *label, float full, Tint colour = PINK);      // same stack, 0..1
void bigText(const std::string &title, const std::string &under = "", int ms = 3500);      // call once: big words in the middle for a while
enum class Key { E, R, T, G };                 // on a controller: A, X, right stick click, B
bool ask(Key key, const char *label);          // shows "E  label" at the bottom right and blocks that button in the game. True once per press.
                                               // Shows nothing while the menu, the wheel or a talk is open. Only call it when it makes sense right now.
bool canAsk();
bool needSix();                                // for rows of a GTA 6 page that start something: false, with a toast, while GTA 6 mode is off
unsigned long long playMs();                   // like nowMs(), but stands still in the pause menu. For every timer the player can lose or win by
std::string clockOf(int seconds);              // "2:05"
bool loadAnim(const char *dict);               // waits up to 2 seconds, frames keep running. play() alone does nothing the first time
// Everything a mod creates goes through one of these, so nothing is left behind.
struct Stuff {
    std::vector<int> things, blips;
    int ped(const char *model, Vec3 at, float heading = 0, int type = 26);       // 0 when it can't. May take a moment (frames keep running), so check your state after
    int car(const char *model, Vec3 at, float heading = 0);
    int prop(const char *model, Vec3 at, bool frozen = true);
    int prop(unsigned model, Vec3 at, bool frozen = true);
    int blip(Vec3 at, int sprite, int colour, const char *name, bool route = false);
    int blipOn(int entity, int sprite, int colour, const char *name);
    void drop(int entity);                     // delete this one now
    void letGo(int entity);                    // it becomes an ordinary part of the world
    void unblip(int blip);
    void clear();                              // delete everything. The car you're sitting in is let go instead
};
bool alive(int ped);                           // exists and isn't dead
bool roadNear(Vec3 at, Vec3 *out, float *heading);        // the nearest road
Vec3 spotAway(float nearest, float farthest);             // a random road spot that far from the player, for blips and spawns
Vec3 myPlace();                                // the player's coordinates
std::string money(int amount);                 // "$1,250"
