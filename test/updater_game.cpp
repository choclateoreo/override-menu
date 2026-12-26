// A stand-in for the game: starts the updater the way the menu does, plays for a few seconds, then closes.
#include <windows.h>
#include <cstdio>
#include "../src/hook.h"
void checkForUpdate();
std::string updateReady();
void scriptMain() {}
void scriptRegister(HINSTANCE__ *, void (*)()) {}
void scriptUnregister(HINSTANCE__ *) {}
unsigned long long *getGlobalPtr(int) { return nullptr; }
int main() { checkForUpdate(); checkForUpdate(); Sleep(8000); puts(updateReady().c_str()); }
