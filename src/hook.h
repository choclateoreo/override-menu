// The standard Script Hook V functions, plus the few Windows bits the menu needs (faked in test/).
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <type_traits>

struct HINSTANCE__;
#ifdef OVERRIDE_TEST
#define HOOK
#else
#define HOOK __declspec(dllimport)
#endif
HOOK void scriptRegister(HINSTANCE__ *module, void (*entry)());
HOOK void scriptUnregister(HINSTANCE__ *module);
HOOK void scriptWait(unsigned long ms);
HOOK void nativeInit(unsigned long long hash);
HOOK void nativePush64(unsigned long long value);
HOOK unsigned long long *nativeCall();
HOOK unsigned long long *getGlobalPtr(int id);
HOOK int worldGetAllPeds(int *out, int size);
HOOK int worldGetAllVehicles(int *out, int size);

struct Vec3 { float x = 0; int p0 = 0; float y = 0; int p1 = 0; float z = 0; int p2 = 0; };
inline Vec3 vec(float x, float y, float z) { Vec3 v; v.x = x; v.y = y; v.z = z; return v; }

template <class T> void push(T value) {
    static_assert(sizeof(T) <= 8);
    unsigned long long raw = 0;
    std::memcpy(&raw, &value, sizeof value);
    nativePush64(raw);
}
template <class R, class... A> R call(unsigned long long hash, A... args) {
    nativeInit(hash);
    (push(args), ...);
    auto *result = nativeCall();
    if constexpr (std::is_same_v<R, bool>) return result && *reinterpret_cast<int *>(result) != 0;
    else if constexpr (!std::is_void_v<R>) return result ? *reinterpret_cast<R *>(result) : R{};
}
// The game's own hash for model, weapon and stat names.
constexpr unsigned joaat(const char *s) {
    unsigned h = 0;
    for (; *s; ++s) {
        h += static_cast<unsigned char>(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s);
        h += h << 10; h ^= h >> 6;
    }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}
static_assert(joaat("adder") == 0xB779A091);

unsigned long long nowMs();         // real time, not slowed by slow motion
bool keyDown(int vk);               // false when the game window isn't in front
std::string settingRead(const char *key);
void settingWrite(const char *key, const std::string &value);
bool allowOnlineCars();             // flips the game's own switch so story mode keeps online cars
