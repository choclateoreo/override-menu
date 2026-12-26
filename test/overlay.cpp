// Recreates the Epic overlay clash: the Windows DirectInput8Create is patched to jump back into our dinput8.dll.
// Usage: overlay.exe <path to our dinput8.dll>
#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <dinput.h>
#include <cstdio>
#include <cstring>
using Create = HRESULT(WINAPI *)(HINSTANCE, DWORD, REFIID, void **, IUnknown *);
static Create ours;
static HRESULT WINAPI overlay(HINSTANCE h, DWORD v, REFIID r, void **o, IUnknown *u) { return ours(h, v, r, o, u); }
int main(int, char **argv) {
    wchar_t path[MAX_PATH]; GetSystemDirectoryW(path, MAX_PATH); wcscat_s(path, L"\\dinput8.dll");
    auto *real = reinterpret_cast<unsigned char *>(GetProcAddress(LoadLibraryW(path), "DirectInput8Create"));
    ours = reinterpret_cast<Create>(GetProcAddress(LoadLibraryA(argv[1]), "DirectInput8Create"));
    if (!real || !ours || reinterpret_cast<void *>(ours) == real) return puts("setup failed"), 2;
    DWORD was; VirtualProtect(real, 14, PAGE_EXECUTE_READWRITE, &was);
    const unsigned char jump[6] = {0xFF, 0x25}; void *to = reinterpret_cast<void *>(&overlay);
    memcpy(real, jump, 6); memcpy(real + 6, &to, 8);
    for (int wide = 0; wide < 2; ++wide) {
        IDirectInput8W *input = nullptr; IDirectInputDevice8W *keyboard = nullptr;
        const HRESULT hr = ours(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION, wide ? IID_IDirectInput8W : IID_IDirectInput8A, reinterpret_cast<void **>(&input), nullptr);
        const HRESULT kb = SUCCEEDED(hr) ? input->CreateDevice(GUID_SysKeyboard, &keyboard, nullptr) : E_FAIL;
        printf("%s create %08lx keyboard %08lx\n", wide ? "wide" : "ansi", hr, kb);
        if (FAILED(hr) || FAILED(kb)) return 1;
    }
    puts("ok");
}
