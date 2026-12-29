// screens.cpp: televisions, arcade machines and jukeboxes that run (v1.25)
#pragma once
#include "kerosene.h"
#include <string>
#include <vector>

namespace screens {
struct Want { Entity e{}; uint64_t key = 0; int channel = 0; float size = 1; };  // this one is on, and shows that (1 and up); size: a piece made larger or smaller
int channels(uint64_t key);            // how many things it can show; 0: not one we know
std::string channelName(uint64_t key, int channel);
std::string kindName(uint64_t key);    // "TV" or "Arcade machine"
float middle(uint64_t key);            // how high its screen is above the thing itself
Entity heldFor(uint64_t key, const Vector3& at);  // the one there that has a picture on now
void tick(const std::vector<Want>& on, double now);  // once a second: a picture on each of these, none on any other
void away();                           // all of them gone
std::string lab(const std::string& arg);  // "[R]": the screens of the game near you | try MODEL [SIZE] | glass
}  // namespace screens
