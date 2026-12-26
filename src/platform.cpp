// The Windows side: loading, keyboard, settings file, and the game's "allow online cars" switch.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "hook.h"
#include <atomic>

void scriptMain();
static HMODULE self;

unsigned long long nowMs() { return GetTickCount64(); }
double exactMs() {
    static const double each = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return 1000.0 / f.QuadPart; }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart * each;
}
bool keyDown(int vk) {
    static ULONGLONG checked = 0;
    static bool inFront = false;
    if (const auto now = GetTickCount64(); now != checked) {
        checked = now;
        DWORD owner = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &owner);
        inFront = owner == GetCurrentProcessId();
    }
    return inFront && (GetAsyncKeyState(vk) & 0x8000);
}
static const std::wstring &iniPath() {
    static const std::wstring path = [] {
        wchar_t buffer[2048]{};
        GetModuleFileNameW(self, buffer, 2047);
        std::wstring p = buffer;
        return p.substr(0, p.find_last_of(L'.')) + L".ini";
    }();
    return path;
}
static std::wstring wide(const std::string &s) { return {s.begin(), s.end()}; }   // keys and values are plain ASCII
std::string settingRead(const char *key) {
    wchar_t value[512]{};
    GetPrivateProfileStringW(L"Override", wide(key).c_str(), L"", value, 512, iniPath().c_str());
    std::string out;
    for (const wchar_t *c = value; *c; ++c) out += static_cast<char>(*c);
    return out;
}
void settingWrite(const char *key, const std::string &value) {
    WritePrivateProfileStringW(L"Override", wide(key).c_str(), wide(value).c_str(), iniPath().c_str());
}

// Runs our On-Off app, unseen. It looks for a newer version, writes its number into a bit of memory we share,
// and puts it in once this game has closed. On its own thread, because starting a program can take a few frames.
static const char *news = nullptr;
static std::atomic<bool> checking = false;
static DWORD WINAPI runUpdater(void *) {
    const std::wstring folder = iniPath().substr(0, iniPath().find_last_of(L'\\')), app = folder + L"\\OVERRIDE On-Off.exe";
    std::wstring line = L"\"" + app + L"\" autoupdate --game \"" + folder + L"\" --until " + std::to_wstring(GetCurrentProcessId());
    STARTUPINFOW start{sizeof start};
    PROCESS_INFORMATION made{};
    // The game's launcher may end everything the game started, so step out of its group where that's allowed.
    for (DWORD flags : {CREATE_BREAKAWAY_FROM_JOB, 0})
        if (CreateProcessW(app.c_str(), line.data(), nullptr, nullptr, FALSE, flags, nullptr, folder.c_str(), &start, &made)) {
            WaitForSingleObject(made.hProcess, INFINITE);      // it only stays when it has something to install
            CloseHandle(made.hThread); CloseHandle(made.hProcess);
            break;
        }
    checking = false;
    return 0;
}
void checkForUpdate() {
    static ULONGLONG next = 0;
    if (GetTickCount64() < next || checking.exchange(true)) return;
    next = GetTickCount64() + 120000;          // GitHub allows 60 looks an hour
    if (!news) {
        const std::wstring name = L"OVERRIDE update " + std::to_wstring(GetCurrentProcessId());
        if (HANDLE shared = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, 32, name.c_str()))
            news = static_cast<const char *>(MapViewOfFile(shared, FILE_MAP_READ, 0, 0, 32));
    }
    if (HANDLE thread = CreateThread(nullptr, 0, runUpdater, nullptr, 0, nullptr)) CloseHandle(thread);
    else checking = false;
}
std::string updateReady() { return news && news[0] ? std::string(news, strnlen(news, 31)) : std::string(); }

using Byte = unsigned char;
// Pattern bytes, -1 matches anything. First byte must be fixed.
template <size_t N> static const Byte *find(const Byte *at, size_t size, const int (&pattern)[N]) {
    for (const Byte *end = at + size - N; size >= N && at <= end; ++at) {
        at = static_cast<const Byte *>(memchr(at, pattern[0], end - at + 1));
        if (!at) return nullptr;
        size_t i = 1;
        while (i < N && (pattern[i] < 0 || at[i] == pattern[i])) ++i;
        if (i == N) return at;
    }
    return nullptr;
}
// The table of running game scripts, found through the code that looks scripts up by name.
static const Byte *programTable() {
    const auto *base = reinterpret_cast<const Byte *>(GetModuleHandleW(nullptr));
    const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS *>(base + reinterpret_cast<const IMAGE_DOS_HEADER *>(base)->e_lfanew);
    const auto *section = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
        if (!(section->Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        const Byte *hit = find(base + section->VirtualAddress, section->Misc.VirtualSize,
                               {0x0F, 0xB6, 0xC9, 0x48, 0x8B, 0x9C, 0xC8, 0xD8, 0x00, 0x00, 0x00, 0x39, 0x7B, 0x58});
        if (hit && hit[-18] == 0x48 && hit[-17] == 0x8D && hit[-16] == 0x05) return hit - 11 + *reinterpret_cast<const int *>(hit - 15);
    }
    return nullptr;
}
// The shop script deletes online cars unless one global is set. Its number changes with every game update,
// so read it out of the script itself. Byte pattern from ScriptHookVDotNet Enhanced (zlib licence).
static int findSwitch(const Byte *table) {
    if (!table) return -1;
    __try {
        constexpr unsigned shop = joaat("shop_controller");
        int steps = 0;
        for (int i = table[1 + (shop & 31)]; i && i < 176 && steps++ < 176; i = table[0x21 + i]) {
            const Byte *script = *reinterpret_cast<const Byte *const *>(table + 0xD8 + i * 8);
            if (!script || *reinterpret_cast<const unsigned *>(script + 0x58) != shop) continue;
            const auto *pages = *reinterpret_cast<const Byte *const *const *>(script + 0x10);
            const int length = *reinterpret_cast<const int *>(script + 0x1C);
            for (int page = 0; page * 0x4000 < length; ++page) {
                const int left = length - page * 0x4000;
                if (const Byte *hit = find(pages[page], left < 0x4000 ? left : 0x4000,
                        {0x2D, -1, -1, -1, -1, 0x2C, -1, -1, -1, 0x56, -1, -1, 0x71, 0x2E, -1, -1, 0x62}))
                    return *reinterpret_cast<const int *>(hit + 17) & 0xFFFFFF;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return -1;
}
bool allowOnlineCars() {
    static int id = -1;
    static ULONGLONG retry = 0;
    if (id < 0 && GetTickCount64() >= retry) {
        retry = GetTickCount64() + 5000;
        static const Byte *const table = programTable();
        id = findSwitch(table);
        settingWrite("OnlineCarSwitch", std::to_string(id));        // so a problem can be seen from outside the game
    }
    auto *value = id < 0 ? nullptr : getGlobalPtr(id);
    if (value) *reinterpret_cast<int *>(value) = 1;
    return value != nullptr;
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) { self = module; DisableThreadLibraryCalls(module); scriptRegister(module, scriptMain); }
    else if (reason == DLL_PROCESS_DETACH) scriptUnregister(module);
    return TRUE;
}
