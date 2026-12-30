#pragma once
#include <string>
// (v1.28, issue 49) Button events for controllers the loader sends none for. The prompts in the world, Rearrange House and the fitting room
// listen to ViceHook's key events; a PlayStation or Switch pad reaches our own reader and the game itself, but often not ViceHook.
namespace padkeys {
void heard(unsigned long vk);     // any thread: ViceHook sent this one itself
void tick(double now);      // script thread, before the prompts
bool held(unsigned bits);   // these buttons are down now, by our own reader or the game (XInput's bits)
std::string lab(const std::string& sub, const std::string& arg);
}
