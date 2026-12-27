// A pretend GTA: runs the real menu code, presses every button, and records what gets drawn.
// Usage: test.exe crawl | chaos | slow | switch | real | fight | tricks | six | screens <folder>
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>
#include "../src/mods.h"
#include "../src/natives.h"
void scriptMain();

static unsigned long long clockMs = 1000, hash_, answer[8], args[32];
static int argc_, nextEntity = 1000, frames, calls, fails, inCar, stars, gravity; static std::map<unsigned, int> modelPolls;
static int zoomedOn; static float mySpeed, timeScale = 1, carSpeed = 10, lod; static int tcIndex = -1, tcSets, frameMs = 16; static bool clouds;
static std::set<int> blocked, blockedNow;
static std::map<int, unsigned> team; static std::map<int, int> fights; static unsigned playerModel = joaat("player_zero"), firstModel = playerModel;
static bool dead, padControls[400], shooting, noList, frozen, solid = true; static float camYaw, myX = 10, myY = 20, myZ = 30; static int aimed, explosions, rocketsFired;
static bool keys[256], padMode, padKeys[400], modelsNeverLoad, missionOn, invincible, haveMarker = true;
static std::set<int> entities, blipsMade;
static std::set<unsigned long long> seen;
static std::map<std::string, std::string> ini;
static std::string textNow, lastToast; static bool isToast;
static std::vector<std::string> drawn, lastDrawn;
static struct { int font, r, g, b, a, align; float scale, wrap; } style;
static Vec3 carVel; static bool hitNow, corpse; static float carShift, engine_ = 1000; static std::vector<Vec3> dentsAt; static int dentsFrame, dentFrame, thrown, doorsOff, glass, talk, lastSaid; static std::map<std::string, int> acts, said;
static std::set<std::string> voices; static std::map<int, unsigned long long> talkUntil; static int heard, silent, fightsWithMe;
static int stareLines() { int n = 0; for (const auto &[w, c] : said) if (w != "CHAT_STATE" && w != "GENERIC_HI") n += c; return n; }
static std::set<unsigned> owned; static unsigned inHand = joaat("weapon_unarmed"); static float stickX, stickY; static int cop, outfit, attached, cash_ = 5000, blur; static bool canSee = true, helmet, atPump, noPictures, parked; static int clerk_, carClass, alarms, lockState, engineOn = 1; static std::set<int> taken; static std::string clipset;
static void *mainFiber, *scriptFiber;
static int global_;

unsigned long long nowMs() { return clockMs; }
bool keyDown(int vk) { return keys[vk]; }
static int looks; static std::string newer;
void checkForUpdate() { ++looks; }
std::string updateReady() { return newer; }
double exactMs() { return static_cast<double>(clockMs); }
static std::string quietBut = "-";              // a page's own test: every other page's settings are off, or they'd step into it. "mash" and "budget" run them all together
std::string settingRead(const char *k) {
    if (quietBut != "-" && !strncmp(k, "Mod", 3) && !ini.count(k) && (quietBut.empty() || _strnicmp(k + 3, quietBut.c_str(), quietBut.size()))) return "0";
    return ini[k];
}
void settingWrite(const char *k, const std::string &v) { ini[k] = v; }
bool allowOnlineCars() { global_ = 1; return true; }
void scriptRegister(HINSTANCE__ *, void (*)()) {}
void scriptUnregister(HINSTANCE__ *) {}
unsigned long long *getGlobalPtr(int) { return nullptr; }
void scriptWait(unsigned long ms) { clockMs += ms ? ms : frameMs; ++frames; blocked.swap(blockedNow); blockedNow.clear(); lastDrawn.swap(drawn); drawn.clear(); SwitchToFiber(mainFiber); }
int worldGetAllPeds(int *o, int n) { int c = 0; if (noList) return 0; o[c++] = 1; for (int e = 100; e < 130 && c < n; ++e) o[c++] = e; return c; }
int worldGetAllVehicles(int *o, int n) { int c = 0; for (int e = 200; e < 230 && c < n; ++e) o[c++] = e; return c; }

void nativeInit(unsigned long long h) { hash_ = h; argc_ = 0; }
void nativePush64(unsigned long long v) { args[argc_++] = v; }
static float f(int i) { float v; memcpy(&v, &args[i], 4); return v; }
static const char *s(int i) { return reinterpret_cast<const char *>(args[i]); }
template <class T> static void ret(T v) { memcpy(answer, &v, sizeof v); }
static bool exists(int e) { return e == 1 || (e >= 100 && e < 130) || (e >= 200 && e < 230) || entities.count(e); }
static bool wide(const char *t) { return strlen(t) > 60; }
static void need(int e, const char *what) { if (!exists(e)) { ++fails; printf("FAIL %s used a deleted or missing thing (%d)\n", what, e); } }

