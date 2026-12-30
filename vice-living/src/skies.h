// skies.h (v1.28): livelier weather. The game has every kind of it, and most days show two or three. Now and then a front comes through: a
// storm that builds up, breaks and clears, a shower, a wet evening, fog before sunrise, a windy day. Then the game's own weather is back.
// What depends on it asks here: fewer people buy on a wet corner, and rain covers the noise in somebody else's house.
#pragma once
#include <string>

namespace skies {
void tick(double now);
bool wet();       // it's raining
bool thunder();   // a storm of ours is right above
std::string act(const std::string& id);  // the phone: now and then, often, never
std::string json();
std::string lab(const std::string& sub, const std::string& arg);
}  // namespace skies
