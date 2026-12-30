// haunt.h (v1.28): the house nobody stays in. Not on the market until you've seen what else walks around Leonida: enough of the stones that fall
// from the sky, and the places people don't go to at night. Then it's there, absurdly cheap. What happens in it happens at night, only while
// you're inside, and one button on its page stops it.
#pragma once
#include "kerosene.h"
#include <string>

namespace haunt {
void tick(double now);
bool isThem(const Entity& e);
int state(const std::string& home);  // 0: any house, 1: the one, not yours yet, 2: yours, 3: yours and quiet
std::string flip();                  // the button on its page
std::string lab(const std::string& sub, const std::string& arg);
}  // namespace haunt