static std::map<unsigned long long, std::function<void()>> fakes;      // a test's own answers: fakes[id::X] = [] { ret(1); }
unsigned long long *nativeCall() {
    ++calls; seen.insert(hash_); memset(answer, 0, sizeof answer);
    const int a0 = static_cast<int>(args[0]);
    char line[512];
    if (const auto own = fakes.find(hash_); own != fakes.end()) { own->second(); return answer; }
    switch (hash_) {
    case id::DISABLE_CONTROL_ACTION: if (a0 == 0) blockedNow.insert(static_cast<int>(args[1])); break;
    case id::DISABLE_ALL_CONTROL_ACTIONS: for (int c = 0; c < 360; ++c) blockedNow.insert(c); break;
    case id::PLAYER_PED_ID: ret(1); break;
    case id::IS_USING_KEYBOARD_AND_MOUSE: ret(padMode ? 0 : 1); break;
    case id::IS_DISABLED_CONTROL_PRESSED: ret(padKeys[args[1]] || (a0 == 0 && padControls[args[1]]) ? 1 : 0); break;
    case id::GET_ASPECT_RATIO: ret(1.7778f); break;
    case id::GET_FRAME_TIME: ret(0.016f); break;
    case id::GET_RANDOM_INT_IN_RANGE: { const int lo = a0, hi = static_cast<int>(args[1]); if (hi <= lo) { ++fails; puts("FAIL empty dice"); ret(lo); } else ret(lo + rand() % (hi - lo)); break; }
    case id::DOES_ENTITY_EXIST: ret(exists(a0) ? 1 : 0); break;
    case id::IS_MODEL_IN_CDIMAGE: case id::IS_MODEL_A_VEHICLE: case id::IS_WEAPON_VALID: case id::IS_PED_HUMAN: case id::IS_PLAYER_PLAYING: ret(1); break;
    case id::HAS_MODEL_LOADED: ret(modelsNeverLoad ? 0 : ++modelPolls[static_cast<unsigned>(args[0])] >= 3); break;      // ready on the third look, until it is let go
    case id::SET_MODEL_AS_NO_LONGER_NEEDED: modelPolls.erase(static_cast<unsigned>(args[0])); break;
    case id::ADD_BLIP_FOR_COORD: case id::ADD_BLIP_FOR_ENTITY: blipsMade.insert(++nextEntity); ret(nextEntity); break;
    case id::DOES_BLIP_EXIST: ret(blipsMade.count(a0) ? 1 : 0); break;
    case id::REMOVE_BLIP: { int *b = reinterpret_cast<int *>(args[0]); if (!blipsMade.erase(*b)) { ++fails; puts("FAIL removed a blip we didn't make"); } *b = 0; break; }
    case id::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING: *reinterpret_cast<Vec3 *>(args[3]) = vec(f(0), f(1), 30); *reinterpret_cast<float *>(args[4]) = 90; ret(1); break;
    case id::CREATE_VEHICLE: case id::CREATE_PED: case id::CREATE_OBJECT: case id::CREATE_RANDOM_PED: entities.insert(++nextEntity); ret(nextEntity); break;
    case id::DELETE_ENTITY: { int *e = reinterpret_cast<int *>(args[0]); need(*e, "delete"); if (*e < 1000) { ++fails; puts("FAIL deleted something we didn't make"); } entities.erase(*e); taken.erase(*e); if (inCar == *e) inCar = 0; *e = 0; break; }
    case id::SET_ENTITY_AS_NO_LONGER_NEEDED: case id::SET_PED_AS_NO_LONGER_NEEDED: { int *e = reinterpret_cast<int *>(args[0]); entities.erase(*e); taken.erase(*e); *e = 0; break; }
    case id::SET_PED_INTO_VEHICLE: need(static_cast<int>(args[1]), "sit"); if (a0 == 1) inCar = static_cast<int>(args[1]); break;
    case id::IS_PED_IN_ANY_VEHICLE: ret(a0 == 1 && inCar ? 1 : 0); break;
    case id::GET_VEHICLE_PED_IS_IN: ret(inCar); break;
    case id::GET_AMMO_IN_CLIP: *reinterpret_cast<int *>(args[2]) = 20; ret(1); break;
    case id::GET_ENTITY_HEALTH: ret(180); break;
    case id::GET_PLAYER_SPRINT_TIME_REMAINING: ret(12.0f); break;
    case id::GET_PED_ARMOUR: ret(60); break;
    case id::GET_ENTITY_COORDS: if (clerk_ && a0 == clerk_) { ret(vec(24.1f, -1345.6f, 29.5f)); break; } if (atPump && a0 == inCar) { ret(vec(49.4f, 2778.8f, 58)); break; } ret(a0 == 1 ? vec(myX, myY, myZ) : vec(10.0f + a0 % 7 + (a0 == inCar ? carShift : 0), 20, 30)); break;
    case id::SET_ENTITY_COORDS: if (a0 != 1) break; [[fallthrough]]; case id::SET_ENTITY_COORDS_NO_OFFSET: need(a0, "move"); myX = f(1); myY = f(2); myZ = f(3); break;
    case id::FREEZE_ENTITY_POSITION: need(a0, "freeze"); if (a0 == 1) frozen = args[1]; break;
    case id::SET_ENTITY_COLLISION: if (a0 == 1) solid = args[1]; break;
    case id::GET_GAMEPLAY_CAM_ROT: ret(vec(0, 0, camYaw)); break;
    case id::IS_PLAYER_FREE_AIMING: ret(aimed ? 1 : 0); break;
    case id::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT: *reinterpret_cast<int *>(args[1]) = aimed; ret(aimed ? 1 : 0); break;
    case id::GET_PED_LAST_WEAPON_IMPACT_COORD: *reinterpret_cast<Vec3 *>(args[1]) = vec(500, 600, 40); ret(1); break;
    case id::IS_PED_SHOOTING: ret(shooting ? 1 : 0); break;
    case id::ADD_EXPLOSION: ++explosions; break;
    case id::HAS_WEAPON_ASSET_LOADED: case id::HAS_CLIP_SET_LOADED: case id::IS_VEHICLE_SEAT_FREE: ret(modelsNeverLoad ? 0 : 1); break;
    case id::SHOOT_SINGLE_BULLET_BETWEEN_COORDS: ++rocketsFired; break;
    case id::GET_PED_NEARBY_PEDS: { auto *o = reinterpret_cast<unsigned long long *>(args[1]); for (int i = 0; i < 12; ++i) o[i + 1] = 100 + i; ret(12); break; }
    case id::SET_PLAYER_MODEL: playerModel = static_cast<unsigned>(args[1]); break;
    case id::IS_PLAYER_DEAD: ret(dead ? 1 : 0); break;
    // Like the real game: people on the same team ignore an order to fight, and one fight ends after a while.
    case id::GET_PED_RELATIONSHIP_GROUP_HASH: ret(a0 == 1 ? joaat("PLAYER") : team.count(a0) ? team[a0] : joaat("CIVMALE")); break;
    case id::SET_PED_RELATIONSHIP_GROUP_HASH: need(a0, "team"); team[a0] = static_cast<unsigned>(args[1]); break;
    case id::TASK_COMBAT_PED: { need(a0, "fight"); const int t = static_cast<int>(args[1]); need(t, "fight target"); fightsWithMe += t == 1; const auto of = [](int e) { return e == 1 ? joaat("PLAYER") : team.count(e) ? team[e] : joaat("CIVMALE"); }; if (of(a0) != of(t)) fights[a0] = t; break; }
    case id::IS_PED_IN_COMBAT: ret(fights.count(a0) ? 1 : 0); break;
    case id::CLEAR_PED_TASKS: fights.erase(a0); break;
    case id::GET_ENTITY_VELOCITY: need(a0, "velocity"); ret(carVel); break;
    case id::HAS_ENTITY_COLLIDED_WITH_ANYTHING: ret(hitNow ? 1 : 0); break;
    case id::GET_MODEL_DIMENSIONS: *reinterpret_cast<Vec3 *>(args[1]) = vec(-1, -2.3f, -0.7f); *reinterpret_cast<Vec3 *>(args[2]) = vec(1, 2.3f, 0.7f); break;
    case id::IS_THIS_MODEL_A_CAR: ret(1); break;
    case id::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS: ret(vec(f(1) - (10 + a0 % 7 + (a0 == inCar ? carShift : 0)), f(2) - 20, f(3) - 30)); break;
    case id::SET_VEHICLE_DAMAGE: need(a0, "dent"); if (dentFrame == frames) ++dentsFrame; dentFrame = frames; if (a0 == inCar) dentsAt.push_back(vec(f(1), f(2), f(3))); if (f(4) > 700 || f(5) > 900) { ++fails; puts("FAIL dent too big"); } break;
    case id::SET_VEHICLE_DOOR_BROKEN: need(a0, "door"); ++doorsOff; break;
    case id::SMASH_VEHICLE_WINDOW: need(a0, "window"); ++glass; break;
    case id::GET_VEHICLE_ENGINE_HEALTH: ret(engine_); break;
    case id::SET_VEHICLE_ENGINE_HEALTH: engine_ = f(1); break;
    case id::CLEAR_PED_TASKS_IMMEDIATELY: if (a0 == 1) ++thrown; break;
    case id::IS_PED_DEAD_OR_DYING: ret(corpse && a0 == 105 ? 1 : 0); break;
    case id::IS_PLAYER_FREE_AIMING_AT_ENTITY: ret(aimed == static_cast<int>(args[1]) ? 1 : 0); break;
    case id::IS_PED_ARMED: ret(args[1] == 4 ? inHand != joaat("weapon_unarmed") : 1); break;
    case id::IS_MODEL_VALID: ret(1); break;
    case id::GET_WEAPONTYPE_MODEL: case id::GET_WEAPON_COMPONENT_TYPE_MODEL: ret(static_cast<int>(args[0])); break;
    case id::HAS_PED_GOT_WEAPON: ret(owned.count(static_cast<unsigned>(args[1])) ? 1 : 0); break;
    case id::GET_SELECTED_PED_WEAPON: ret(inHand); break;
    case id::SET_CURRENT_PED_WEAPON: inHand = static_cast<unsigned>(args[1]); break;
    case id::GET_AMMO_IN_PED_WEAPON: ret(120); break;
    case id::GET_DISABLED_CONTROL_NORMAL: ret(args[1] == 1 ? stickX : stickY); break;
    case id::GET_PED_TYPE: ret(cop && a0 == cop ? 6 : 4); break;
    case id::HAS_ENTITY_CLEAR_LOS_TO_ENTITY: ret(canSee ? 1 : 0); break;
    case id::GET_PED_DRAWABLE_VARIATION: ret(outfit); break;
    case id::IS_PED_WEARING_HELMET: ret(helmet ? 1 : 0); break;
    case id::GIVE_PED_HELMET: helmet = true; break;
    case id::REMOVE_PED_HELMET: helmet = false; break;
    case id::GET_IS_VEHICLE_ENGINE_RUNNING: ret(1); break;
    case id::GET_PLAYERS_LAST_VEHICLE: ret(203); break;
    case id::ATTACH_ENTITY_TO_ENTITY: need(a0, "attach"); attached = a0; break;
    case id::DETACH_ENTITY: need(a0, "detach"); attached = 0; break;
    case id::SET_ENTITY_AS_MISSION_ENTITY: need(a0, "keep"); taken.insert(a0); break;
    case id::IS_ENTITY_A_MISSION_ENTITY: ret(taken.count(a0) ? 1 : 0); break;
    case id::STAT_GET_INT: *reinterpret_cast<int *>(args[1]) = cash_; ret(1); break;
    case id::STAT_SET_INT: cash_ = static_cast<int>(args[1]); break;
    case id::TRIGGER_SCREENBLUR_FADE_IN: ++blur; break;
    case id::TRIGGER_SCREENBLUR_FADE_OUT: --blur; break;
    case id::SET_PED_MOVEMENT_CLIPSET: if (a0 == 1) clipset = s(1); break;
    case id::RESET_PED_MOVEMENT_CLIPSET: if (a0 == 1) clipset.clear(); break;
    case id::GET_SAFE_COORD_FOR_PED: *reinterpret_cast<Vec3 *>(args[4]) = vec(f(0), f(1), f(2)); ret(1); break;
    case id::GET_PED_IN_VEHICLE_SEAT: ret(parked ? 0 : 101); break;
    case id::GET_VEHICLE_CLASS_FROM_NAME: ret(carClass); break;
    case id::START_VEHICLE_ALARM: need(a0, "alarm"); ++alarms; break;
    case id::SET_VEHICLE_DOORS_LOCKED: need(a0, "lock"); lockState = static_cast<int>(args[1]); break;
    case id::SET_VEHICLE_ENGINE_ON: engineOn = args[1] ? 1 : 0; break;
    case id::TASK_ENTER_VEHICLE: need(static_cast<int>(args[1]), "get in"); if (a0 == 1) inCar = static_cast<int>(args[1]); break;
    case id::GET_SCREEN_COORD_FROM_WORLD_COORD: *reinterpret_cast<float *>(args[3]) = 0.45f; *reinterpret_cast<float *>(args[4]) = 0.55f; ret(1); break;
    case id::TASK_START_SCENARIO_IN_PLACE: need(a0, "scenario"); if (a0 != 1) ++acts[s(1)]; break;
    case id::TASK_CHAT_TO_PED: need(a0, "chat"); need(static_cast<int>(args[1]), "chat with"); ++acts["chat"]; break;
    case id::TASK_HANDS_UP: need(a0, "hands"); ++acts["hands up"]; break;
    case id::TASK_COWER: need(a0, "cower"); ++acts["cower"]; break;
    case id::TASK_SMART_FLEE_COORD: need(a0, "flee"); ++acts["flee"]; break;
    case id::TASK_FOLLOW_NAV_MESH_TO_COORD: need(a0, "walk"); ++acts["help"]; break;
    case id::TASK_LEAVE_VEHICLE: need(a0, "leave"); ++acts["got out"]; break;
    case id::PLAY_PED_AMBIENT_SPEECH_NATIVE: need(a0, "speech"); ++said[s(1)]; if (voices.empty() || voices.count(s(1))) { ++heard; talkUntil[a0] = clockMs + 1200; } else ++silent; break;
    case id::IS_ANY_SPEECH_PLAYING: ret(talkUntil[a0] > clockMs ? 1 : 0); break;
    case id::TASK_TURN_PED_TO_FACE_ENTITY: need(a0, "face"); ++acts["face you"]; break;
    case id::TASK_PLAY_ANIM: need(a0, "gesture"); ++acts["gesture"]; break;
    case id::HAS_ANIM_DICT_LOADED: ret(1); break;
    case id::GET_PED_NEARBY_VEHICLES: { auto *o = reinterpret_cast<unsigned long long *>(args[1]); for (int i = 0; i < 16; ++i) o[i + 1] = 200 + i; ret(16); break; }
    case id::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS: if (a0 >= 200 && a0 < 230) { ret(vec(10.0f + a0 % 7 + (a0 == inCar ? carShift : 0) + f(1), 20 + f(2), 30 + f(3))); break; } ret(vec(10, 20, 30)); break;
    case id::GET_BLIP_INFO_ID_COORD: ret(vec(10, 20, 30)); break;
    case id::GET_ENTITY_MODEL: ret(a0 == 1 ? playerModel : clerk_ && a0 == clerk_ ? joaat("mp_m_shopkeep_01") : joaat("adder")); break;
    case id::GET_ENTITY_MAX_HEALTH: ret(200); break;
    case id::GET_NUM_VEHICLE_MODS: need(a0, "mods"); ret(4); break;
    case id::GET_NUM_DLC_VEHICLES: ret(4); break;
    case id::GET_DLC_VEHICLE_MODEL: ret(a0 == 0 ? joaat("adder") : 5000u + a0); break;
    case id::GET_DISPLAY_NAME_FROM_VEHICLE_MODEL: ret("NEWCAR"); break;
    case id::GET_MAKE_NAME_FROM_VEHICLE_MODEL: ret(""); break;
    case id::GET_FILENAME_FOR_AUDIO_CONVERSATION: ret(*s(0) ? "Brand New Car" : "NULL"); break;
    case id::IS_WAYPOINT_ACTIVE: ret(haveMarker ? 1 : 0); break;
    case id::HAS_COLLISION_LOADED_AROUND_ENTITY: ret(1); break;
    case id::GET_GROUND_Z_FOR_3D_COORD: *reinterpret_cast<float *>(args[3]) = 28; ret(f(2) < 200 ? 1 : 0); break;
    case id::GET_CLOCK_HOURS: ret(14); break;
    case id::GET_MISSION_FLAG: ret(missionOn ? 1 : 0); break;
    case id::GET_MAX_WANTED_LEVEL: ret(5); break;
    case id::GET_PLAYER_WANTED_LEVEL: ret(stars); break;
    case id::SET_PLAYER_WANTED_LEVEL: stars = static_cast<int>(args[1]); break;
    case id::CLEAR_PLAYER_WANTED_LEVEL: stars = 0; break;
    case id::SET_PLAYER_INVINCIBLE: invincible = args[1]; break;
    case id::SET_TIME_SCALE: timeScale = f(0); break;
    case id::SET_GRAVITY_LEVEL: gravity = a0; break;
    case id::SET_VEHICLE_FORWARD_SPEED: need(a0, "speed"); carSpeed = f(1); break;
    case id::SET_ENTITY_VELOCITY: case id::EXPLODE_VEHICLE: need(a0, "action"); break;
    case id::GET_ENTITY_SPEED: ret(a0 == 1 ? mySpeed : carSpeed); break;
    case id::IS_PLAYER_CONTROL_ON: ret(1); break;
    case id::SET_GAMEPLAY_ENTITY_HINT: need(a0, "zoom"); zoomedOn = a0; break;
    case id::STOP_GAMEPLAY_HINT: zoomedOn = 0; break;
    case id::GET_TIMECYCLE_MODIFIER_INDEX: ret(tcIndex); break;
    case id::SET_TIMECYCLE_MODIFIER: tcIndex = 77; ++tcSets; break;
    case id::CLEAR_TIMECYCLE_MODIFIER: if (tcIndex != 77) { ++fails; puts("FAIL cleared a filter that isn't ours"); } tcIndex = -1; break;
    case id::OVERRIDE_LODSCALE_THIS_FRAME: lod = f(0); break;
    case id::LOAD_CLOUD_HAT: clouds = true; break;
    case id::UNLOAD_ALL_CLOUD_HATS: clouds = false; break;
    case id::DRAW_RECT:
        snprintf(line, sizeof line, "R\t%f\t%f\t%f\t%f\t%d\t%d\t%d\t%d", f(0), f(1), f(2), f(3), (int)args[4], (int)args[5], (int)args[6], (int)args[7]); drawn.push_back(line); break;
    case id::HAS_STREAMED_TEXTURE_DICT_LOADED: ret(noPictures ? 0 : 1); break;
    case id::DRAW_SPRITE:
        snprintf(line, sizeof line, "S\t%f\t%f\t%f\t%f\t%s\t%d", f(2), f(3), f(4), f(5), s(1), (int)args[10]); drawn.push_back(line); break;
    case id::SET_TEXT_FONT: style.font = a0; break;
    case id::SET_TEXT_SCALE: style.scale = f(1); break;
    case id::SET_TEXT_COLOUR: style.r = a0; style.g = (int)args[1]; style.b = (int)args[2]; style.a = (int)args[3]; break;
    case id::SET_TEXT_CENTRE: style.align = args[0] ? 1 : 0; break;
    case id::SET_TEXT_RIGHT_JUSTIFY: if (args[0]) style.align = 2; break;
    case id::SET_TEXT_WRAP: style.wrap = f(1); break;
    case id::BEGIN_TEXT_COMMAND_THEFEED_POST: isToast = true; break;
    case id::BEGIN_TEXT_COMMAND_DISPLAY_TEXT: isToast = false; break;
    case id::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME: textNow = s(0); if (textNow.size() > 99) { ++fails; printf("FAIL text too long: %s\n", s(0)); } if (isToast) lastToast = textNow; break;
    case id::END_TEXT_COMMAND_DISPLAY_TEXT:
        snprintf(line, sizeof line, "T\t%f\t%f\t%f\t%d\t%d\t%d\t%d\t%d\t%d\t%s", style.align == 2 ? style.wrap : f(0), f(1), style.scale, style.font, style.r, style.g, style.b, style.a, style.align, textNow.c_str()); drawn.push_back(line); break;
    default: break;
    }
    return answer;
}

