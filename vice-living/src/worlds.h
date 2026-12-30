// worlds.h: homes, businesses and all the rest for one save only (v1.27, issue #47). Until you switch it on, every save shares one world, as before.
#pragma once
#include <string>
namespace worlds {
std::wstring dir();       // where what's yours is kept: ViceLiving\ or ViceLiving\worlds\<id>\ (the lists that come with the mod stay in util::dataDir())
void begin();             // before anything of yours is read
void tick(double now);    // the main loop, every frame
void heard(const std::string& state, const std::string& payload, int generation);  // the phone script: what the save you're in says
bool afresh();           // the mods start again from their files, as they are then (false: this ViceHook can't: at the next start of the game)
bool changing();          // the mods are about to start afresh in another world: nothing of yours is put into this one any more
std::string json();       // for the phone's page
std::string request(const std::string& act, const std::string& arg);  // from the phone: "own|new", "own|copy", "own|back", "shared|"
std::string lab(const std::string& sub, const std::string& arg);
}  // namespace worlds
