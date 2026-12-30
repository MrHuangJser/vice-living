// Homes from another mod (v1.28): VI Interiors for Windows (CrumbleCode, GPL) opens more than 200 buildings and tells other mods about them
// through functions anyone may call. Nothing of that mod is in here: without it, none of this does anything.
#pragma once
#include <string>
namespace vihomes {
bool here(const std::string& name);              // that mod runs, and has this building (asked at most every 2 s)
void keep(const std::string& name, bool yours);  // yours: none of its people at home and the door unlocked; or as that mod has it. Call it now and then
std::string lab(const std::string& sub, const std::string& arg);  // vi | vi list | vi here | vi away N|NAME 0/1 | vi lock N | vi unlock N | vi people N
}