// Most and average game calls in one frame.
static std::pair<int, float> cost(int n);
static void run(int n) { while (n--) SwitchToFiber(scriptFiber); }
static std::pair<int, float> cost(int n) { int most = 0; const int from = calls; for (int i = 0; i < n; ++i) { const int c = calls; run(1); most = std::max(most, calls - c); } return {most, float(calls - from) / n}; }
static void tap(int vk, int hold = 2) { keys[vk] = true; run(hold); keys[vk] = false; run(2); }
static void check(bool ok, const char *what) { printf("%s %s\n", ok ? "ok  " : "FAIL", what); if (!ok) ++fails; }
static bool shows(const char *t) { return std::any_of(lastDrawn.begin(), lastDrawn.end(), [&](const std::string &l) { return l[0] == 'T' && l.find(t) != std::string::npos; }); }
static int pressedItems;
static void go(Page &p, int i) { for (int guard = 0; p.sel != i && guard < 2000; ++guard) tap(VK_DOWN); if (p.sel != i) { ++fails; printf("FAIL can't reach row %d of %s\n", i, p.title.c_str()); } }
static void to(Page &p, const char *label) { for (int i = 0; i < static_cast<int>(p.items.size()); ++i) if (p.items[i].label == label) return go(p, i); ++fails; printf("FAIL no row %s\n", label); }
static Page &enter(Page &p, const char *label) { to(p, label); Page *next = p.items[p.sel].link; tap(VK_RETURN); return next ? *next : p; }
static void pick(Page &p, const char *label, int option) { to(p, label); for (int n = 0; n < 40 && *p.items[p.sel].index != option; ++n) tap(VK_RIGHT); if (p.items[p.sel].applyOnEnter) tap(VK_RETURN); }
static void home() { while (menuOpen()) tap(VK_BACK); tap(VK_F5); }
static const Mod *const ALL_MODS[] = {&jobsMod, &racesMod, &heistsMod, &copsMod, &empireMod, &gamesMod, &powersMod, &stuntsMod, &gadgetsMod, &stormsMod, &cameraMod, &socialMod, &wildlifeMod, &streetlifeMod, &partnerMod, &dailyMod, &movesMod, &hudMod, &chatterMod, &policeMod, &beachMod, &phoneMod, &drivingMod, &nightMod, &servicesMod, &looksMod, &aliveMod, &storyMod, &lootMod};
static bool isMod(Page *p) { for (const Mod *m : ALL_MODS) if (&m->page() == p) return true; return false; }
static Page &into(const char *label) { for (const Mod *m : ALL_MODS) if (!strcmp(m->label, label)) { menuShow(m->page()); run(2); return m->page(); } check(false, label); return mainPage(); }      // straight to a page of one of the extras
static void crawl(Page &p) {
    for (int i = 0; i < static_cast<int>(p.items.size()); ++i) {
        go(p, i);
        const Item item = p.items[i];
        if (wide(item.hint.c_str())) { ++fails; printf("FAIL hint too long: %s\n", item.hint.c_str()); }
        ++pressedItems;
        if (item.kind == Item::Link && isMod(item.link)) continue;      // "press <name>" does those
        if (item.kind == Item::Link) { tap(VK_RETURN); crawl(*item.link); tap(VK_BACK); }
        else if (item.kind == Item::Toggle) { tap(VK_RETURN); run(20); tap(VK_RETURN); }
        else if (item.kind == Item::Choice) { for (size_t n = 0; n <= item.options.size(); ++n) { tap(VK_RIGHT); tap(VK_RETURN); run(5); } }
        else { tap(VK_RETURN); run(item.danger ? 400 : p.items.size() > 60 ? 4 : item.hint.find("spawn") != std::string::npos ? 8 : 140); }
    }
}
static void save(const std::string &path) { std::ofstream o(path, std::ios::binary); for (auto &l : lastDrawn) o << l << "\n"; }
static void type(const char *t) { for (; *t; ++t) tap(*t >= 'a' ? *t - 32 : *t); }

