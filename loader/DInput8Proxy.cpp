#include <windows.h>
#include <unknwn.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include "StartupBoundary.h"
#include <mutex>
using SimpleFn = HRESULT(WINAPI *)();
namespace {
HMODULE g_real{};
std::once_flag g_once;
void LoadReal() noexcept {
    try {
        std::call_once(g_once, [] {
            wchar_t path[MAX_PATH]{};
            const auto length = GetSystemDirectoryW(path, MAX_PATH);
            if (scripthookv_ce::loader::DllPath(path, length, L"dinput8.dll", false))
                g_real = LoadLibraryW(path);
        });
    } catch (...) {
        OutputDebugStringA("ScriptHookV CE DirectInput system proxy initialization failed\n");
    }
}
} // namespace
// Changed for OVERRIDE: the Epic overlay hooks DirectInput8Create in both this file and the Windows one, and sends
// each back to the other, forever. So never call the Windows one: make the same object through its class factory.
extern "C" HRESULT WINAPI DirectInput8Create(HINSTANCE h, DWORD v, REFIID r, LPVOID *o, LPUNKNOWN u) {
    if (!o)
        return E_POINTER;
    *o = nullptr;
    LoadReal();
    using ClassObjectFn = HRESULT(WINAPI *)(REFCLSID, REFIID, LPVOID *);
    auto getClass = g_real ? (ClassObjectFn)GetProcAddress(g_real, "DllGetClassObject") : nullptr;
    if (!getClass)
        return E_FAIL;
    IClassFactory *factory = nullptr;
    HRESULT result = getClass(CLSID_DirectInput8, IID_IClassFactory, reinterpret_cast<void **>(&factory));
    if (FAILED(result))
        return result;
    result = factory->CreateInstance(u, r, o);
    factory->Release();
    if (FAILED(result) || u)
        return result; // with an outer object the caller initializes, as DirectInput8Create documents
    // Initialize sits in the same place in the A and W versions.
    auto *input = static_cast<IDirectInput8W *>(*o);
    result = input->Initialize(h, v);
    if (FAILED(result)) {
        input->Release();
        *o = nullptr;
    }
    return result;
}
extern "C" HRESULT WINAPI DllCanUnloadNow() {
    LoadReal();
    auto f = g_real ? (SimpleFn)GetProcAddress(g_real, "DllCanUnloadNow") : nullptr;
    return f ? f() : S_FALSE;
}
extern "C" HRESULT WINAPI DllGetClassObject(REFCLSID c, REFIID r, LPVOID *o) {
    LoadReal();
    using F = HRESULT(WINAPI *)(REFCLSID, REFIID, LPVOID *);
    auto f = g_real ? (F)GetProcAddress(g_real, "DllGetClassObject") : nullptr;
    return f ? f(c, r, o) : E_NOINTERFACE;
}
extern "C" HRESULT WINAPI DllRegisterServer() {
    LoadReal();
    auto f = g_real ? (SimpleFn)GetProcAddress(g_real, "DllRegisterServer") : nullptr;
    return f ? f() : E_FAIL;
}
extern "C" HRESULT WINAPI DllUnregisterServer() {
    LoadReal();
    auto f = g_real ? (SimpleFn)GetProcAddress(g_real, "DllUnregisterServer") : nullptr;
    return f ? f() : E_FAIL;
}
// Load the runtime beside the executable; ASI discovery belongs to the runtime.
namespace {
DWORD WINAPI Bootstrap(void *) noexcept {
    wchar_t path[MAX_PATH]{};
    const auto length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!scripthookv_ce::loader::DllPath(path, length, L"ScriptHookV.dll", true)) {
        OutputDebugStringA("ScriptHookV CE bootstrap rejected incomplete executable path\n");
        return ERROR_BAD_PATHNAME;
    }
    return LoadLibraryW(path) ? ERROR_SUCCESS : ERROR_MOD_NOT_FOUND;
}
} // namespace
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        HANDLE worker = CreateThread(nullptr, 0, Bootstrap, nullptr, 0, nullptr);
        if (worker)
            CloseHandle(worker);
    }
    return TRUE;
}
