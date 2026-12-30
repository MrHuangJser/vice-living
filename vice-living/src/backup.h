// backup.h: the daily copy of what's yours in Documents\Vice Living\backup, and (v1.28, issue #49) bringing one into a game folder that has nothing
#pragma once
#include <string>
namespace backup {
void bringNow();     // at the very start, before anything of yours is read: what bring() asked for
void daily();        // then today's copy
bool brought();      // this start brought one over
bool found();        // nothing is owned here, and there's a copy from before with something in it
std::string json();  // for the phone's page: "" or ,"bring":{...}
std::string bring(); // from the phone: that copy into this folder, and the mods start afresh
}