int main(int argc, char **argv) {
    const std::string mode = argc > 1 ? argv[1] : "crawl";
    setvbuf(stdout, nullptr, _IONBF, 0);
    SetUnhandledExceptionFilter([](EXCEPTION_POINTERS *e) -> LONG { printf("FAIL crashed, code %lx at %llx\n", e->ExceptionRecord->ExceptionCode, reinterpret_cast<unsigned long long>(e->ExceptionRecord->ExceptionAddress) - reinterpret_cast<unsigned long long>(GetModuleHandle(nullptr))); void *up[24]; const int n = CaptureStackBackTrace(0, 24, up, nullptr); for (int i = 0; i < n; ++i) printf("  %llx\n", reinterpret_cast<unsigned long long>(up[i]) - reinterpret_cast<unsigned long long>(GetModuleHandle(nullptr))); ExitProcess(3); });
    if (mode == "six" || mode == "screens") quietBut.clear();
    for (const char *one : {"daily", "social", "streetlife", "wildlife", "partner", "moves", "hud", "chatter", "police", "beach", "phone", "driving", "night", "services", "looks", "alive", "story", "loot"}) if (mode == one) quietBut = one;
    if (mode == "budget" && argc > 2) quietBut = argv[2];       // the cost of one page: budget <name>, or "budget none" for the base
    if (mode == "moves") ini["ModMovesLean"] = ini["ModMovesBreath"] = "1";       // off until you want them
    if (mode == "slow") { modelsNeverLoad = true; ini["GodMode"] = "1"; }
    mainFiber = ConvertThreadToFiber(nullptr);
    scriptFiber = CreateFiber(1 << 20, [](void *) { scriptMain(); }, nullptr);
    run(5);
    check(lastToast.find("ready") != std::string::npos, "says it's ready");
    check(!menuOpen() && lastDrawn.empty(), "draws nothing while closed");
    if (mode == "crawl") {
        tap(VK_F5); check(menuOpen(), "F5 opens"); tap(VK_F5); check(!menuOpen(), "F5 closes");
        tap(VK_F5); crawl(mainPage());
        printf("pressed %d items, %d frames, %d game calls\n", pressedItems, frames, calls);
        check(pressedItems > 1000, "reached every page");
        run(600);
        check(!invincible && timeScale == 1 && gravity == 0, "world is normal after Turn everything off");
        check(entities.size() <= 1, "nothing left behind except the last car");
        check(playerModel == firstModel && !frozen && solid, "you are yourself again and not flying");
        tap(VK_BACK); check(!menuOpen(), "Backspace on the first page closes");
    } else if (mode == "chaos") {
        for (int round = 0; round < 12; ++round) {
            srand(round); inCar = 0;
            chaosToggle(); size_t most = 0; bool safe = true;
            while (chaosLeft()) { run(1); most = std::max(most, entities.size()); safe &= invincible || frames < 8; }
            run(100); if (!invincible) check(false, "no safe landing after chaos");
            run(500);
            if (most > 40) check(false, "too many things spawned");
            if (!entities.empty() || timeScale != 1 || gravity || invincible || stars) check(false, "chaos didn't clean up");
            if (!safe) check(false, "player could die");
        }
        check(true, "12 rounds of chaos");
        chaosToggle(); run(300); missionOn = true; run(3); check(!chaosLeft() && entities.empty(), "a mission stops chaos");
        chaosToggle(); check(!chaosLeft(), "no chaos during a mission"); missionOn = false;
        chaosToggle(); run(200); chaosToggle(); run(2); check(!chaosLeft() && entities.empty(), "pressing again stops it");
    } else if (mode == "switch") {
        const int ALT = VK_MENU, WHEEL = 19, MICHAEL = 166;
        run(5); check(!blocked.count(WHEEL), "keyboard: Alt is free with the menu closed"); check(blocked.count(MICHAEL), "F5 alone belongs to the menu");
        keys[ALT] = true; run(3); check(blocked.empty(), "nothing is blocked while Alt is held");
        tap(VK_F5); check(!menuOpen() && !blocked.count(MICHAEL), "Alt+F5 picks Michael, not the menu"); keys[ALT] = false; run(3); check(!menuOpen(), "and letting go doesn't open it");
        tap(VK_F5); run(3); check(menuOpen() && !blocked.count(WHEEL), "Alt isn't blocked by an open menu"); keys[ALT] = true; run(3); check(!menuOpen() && blocked.empty(), "Alt closes the menu"); keys[ALT] = false; run(2);
        tap(VK_F5); enter(mainPage(), "Search everything"); keys[ALT] = true; run(3); check(!menuOpen() && blocked.empty(), "even while typing"); keys[ALT] = false; run(2);
        { const int before = looks; tap(VK_F5); check(looks == before + 1, "opening the menu looks for a new version"); tap(VK_F5); check(looks == before + 1, "closing it doesn't"); }
        newer = "9.9.0"; run(3); check(lastToast.find("9.9.0") != std::string::npos, "you're told when there is one"); lastToast.clear(); tap(VK_F5); check(mainPage().items[0].label.find("9.9.0") != std::string::npos && std::any_of(mainPage().items.begin(), mainPage().items.end(), [](const Item &i) { return i.danger && i.label == "CHAOS"; }), "it's at the top of the menu"); run(60); check(lastToast.empty(), "and told only once"); tap(VK_F5); newer.clear(); tap(VK_F5); check(mainPage().items[0].label == "Player", "no notice when you're up to date"); tap(VK_F5); run(3);
        padMode = true; run(5); check(blocked.empty(), "controller: nothing is blocked with the menu closed");
        padKeys[206] = padKeys[190] = true; run(2); padKeys[206] = padKeys[190] = false; run(3); check(menuOpen() && blocked.count(WHEEL), "D-pad down moves the menu while it's open");
        padKeys[202] = true; run(2); padKeys[202] = false; run(3); check(!menuOpen() && blocked.empty(), "and switches characters again once it's closed"); padMode = false;
        padMode = true; padKeys[206] = true; run(40); check(!menuOpen(), "a short RB hold does nothing"); run(40); check(menuOpen(), "holding RB opens the menu"); run(90); check(menuOpen(), "and it stays open while you hold");
        padKeys[190] = true; run(3); padKeys[190] = false; check(menuOpen(), "D-pad right on the same hold doesn't close it"); padKeys[202] = true; run(2); padKeys[202] = false; run(90); check(!menuOpen(), "closing it while still holding RB keeps it closed"); padKeys[206] = false; run(3);
        inCar = 200; carSpeed = 20; padKeys[206] = true; run(120); check(!menuOpen(), "the handbrake doesn't open it"); padKeys[206] = false; run(2); carSpeed = 0; padKeys[206] = true; run(80); check(menuOpen(), "it does in a parked car");
        padKeys[206] = false; run(2); padKeys[202] = true; run(2); padKeys[202] = false; inCar = 0; padMode = false; run(3);
        tap(VK_F5); enter(enter(mainPage(), "Player"), "Turn into someone else"); enter(becomePage(), "Cat"); check(playerModel != firstModel, "you're a cat"); while (menuOpen()) tap(VK_BACK); padControls[WHEEL] = true; run(20); check(playerModel == firstModel, "you turn back before switching"); padControls[WHEEL] = false;
    } else if (mode == "real") {
        const auto close = [] { while (menuOpen()) tap(VK_BACK); };
        const auto crash = [](Vec3 from, Vec3 to) { dentsAt.clear(); thrown = doorsOff = glass = dentsFrame = 0; engine_ = 1000; carVel = from; run(30); carVel = to; hitNow = true; run(2); hitNow = false; run(40); };
        srand(3); inCar = 200; const auto idle = cost(300);
        tap(VK_F5); { Page &c = enter(mainPage(), "Cars"); enter(c, "Realistic crashes"); } close(); check(ini["RealCrashes"] == "1", "realistic crashes is saved");
        carVel = vec(0, 30, 0); run(30); const auto driving = cost(300); printf("COST normal %.1f calls a frame, driving with crashes on %.1f, most %d\n", idle.second, driving.second, driving.first);
        for (float v = 30; v > 0; v -= 0.2f) { carVel = vec(0, v, 0); run(1); } check(dentsAt.empty(), "hard braking isn't a crash");
        crash(vec(0, 5, 0), vec(0, 2.5f, 0)); check(dentsAt.empty(), "a little bump does nothing");
        crash(vec(0, 14, 0), vec(0, 0, 0)); const size_t some = dentsAt.size(); check(some && dentsAt[0].y > 2 && std::abs(dentsAt[0].x) < 0.3f && glass && doorsOff && !thrown, "hitting a wall wrecks the front"); check(dentsFrame == 0, "one dent a frame"); check(engine_ >= 60 && engine_ < 900, "and hurts the engine, without a fire");
        crash(vec(20, 0, 0), vec(4, 0, 0)); check(!dentsAt.empty() && dentsAt[0].x > 0.9f, "a side hit wrecks that side");
        crash(vec(0, -15, 0), vec(0, 0, 0)); check(!dentsAt.empty() && dentsAt[0].y < -2, "reversing into something wrecks the back");
        crash(vec(0, 40, 0), vec(0, 2, 0)); check(!thrown && dentsAt.size() > some, "a huge crash makes more dents, and the menu never throws you out"); check(engine_ >= 60, "the car never blows up from it");
        dentsAt.clear(); carVel = vec(0, 30, 0); run(30); carShift = 400; carVel = vec(0, 0, 0); run(30); check(dentsAt.empty(), "teleporting isn't a crash"); carShift = 0; run(30);
        tap(VK_F5); { Page &c = enter(mainPage(), "Cars"); enter(c, "Unbreakable car"); } close(); crash(vec(0, 40, 0), vec(0, 0, 0)); check(dentsAt.empty(), "an unbreakable car stays whole");
        tap(VK_F5); { Page &c = enter(mainPage(), "Cars"); enter(c, "Realistic crashes"); enter(c, "Realistic crashes"); } close(); check(ini["UnbreakableCar"] == "0", "turning crashes on turns Unbreakable off"); carVel = vec(0, 0, 0); run(60);
        inCar = 0; myX = 10; myY = 20; myZ = 30; const auto quiet = cost(600); tap(VK_F5); { Page &c = enter(mainPage(), "People"); enter(c, "Realistic people"); } close(); check(ini["RealPeople"] == "1", "realistic people is saved");
        run(100); const auto street = cost(3000); printf("COST normal %.1f calls a frame, 30 people with it on %.1f, most %d\n", quiet.second, street.second, street.first);
        check(acts["chat"] > 0, "people stop to chat"); acts.clear(); said.clear();
        corpse = true; run(600); check(acts["WORLD_HUMAN_MOBILE_FILM_SHOCKING"] || acts["help"], "a body makes people film or help"); check(acts["flee"], "and shy people run"); run(1500); corpse = false; acts.clear(); said.clear();
        for (int p = 100; p < 130; ++p) { aimed = p; run(60); } aimed = 0; check(acts["hands up"] && acts["cower"], "a gun makes them put their hands up or cower"); run(2500); said.clear();
        const auto stareAt = [](int frames_) { said.clear(); acts.clear(); fightsWithMe = 0; camYaw = -90; run(frames_); };
        voices = {"GENERIC_HI", "GENERIC_WHATEVER", "GENERIC_INSULT_MED", "GENERIC_INSULT_HIGH", "GENERIC_CURSE_MED", "GENERIC_CURSE_HIGH", "GENERIC_SHOCKED_MED", "GENERIC_SHOCKED_HIGH", "GENERIC_FRIGHTENED_MED", "GENERIC_FRIGHTENED_HIGH"};
        stareAt(110); check(!said.empty() && heard, "someone answers within two seconds of staring"); check(acts["face you"] && acts["gesture"], "they stop, turn to you and use their hands");
        const int first = heard; camYaw = 90; run(200); said.clear(); run(150); check(first && !stareLines(), "looking away ends it"); run(2500);
        stareAt(9000); check(heard >= 8 && silent <= heard, "they keep reacting, even with a voice that lacks half the lines"); check(said["GENERIC_INSULT_MED"] || said["GENERIC_INSULT_HIGH"], "and get annoyed if you keep going"); for (int crowd_ = 0; crowd_ < 8 && !said["CHALLENGE_THREATEN"]; ++crowd_) { missionOn = true; run(5); missionOn = false; stareAt(9000); }   // new people until there is a tough one
        run(400); check(said["CHALLENGE_THREATEN"] && fightsWithMe, "a tough one threatens you, then fights"); camYaw = 90; run(100);
        for (const auto &[w, n] : said) printf("     said %s %d\n", w.c_str(), n);
        acts.clear(); missionOn = true; run(20); const size_t before = acts.size(); run(2000); check(acts.size() == before, "missions are left alone"); missionOn = false;
        tap(VK_F5); { Page &c = enter(mainPage(), "People"); enter(c, "Realistic people"); } close(); run(5); acts.clear(); said.clear(); run(2000); check(acts.empty() && said.empty(), "off means off");
    } else if (mode == "six") {
        const unsigned FIST_ = joaat("weapon_unarmed"), PISTOL = joaat("weapon_pistol"), RPG = joaat("weapon_rpg");
        const auto count = [](char kind) { int n = 0; for (const auto &l : lastDrawn) n += l[0] == kind; return n; };
        const auto wheel_ = [&](float x, float y, int extra_ = 0) { padControls[37] = true; run(2); for (; extra_ > 0; --extra_) tap('E'); stickX = x; stickY = y; run(6); stickX = stickY = 0; run(1); };
        const auto exact = [](const std::string &t) { return std::any_of(lastDrawn.begin(), lastDrawn.end(), [&](const std::string &l) { return l[0] == 'T' && l.substr(l.rfind('\t') + 1) == t; }); };
        const auto drop = [] { padControls[37] = false; run(3); };
        const auto mode_ = [] { tap(VK_F5); enter(enter(mainPage(), "GTA 6 mode"), "GTA 6 mode"); while (menuOpen()) tap(VK_BACK); };
        owned = {PISTOL, joaat("weapon_pistol50"), joaat("weapon_appistol"), joaat("weapon_carbinerifle"), joaat("weapon_smg"), RPG, joaat("weapon_knife"), joaat("weapon_grenade")};
        const auto before = cost(200); run(5); check(!blocked.count(37), "off: the game's own wheel is untouched");
        mode_(); check(ini["Six"] == "1", "one switch turns it on"); run(60); const auto idle = cost(300); printf("COST normal %.1f calls a frame, with it on %.1f, most %d\n", before.second, idle.second, idle.first);
        check(blocked.count(37) && lastDrawn.empty(), "on: our wheel replaces it, and nothing is drawn yet");
        wheel_(0, 0); check(shows("WEAPONS") && shows("ITEMS") && !shows("VEHICLE") && blur == 1, "holding Tab opens the wheel"); printf("COST wheel: %d rectangles, %d texts\n", count('R'), count('T')); check(count('R') < 260, "and it stays light");
        const auto pictured = [](const char *n) { return std::any_of(lastDrawn.begin(), lastDrawn.end(), [&](const std::string &l) { return l[0] == 'S' && l.find(n) != std::string::npos; }); };
        check(pictured("weapon_unarmed") && pictured("weapon_knife") && pictured("weapon_thrown_grenade") && count('S') == 6, "every gun on the wheel has its picture"); noPictures = true; run(2); check(!count('S') && shows("KNIFE"), "and its name while they load"); noPictures = false; run(2);
        stickY = -1; run(6); stickY = 0; drop(); check(inHand != FIST_ && blur == 0, "pointing up and letting go takes that gun"); wheel_(1, 0); check(exact("UNARMED") && exact("SIDEARM"), "the middle says what it is"); drop(); check(inHand == FIST_, "right is empty hands");
        std::set<unsigned> scrolled; for (int i = 0; i < 7; ++i) { padControls[14] = true; run(2); padControls[14] = false; run(2); scrolled.insert(inHand); } check(scrolled.size() == 6, "the scroll wheel goes through 5 guns and empty hands, not all 8");
        inHand = FIST_; wheel_(0.7f, 0.7f); check(shows("Stand at your car"), "the trunk needs your car"); drop(); check(!menuOpen(), "so it stays shut");
        const Vec3 car_ = vec(10.0f + 203 % 7, 20 - 2.8f, 30); myX = car_.x; myY = car_.y; run(3); wheel_(0.7f, 0.7f); drop(); check(menuOpen() && lastDrawn.size() > 3, "at the trunk it opens"); tap(VK_RETURN); check(inHand != FIST_, "and you can swap a gun"); while (menuOpen()) tap(VK_BACK);
        {   // one long gun, and only the trunk gives you another
            const std::set<unsigned> LONGS = {joaat("weapon_carbinerifle"), joaat("weapon_smg"), RPG};
            const auto around = [&] { std::set<unsigned> now_; for (int i = 0; i < 8; ++i) { padControls[14] = true; run(2); padControls[14] = false; run(2); if (LONGS.count(inHand)) now_.insert(inHand); } return now_; };
            const auto old = around(); check(old.size() == 1, "one long gun on you");
            const unsigned mine_ = *old.begin(), other = mine_ == RPG ? joaat("weapon_smg") : RPG;
            inHand = FIST_; run(60); check(entities.size() == 2 && attached, "it hangs on your back"); inHand = mine_; run(40); check(entities.empty(), "and comes off it when you hold it");
            inHand = other; run(40); check(inHand == mine_ && lastToast.find("in your trunk") != std::string::npos, "another long gun goes in the trunk"); check(around() == old, "and never on the wheel");
            inHand = FIST_; run(40); inCar = 200; run(20); check(entities.empty(), "no gun on your back in a car"); inHand = other; run(40); check(!LONGS.count(inHand), "or a second one in your hands"); inCar = 0; inHand = FIST_; run(40);
            myX = car_.x; myY = car_.y; run(3); wheel_(0.7f, 0.7f); drop(); check(menuOpen(), "the trunk opens again"); for (int i = 0; i < 9 && !LONGS.count(inHand); ++i) { tap(VK_RETURN); tap(VK_DOWN); }
            while (menuOpen()) tap(VK_BACK); const unsigned took = inHand; check(LONGS.count(took) && took != mine_, "the trunk swaps it"); check(around() == std::set<unsigned>{took}, "and the old one stays there"); inHand = FIST_; run(40);
            const auto had = owned; for (unsigned w : LONGS) owned.erase(w); run(60); check(entities.empty() && around().empty(), "no long guns, empty back"); owned = had; run(60); check(around().size() == 1, "given them all, you carry one at random"); inHand = FIST_; run(20);
        }
        inHand = FIST_; wheel_(0, -1, 1); check(exact("PAINKILLERS") && exact("3"), "E goes to items"); drop(); wheel_(0, -1, 1); check(exact("2"), "using one uses it up"); drop(); wheel_(0, 0); tap('1'); check(exact("1"), "1 uses painkillers without picking them"); drop();
        wheel_(-0.7f, 0.7f, 1); drop(); check(helmet, "the helmet goes on"); helmet = false;
        const auto walkUp = [] { mySpeed = 1.5f; run(12); mySpeed = 0; run(45); };
        myX = 10; myY = 20; camYaw = -90; canSee = false; said.clear(); acts.clear(); mySpeed = 0; run(150); check(!shows("Greet") && !zoomedOn, "people passing by don't grab the camera");
        mySpeed = 3; run(60); check(!zoomedOn, "running past doesn't either"); walkUp(); check(zoomedOn && shows("Greet") && shows("Taunt") && shows("Question") && shows("Grab") && exact("Stranger"), "walking up to someone zooms in and offers things to say");
        check(!blocked.count(23) && !blocked.count(24) && !blocked.count(25) && blocked.count(140), "you can still get in a car or fight");
        tap('E'); run(110); check(said["GENERIC_HI"] >= 2, "you greet, they answer"); tap('R'); run(130); check(zoomedOn && shows("Defuse") && shows("Provoke") && !shows("Greet"), "after an insult it's defuse or provoke"); fightsWithMe = 0; acts.clear();
        mySpeed = 3; run(5); check(!zoomedOn && !shows("Defuse"), "walking off ends it"); mySpeed = 0; run(60); check(!zoomedOn, "and it stays ended"); myX = 300; run(20); myX = 10; walkUp(); check(zoomedOn, "until you come back"); run(620); check(!zoomedOn, "saying nothing ends it too"); myX = 300; run(20); myX = 10; walkUp();
        padControls[25] = true; run(3); check(!zoomedOn, "aiming ends it"); padControls[25] = false; myX = 300; run(20); myX = 10; walkUp();
        tap('G'); run(5); check(attached && shows("Tie up") && !zoomedOn, "grab holds them"); tap('T'); check(cash_ > 5000, "their cash is yours"); { const int had = cash_; tap('T'); check(cash_ == had, "only once"); }
        const int them = attached; tap('R'); run(20); check(!attached && taken.count(them), "tied up and left standing"); walkUp(); check(shows("Pick up"), "then you can pick them up"); tap('E'); run(5); check(attached == them, "over the shoulder"); tap('E'); run(5); check(!attached, "and down again"); walkUp(); tap('R'); run(5);
        myX = 300; run(900); check((taken.empty() || *taken.begin() > 1000) && !zoomedOn, "everyone goes back to normal after"); myX = 10; inHand = PISTOL; padControls[25] = true; run(20); check(shows("Rob") && !shows("Greet") && !blocked.count(45), "a gun offers only Rob, and R still reloads"); const int had = cash_; tap('E'); run(5); check(cash_ > had || fightsWithMe, "robbing pays or starts a fight"); padControls[25] = false; run(900); inHand = FIST_;
        // Police
        canSee = false; stars = 1; run(3); check(!stars && lastToast.find("Nobody") != std::string::npos, "no witness, no stars"); run(5);
        canSee = true; stars = 2; run(3); check(!stars && shows("Calling the police"), "a witness starts a call"); run(200); check(!stars && shows("Calling the police") && blipsMade.size() == 1, "that takes a while, and they're on your map");
        { static Vec3 centre; static int sent; sent = 0; fakes[id::SET_PLAYER_WANTED_CENTRE_POSITION] = [] { centre = vec(f(1), f(2), f(3)); ++sent; };
          run(700); check(!stars, "15 seconds isn't enough"); const float had_ = myX; myX = 40; run(400); check(stars == 2 && shows("CLOTHES") && blipsMade.empty(), "20 seconds is: the stars come, with your clothes");
          check(sent && std::abs(centre.x - 10) < 1 && policeSearching(), "but the police go where it happened, not where you are"); check(lastToast.find("don't know where you are") != std::string::npos, "and it says so"); myX = had_;
          // a dead officer
          stars = 0; canSee = false; run(5); run(20000); static int killer; killer = 1; corpse = true; cop = 105; fakes[id::GET_PED_SOURCE_OF_DEATH] = [] { ret(killer); }; sent = 0; myX = 60; run(70);
          check(stars == 3 && policeSearching() && sent && std::abs(centre.x - 60) > 20 && lastToast.find("Officer down") != std::string::npos, "killing a cop is three stars, and they search where it happened");
          std::set<std::string> colours; for (int i = 0; i < 60; ++i) { run(1); for (const auto &l : lastDrawn) if (l[0] == 'R') colours.insert(l.substr(l.size() - std::min<size_t>(l.size(), 16))); } check(!std::any_of(colours.begin(), colours.end(), [](const std::string &c) { return c.find("230\t45\t55") != std::string::npos; }), "the stars flash, none are solid red");
          corpse = false; canSee = true; cop = 104; run(40); check(!policeSearching(), "until a cop sees you"); sent = 0; run(60); check(!sent, "then the game takes over");
          stars = 0; canSee = false; cop = 0; run(20000); killer = 106; corpse = true; cop = 105; run(100); check(!stars, "someone else's kill isn't yours"); corpse = false; cop = 0; myX = had_;
          canSee = true; stars = 2; run(1500); }
        check(stars == 2 && shows("CLOTHES"), "wanted again"); check(count('R') < 200, "the stars are light to draw");
        cop = 104; run(400); check(shows("FACE"), "a cop who sees you learns your face"); stars = 0; canSee = false; run(60); check(shows("CLOTHES") && !stars, "they still know you after you get away"); canSee = true; run(200); check(stars == 2, "and recognize you");
        stars = 0; canSee = false; run(40); outfit = 9; helmet = true; canSee = true; run(300); check(!stars && !shows("CLOTHES"), "new clothes and a hidden face lose them"); helmet = false;
        cop = 0; stars = 4; run(5); check(stars == 4, "an alarm needs no witness"); stars = 5; cop = 104; run(4200); check(lastToast.find("Six stars") != std::string::npos, "a minute at five makes six"); dead = true; run(5); dead = false; stars = 0; run(40); check(!shows("CLOTHES"), "dying clears it");
        cop = 0; canSee = true; stars = 1; run(5); check(!stars, "a new witness"); missionOn = true; run(5); stars = 2; run(20); check(stars == 2 && !blocked.count(37) && taken.empty(), "missions get the normal game"); stars = 0; missionOn = false; run(5);
        // Crouch and fuel
        padControls[36] = true; run(3); padControls[36] = false; run(3); check(clipset == "move_ped_crouched", "Ctrl crouches"); padControls[36] = true; run(3); padControls[36] = false; run(3); check(clipset.empty(), "and stands up again");
        inCar = 200; carSpeed = 40; const auto drive = cost(300); printf("COST driving with it on %.1f, most %d\n", drive.second, drive.first); wheel_(0.7f, -0.7f); check(exact("VEHICLE") && exact("HEADLIGHTS"), "in a car the wheel has the car"); drop();
        run(60 * 60 * 60); check(lastToast.find("fuel") != std::string::npos, "a tank runs out in the end"); cash_ = 5000; carSpeed = 0; myX = 49.4f; carShift = 49.4f - 10 - 200 % 7; run(5); check(!shows("fill up"), "no pump here"); atPump = true; run(5); check(shows("Hold E to fill up"), "a gas station offers fuel"); keys['E'] = true; run(400); keys['E'] = false; run(5); check(cash_ < 4950 && cash_ > 4900 && lastToast.find("Fuel cost $") != std::string::npos, "filling up costs about $80"); atPump = false; carShift = 0; inCar = 0; myX = 10;
        // Locked cars. Car 211 is the only one at x 11, so its door is at 9.65.
        const auto turn = [&](bool find) { bool got = false; for (int i = 0; i < 700 && !inCar && shows("sweet spot"); ++i) { if (find && !got) stickX = 0.06f; run(1); got = got || std::any_of(lastDrawn.begin(), lastDrawn.end(), [](const std::string &l) { return l[0] == 'R' && l.find("\t0.015000\t") != std::string::npos && l.find("\t255\t92\t158\t") != std::string::npos; }); if (got || !find) stickX = 0; } stickX = 0; };
        parked = true; canSee = false; cop = 0; stars = 0; carSpeed = 0; myX = 9; myY = 20.2f; myZ = 30; run(30); check(shows("Pick the lock") && shows("Smash the window") && blocked.count(23), "a locked parked car gives you a choice, and Enter waits");
        { alarms = 0; tap('F'); check(shows("sweet spot"), "picking starts"); srand(5); turn(true); check(inCar && lockState == 1 && !alarms, "finding the sweet spot gets you in quietly"); run(5); check(!engineOn && shows("hot-wire"), "but it won't start yet");
          keys['A'] = true; run(200); check(!engineOn, "one hand isn't enough"); keys['D'] = true; run(140); keys['A'] = keys['D'] = false; check(engineOn && !shows("hot-wire"), "both together start it"); const int mine_ = inCar; inCar = 0; run(30); run(30); inCar = mine_; run(3); check(!shows("hot-wire"), "and it's yours after that"); inCar = 0; }
        run(30); check(shows("Pick the lock"), "the next car is locked too"); alarms = 0; tap('F'); turn(false); run(5); check(alarms == 1 && !inCar && stars == 1, "taking too long sets off the alarm, and that needs no witness"); stars = 0; run(40);
        run(30); alarms = 0; tap('G'); check(inCar && lockState == 7, "smashing gets you straight in"); run(5); check(shows("hot-wire"), "you still have to hot-wire it"); inCar = 0; stars = 0; run(40);
        carClass = 7; run(30); check(shows("Clone the key") && !shows("Smash"), "a supercar needs its key cloned"); tap('F'); turn(true); run(5); check(inCar && !shows("hot-wire"), "and then it just starts"); inCar = 0; carClass = 0;
        parked = false; run(30); check(!shows("Pick the lock") && !blocked.count(23), "a car with someone in it works like always"); myX = 10; myY = 20; stars = 0; run(40);
        // Stores
        clerk_ = 110; myX = 26; myY = -1345.6f; myZ = 29.5f; inHand = PISTOL; run(40); check(!shows("Panic"), "just walking in does nothing"); aimed = 110; run(30); check(shows("Panic button") && shows("Shout at them"), "aiming at the clerk starts it");
        for (int i = 0; i < 11 && !stars; ++i) { run(170); tap('G'); } check(!stars && lastToast.find("safe out back") != std::string::npos, "shouting keeps them off the button, and the bag gets filled");
        aimed = 0; inHand = FIST_; myX = 28.2f; myY = -1339.1f; run(30); check(shows("Crack the safe"), "the safe is out back"); cash_ = 1000; tap('E'); check(shows("Number 1 of 3"), "three numbers");
        for (int n = 0; n < 3; ++n) { bool got = false; for (int i = 0; i < 900 && shows(("Number " + std::to_string(n + 1)).c_str()); ++i) { if (!got) stickX = 0.06f; run(1); got = got || std::any_of(lastDrawn.begin(), lastDrawn.end(), [](const std::string &l) { return l[0] == 'R' && l.find("\t0.015000\t") != std::string::npos && l.find("\t255\t92\t158\t") != std::string::npos; }); if (got) stickX = 0; } }
        check(cash_ >= 1625 && cash_ <= 2875, "a quiet safe pays a bonus"); run(40); check(!shows("Crack the safe"), "and stays empty for a while");
        myX = 300; run(40); myX = 26; myY = -1345.6f; run(40); inHand = PISTOL; aimed = 110; stars = 0; run(620); check(stars == 2 && std::any_of(toastLog().begin(), toastLog().end(), [](const std::string &l) { return l.find("panic button") != std::string::npos; }), "saying nothing gets you the police"); stars = 0; aimed = 0; run(5); stars = 1; canSee = true; run(5); check(stars == 1, "the store's own stars aren't taken away"); stars = 0; canSee = false; clerk_ = 0; inHand = FIST_; myX = 10; myY = 20; myZ = 30; run(40);
        padMode = true; inCar = 200; run(3); padControls[37] = true; run(5); check(!shows("VEHICLE"), "controller: LB still aims in a car"); padControls[37] = false; padControls[85] = true; stickY = -1; run(3); stickY = 0; run(3); check(shows("VEHICLE"), "D-pad left and stick up opens it"); padControls[85] = false; run(3); padMode = false; inCar = 0;
        wheel_(0, 0); mode_(); check(true, "off while the wheel is open"); drop(); run(5); check(blur == 0 && taken.empty() && !blocked.count(37), "off puts everything back"); run(5);
        mode_(); tap(VK_F5); enter(mainPage(), "Turn everything off"); while (menuOpen()) tap(VK_BACK); check(ini["Six"] == "0" && ini["SixWheel"] != "0", "Turn everything off turns it off, and it still works next time"); mode_(); wheel_(0, 0); check(shows("WEAPONS"), "it does"); drop(); mode_();
    } else if (mode == "fight") {
        const auto teams = [] { std::map<unsigned, int> n; for (int e = 100; e < 130; ++e) if (team.count(e)) ++n[team[e]]; return n; };
        tap(VK_F5); Page &p = enter(mainPage(), "People");
        pick(p, "Street fight", 1); run(200);
        check(fights.size() >= 24, "nearly everyone fights"); 
        bool enemies = true, player = false; for (auto [a, b] : fights) { enemies &= team[a] != team[b]; player |= b == 1; }
        check(enemies && !player, "they fight the other team, not you");
        fights.clear(); run(400); check(fights.size() >= 24, "they start again when a fight ends");
        pick(p, "Street fight", 2); run(200); bool all = !fights.empty(); for (auto [a, b] : fights) all &= b == 1; check(all && fights.size() >= 24, "everyone comes for you");
        pick(p, "Street fight", 3); run(200); check(fights.size() >= 24, "zombies attack");
        pick(p, "Street fight", 0); run(100); check(fights.empty() && teams()[joaat("CIVMALE")] == 28, "off means calm, and back on their old team");
        noList = true; pick(p, "Street fight", 1); run(200); check(fights.size() == 12, "works when the hook gives no list"); noList = false; pick(p, "Street fight", 0); run(60);
        enter(p, "Gang war"); run(300); int gang = 0; for (auto [a, b] : fights) gang += a >= 1000 && b >= 1000; check(gang == 12, "gangs fight each other");
        for (int i = 0; i < 9; ++i) enter(p, "Add a bodyguard"); check(entities.size() == 12 + 7, "seven bodyguards at most");
        to(p, "Remove everyone I added"); tap(VK_RETURN); to(p, "Send bodyguards away"); tap(VK_RETURN); run(20); check(entities.empty(), "everyone I added is gone");
    } else if (mode == "tricks") {
        tap(VK_F5); Page &p = enter(mainPage(), "Player");
        to(p, "Fly through everything"); tap(VK_RETURN); run(3); check(frozen && !solid, "flying starts");
        padControls[32] = true; run(60); padControls[32] = false; check(myY > 40 && myX > 9 && myX < 11, "flies where you look"); padControls[22] = true; run(60); padControls[22] = false; check(myZ > 45, "Space goes up");
        tap(VK_RETURN); run(3); check(!frozen && solid, "flying stops cleanly");
        Page &b = enter(p, "Turn into someone else"); enter(b, "Cat"); check(playerModel == joaat("a_c_cat_01"), "you're a cat");
        dead = true; run(20); check(playerModel == firstModel, "you turn back if you die"); dead = false;
        enter(b, "Alien"); missionOn = true; run(20); check(playerModel == firstModel, "a mission turns you back"); enter(b, "Alien"); check(playerModel == firstModel, "can't turn during a mission"); missionOn = false;
        enter(b, "Cow"); enter(b, "Pig"); enter(b, "Back to myself"); check(playerModel == firstModel, "back to yourself after two changes");
        home(); Page &w = enter(mainPage(), "Weapons"); pick(w, "Special gun", 1); shooting = true; run(3); shooting = false; check(myX > 480, "teleport gun"); run(20);
        pick(w, "Special gun", 5); shooting = true; run(600); shooting = false; check(entities.size() > 5 && entities.size() <= 14, "cow gun has a limit"); pick(w, "Special gun", 0);
        aimed = 210; to(w, "Slow motion when aiming"); tap(VK_RETURN); run(5); check(timeScale < 0.5f, "slow when aiming"); aimed = 0; run(5); check(timeScale == 1, "normal after aiming");
        home(); Page &c = enter(mainPage(), "Cars"); inCar = 200; Page &t = enter(c, "Tricks"); to(t, "Car rockets"); tap(VK_RETURN); padControls[47] = true; run(30); padControls[47] = false; check(rocketsFired == 2, "one press, two rockets"); tap(VK_BACK);
        Page &sv = enter(c, "My saved cars"); enter(sv, "Save the car I'm in"); check(!ini["Car1"].empty() && sv.items[1].label == "Brand New Car", "car saved"); inCar = 0; tap(VK_DOWN); tap(VK_RETURN, 20); check(inCar >= 1000, "saved car spawns");
        ini["Car2"] = "junk"; tap(VK_BACK); enter(c, "My saved cars"); enter(sv, "junk"); check(lastToast.find("damaged") != std::string::npos, "a damaged saved car is refused");
        home(); Page &tp = enter(mainPage(), "Teleport"); myX = 77; Page &sp = enter(tp, "My spots"); enter(sp, "Save where I am as spot"); check(ini["Spot1"].substr(0, 4) == "77.0", "spot saved"); myX = 5; enter(sp, "Go to spot 1"); run(20); check(myX == 77, "back to the spot"); tap(VK_BACK); enter(tp, "Go back"); run(20); check(myX == 5, "Go back works");
        home(); Page &wo = enter(mainPage(), "World"); Page &di = enter(wo, "Disasters"); const int before = rocketsFired; to(di, "Meteor shower"); tap(VK_RETURN); run(300); check(rocketsFired > before + 3, "meteors fall"); to(di, "Black hole"); tap(VK_RETURN); run(60);
        home(); Page &se = enter(mainPage(), "Search everything"); type("ramp"); check(se.items.size() >= 3, "search finds ramps"); tap(VK_RETURN, 12); check(!entities.empty(), "and uses them");
        home(); enter(mainPage(), "Turn everything off"); run(30); const int quiet = rocketsFired; run(200); check(rocketsFired == quiet && entities.size() <= 1, "everything really stops");
    } else if (mode == "slow") {
        check(invincible, "god mode remembered from last time");
        tap(VK_F5); enter(mainPage(), "Cars"); enter(carPage(), "Search"); type("zentorno");
        const auto before = clockMs; tap(VK_RETURN, 400); check(clockMs - before < 9000 && lastToast.find("isn't in your game") != std::string::npos, "gives up on a car that never loads");
        check(entities.empty(), "no half-made car");
        for (int i = 0; i < 9; ++i) tap(VK_BACK); check(menuOpen(), "Backspace clears the search, then goes back");
        haveMarker = false; while (menuOpen()) tap(VK_BACK); tap(VK_F5); enter(mainPage(), "Teleport"); tap(VK_RETURN); check(lastToast.find("marker") != std::string::npos, "says there's no map marker");
        while (menuOpen()) tap(VK_BACK);
        padMode = true; padKeys[206] = padKeys[190] = true; run(2); padKeys[206] = padKeys[190] = false; run(2); check(menuOpen(), "controller opens it");
        const int was = mainPage().sel; padKeys[187] = true; run(2); padKeys[187] = false; run(2); check(mainPage().sel == was + 1, "D-pad moves"); padKeys[202] = true; run(2); padKeys[202] = false; run(2); check(!menuOpen(), "B closes");
    } else if (mode == "press") {              // every row of one mod, twice on foot and once in a car, then nothing may be left
        const std::string want = argc > 2 ? argv[2] : "";
        for (const Mod *m : ALL_MODS) {
            if (want != m->label) continue;
            if (m->where == In::Six) { tap(VK_F5); enter(enter(mainPage(), "GTA 6 mode"), "GTA 6 mode"); while (menuOpen()) tap(VK_BACK); }
            for (int round = 0; round < 2; ++round) { inCar = round ? 200 : 0; menuShow(m->page()); run(2); crawl(m->page()); while (menuOpen()) tap(VK_BACK); for (int k : {'E', 'R', 'T', 'G'}) { run(40); tap(k); } }
            missionOn = true; run(5); missionOn = false; check(entities.empty(), "a mission clears everything it made"); check(blipsMade.empty(), "and its blips"); for (int e : entities) printf("  left: %d\n", e);
            check(timeScale == 1 && gravity == 0 && !frozen && solid, "time, gravity and you are normal");
            tap(VK_F5); enter(mainPage(), "Turn everything off"); while (menuOpen()) tap(VK_BACK); inCar = 0; run(200); const auto [most, usual] = cost(120); printf("idle: %.0f calls a frame, %d at most\n", usual, most); check(entities.empty() && blipsMade.empty(), "off means nothing left");
        }
        check(pressedItems > 3, "pressed it all");
    } else if (mode == "mash") {               // everything on at once, random keys, places, stars, cars, missions and deaths: nothing may crash or be left behind
        srand(argc > 2 ? atoi(argv[2]) : 1);
        tap(VK_F5); enter(enter(mainPage(), "GTA 6 mode"), "GTA 6 mode"); while (menuOpen()) tap(VK_BACK);
        std::vector<Page *> pages; for (const Mod *m : ALL_MODS) pages.push_back(&m->page());
        for (Page *p : pages) for (Item &i : p->items) if (i.kind == Item::Toggle && !*i.on) { *i.on = true; if (i.run) i.run(); }
        size_t most = 0; int worst = 0;
        for (int round = 0; round < 700; ++round) {
            const int what = rand() % 14; const int before = calls, from = frames;
            if (what < 4) { Page &p = *pages[rand() % pages.size()]; if (p.open) p.open(p); if (!p.items.empty()) { const Item i = p.items[rand() % p.items.size()]; if (i.kind == Item::Action || (i.kind == Item::Choice && i.run)) if (i.run) i.run(); } }
            else if (what < 8) tap("ERTGFH"[rand() % 6], 1 + rand() % 40);
            else if (what == 8) { inCar = rand() % 2 ? 200 : 0; carSpeed = float(rand() % 50); }
            else if (what == 9) { myX = float(rand() % 60); myY = float(rand() % 60); mySpeed = float(rand() % 5); }
            else if (what == 10) stars = rand() % 6;
            else if (what == 11 && !(rand() % 4)) { dead = true; run(5); dead = false; }
            else if (what == 12 && !(rand() % 4)) { missionOn = true; run(5); if (!entities.empty() || !blipsMade.empty()) { ++fails; printf("FAIL round %d: a mission left %d things and %d blips\n", round, (int)entities.size(), (int)blipsMade.size()); } missionOn = false; }
            else if (what == 13) { aimed = rand() % 2 ? 105 : 0; shooting = rand() % 3 == 0; }
            run(5 + rand() % 60); most = std::max(most, entities.size()); worst = std::max(worst, (calls - before) / std::max(1, frames - from));
        }
        inCar = 0; dead = shooting = false; aimed = stars = 0; printf("most things alive %d, busiest %d calls a frame\n", (int)most, worst); check(most < 90, "never too many things at once");
        home(); run(150); enter(mainPage(), "Turn everything off"); while (menuOpen()) tap(VK_BACK); run(300); check(entities.empty() && blipsMade.empty(), "all gone when it's off"); check(timeScale == 1 && gravity == 0 && !frozen && solid, "you and the world are normal");
        blockedNow.clear(); run(3); for (int c : blocked) printf("  blocked: %d\n", c); blocked.erase(166); check(blocked.empty(), "no button is still blocked");
    } else if (mode == "together") {           // pictures with every GTA 6 page on: shots.exe together <folder>
        const std::string dir = argc > 2 ? argv[2] : "build/shots6"; owned = {joaat("weapon_pistol")};
        tap(VK_F5); enter(enter(mainPage(), "GTA 6 mode"), "GTA 6 mode"); while (menuOpen()) tap(VK_BACK); mySpeed = 1.5f; run(900); save(dir + "/a_walk.txt");
        mySpeed = 0; run(60); save(dir + "/a_stand.txt"); keys['H'] = true; run(60); keys['H'] = false; run(40); save(dir + "/a_phone.txt"); tap('G'); run(60); tap('G'); run(60);
        inCar = 200; carSpeed = 31; run(400); save(dir + "/a_drive.txt"); cash_ += 250; stars = 3; cop = 104; run(60); save(dir + "/a_chase.txt"); inCar = 0; stars = 0; cop = 0; run(60); padControls[37] = true; run(30); save(dir + "/a_wheel.txt"); padControls[37] = false;
    } else if (mode == "budget") {
        run(300); const auto [m0, off] = cost(200); tap(VK_F5); enter(enter(mainPage(), "GTA 6 mode"), "GTA 6 mode"); while (menuOpen()) tap(VK_BACK); run(300); const auto [m1, on] = cost(600); printf("calls a frame: %.0f off, %.0f with GTA 6 mode, %d at most\n", off, on, m1); check(off < 40 && on < 250 && m0 < 200, "cheap enough every frame");
#include <mod_tests.h>
#if __has_include("extra_test.h")
#include "extra_test.h"
#endif
    } else {
        const std::string dir = argv[2]; ini["GodMode"] = "1";
        tap(VK_F5); run(20); save(dir + "/main.txt");
        Page &pl = enter(mainPage(), "Player"); run(20); save(dir + "/player.txt"); tap(VK_BACK);
        Page &pe = enter(mainPage(), "People"); pick(pe, "Everyone nearby", 3); run(20); save(dir + "/people.txt"); tap(VK_BACK);
        Page &c = enter(mainPage(), "Cars"); enter(c, "Tricks"); run(20); save(dir + "/tricks.txt"); tap(VK_BACK); enter(c, "Paint and plate"); run(20); save(dir + "/paint.txt"); tap(VK_BACK); tap(VK_BACK);
        Page &w = enter(mainPage(), "Weapons"); pick(w, "Special gun", 8); run(20); save(dir + "/guns.txt"); tap(VK_BACK);
        enter(mainPage(), "World"); run(20); save(dir + "/world.txt"); tap(VK_BACK); enter(mainPage(), "Search everything"); type("car"); run(20); save(dir + "/search.txt");
        while (menuOpen()) tap(VK_BACK);
        owned = {joaat("weapon_pistol"), joaat("weapon_revolver_mk2"), joaat("weapon_carbinerifle_mk2"), joaat("weapon_pumpshotgun"), joaat("weapon_bat"), joaat("weapon_grenade"), joaat("weapon_smg")};
        tap(VK_F5); enter(mainPage(), "GTA 6 mode"); tap(VK_RETURN); run(20); save(dir + "/six.txt"); while (menuOpen()) tap(VK_BACK); run(30);
        stars = 3; cop = 104; padControls[37] = true; run(400); stickX = 0.7f; stickY = -0.7f; run(8); stickX = stickY = 0; run(2); save(dir + "/six_wheel.txt"); tap('E'); stickX = 1; run(8); stickX = 0; run(2); save(dir + "/six_items.txt"); padControls[37] = false; run(4); inCar = 200; run(3); padControls[37] = true; run(4); stickX = -0.7f; stickY = 0.7f; run(8); stickX = stickY = 0; run(2); save(dir + "/six_car.txt"); padControls[37] = false; run(4); inCar = 0;
        stars = 0; cop = 0; run(3); parked = true; carSpeed = 0; myX = 9; myY = 20.2f; run(40); tap('F'); stickX = 0.06f; run(12); stickX = 0; save(dir + "/six_lock.txt"); parked = false; run(700); myX = 10; myY = 20; alarms = 0; inHand = joaat("weapon_pistol"); clerk_ = 110; myX = 26; myY = -1345.6f; myZ = 29.5f; run(40); aimed = 110; run(300); save(dir + "/six_store.txt"); aimed = 0; clerk_ = 0; myX = 10; myY = 20; myZ = 30; run(40);
        inHand = joaat("weapon_unarmed"); cop = 0; camYaw = -90; mySpeed = 1.5f; run(12); mySpeed = 0; run(45); save(dir + "/six_talk.txt"); mySpeed = 3; run(5); mySpeed = 0; stars = 0; run(3); tap(VK_F5); enter(enter(mainPage(), "GTA 6 mode"), "GTA 6 mode"); while (menuOpen()) tap(VK_BACK);
        chaosToggle(); run(90); tap(VK_F5); to(mainPage(), "STOP THE CHAOS"); run(10); save(dir + "/chaos.txt"); (void)pl;
    }
    printf("%s: %d failed\n", mode.c_str(), fails);
    return fails ? 1 : 0;
}
