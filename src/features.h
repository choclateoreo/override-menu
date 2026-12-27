#pragma once
#include "hook.h"
#include "menu.h"
constexpr const char *VERSION = "2.4.1";       // the same as in switch/Switch.cs
double exactMs();                              // for timing the menu itself
void checkForUpdate();                         // gets a newer version ready while you play
std::string updateReady();                     // its number, or empty
Page &mainPage();
Page &playerPage(); Page &carPage(); Page &gunPage(); Page &teleportPage(); Page &worldPage();
Page &peoplePage(); Page &buildPage(); Page &sixPage(); Page &movesPage(); Page &becomePage();
void bodyItems(Page &player); void garageItems(Page &cars); void crashItems(Page &cars); void lifeItems(Page &people); void fireItems(Page &world);   // add their rows to those pages
void playerTick(); void carTick(); void gunTick(); void worldTick(); void chaosTick(); void peopleTick(); void bodyTick(); void garageTick(); void crashTick(); void lifeTick(); void sixTick(); void firesTick();

void chaosToggle(); void chaosStop();
int chaosLeft();                               // seconds left, 0 when off
extern int chaosLength;
bool chaosProtects();                          // also for a few seconds after, so you can land

void remember(const char *key, bool *on, bool keep = false);   // saved to Override.ini; keep: "Turn everything off" leaves it alone
void rememberNumber(const char *key, int *value, int below);
void settingsSave();
void session(bool *on);                        // not saved, but "Turn everything off" clears it
void whenOff(std::function<void()> undo);      // runs on "Turn everything off"
void runWhenOff();

// Cheats saved to a key (keys.cpp).
void eachRow(const std::function<bool(Page &, const Item &)> &hit);      // every row of every page, until hit says true
Page &keysPage();
void keysLoad(); void keysTick(bool quiet);    // quiet: only keep track, don't run anything
int keyPicked();                               // a key that went down just now, -1 for one the game or the menu needs, 0 for none
void keySave(int vk, const Page &page, const Item &row); bool keyClear(const Page &page, const Item &row);
std::string keyOf(const Page &page, const Item &row);         // "F7", or empty

// A build can plug in one more page of its own.
struct Extra { const char *label, *hint; Page &(*page)(); void (*tick)(); };
extern const Extra *extra;
void cheatsOff();                              // everything back to normal

void sixCalm();                                // GTA 6 mode: the police drop it
int cashNow(); bool pay(int change);           // the character's money; false when they have no wallet
float apart(Vec3 a, Vec3 b); bool watching(Vec3 mine, Vec3 theirs);     // are you looking right at them?
void say(int ped, const char *line, const char *backup = nullptr, const char *how = "SPEECH_PARAMS_FORCE");   // backup: when their voice lacks the line
void gesture(int ped, const char *name);
int me();                                      // the player's ped
int myCar();                                   // 0 when on foot
bool carIsProtected(); void dropProtection();   // Unbreakable car
bool carIsFlying();                            // Flying car is on and moving it
void straighten(int car);                      // undoes bent steering and a dead engine
bool peopleAreReal(); bool peopleAreFighting();
void driverCrashed(int car);                   // Realistic people: you just hit this one
bool isMine(int ped);                          // player or bodyguard
bool loadModel(unsigned hash);                 // waits up to 5 seconds
int dice(int below);                           // 0 .. below-1
std::vector<int> closestPeds(float radius); std::vector<int> closestCars(float radius);   // the nearest few, cheap
std::vector<int> nearbyPeds(float radius);   // people who aren't the player or bodyguards or part of a mission
std::vector<int> nearbyCars(float radius);     // not the player's car, not part of a mission
float distanceTo(int entity);
void setWeather(const char *name);             // nullptr: back to normal
void applyGravity(); void applySlowMotion();
extern bool phoneOpen;                         // GTA 6 mode's phone has E and G to itself
extern bool drunk;                             // the drunk walk wins over the other walks
extern bool crouchOn; extern int blinking;     // GTA 6 mode: Crouch is on, and the blinkers set on the wheel
extern unsigned long long calmedAt;            // when sixCalm() last took your stars, so nobody goes looking for you
bool policeSearching();                        // GTA 6 mode: they have stars on you but nobody has seen you yet
bool crouching();
std::vector<int> bodiesNear(float radius);      // dead people, which the other lists leave out
void setFilter();                              // puts the World page's screen filter back after borrowing the screen
extern bool modTime;                           // a mod holds the game speed right now, so Slow motion leaves it alone
extern bool posed;                             // the camera or an exercise needs the G key: locked cars and talking wait
extern bool chaosMoon, chaosSlow, slowAim;     // CHAOS and the guns borrow these from the World page

struct Who { const char *name, *model; bool pet; };
extern const Who WHO[40];                      // people and animals to spawn or turn into
int spawnPerson(const char *model, float side, float ahead);
void brawl(int ms);                            // people nearby fight each other for a while
int spawnCar(unsigned model, const std::string &name, bool online);   // 0 when it can't
std::string carName(unsigned model);
Vec3 lookDirection();                          // where the camera points
bool holding(int control);                     // a game button, unless letters are going into the menu
void fireRocket(const Vec3 &from, const Vec3 &to);
void meteor();
std::vector<unsigned> gunsOwned(); void gunsGive(const std::vector<unsigned> &guns);
