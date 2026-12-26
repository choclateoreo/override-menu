// A stand-in for the game: starts the updater the way the menu does, plays for a few seconds, then closes.
#include <windows.h>
#include "../src/hook.h"
void startUpdater();
void scriptMain() {}
void scriptRegister(HINSTANCE__ *, void (*)()) {}
void scriptUnregister(HINSTANCE__ *) {}
unsigned long long *getGlobalPtr(int) { return nullptr; }
int main() { startUpdater(); startUpdater(); Sleep(8000); }
