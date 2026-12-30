// The game's own button prompts for what our homes offer (v1.27, a player's wish): bottom right, in the game's look, with the
// button of the device in use. Where they can't be had, or by choice, our own bar (bar.h).
#pragma once
#include <string>
namespace prompts {
// Every frame there is something to do here; true: the game shows it, draw no bar. tap: E / D-pad right; second: R / X (and hold E).
bool show(const std::string& tap, const std::string& second, double now);
void tick(double now);       // after everything that may have shown one: takes it away
bool own();                  // the game's own are being used
bool names();                // things you can see get their name in the world too
bool faded();                // gone after a few seconds, by choice: the name goes too
bool secondNow();            // R / X does something right now
bool secondHeld();           // ...that costs money: R / X has to be held for it (a press is also reload, or jump)
void heard(const std::string& state, const std::string& why);  // the script (scripts\vice_living_phone.luau)
std::string nextStyle();     // Real Estate's two rows
std::string fadeOnOff();
std::string json();
std::string lab(const std::string& sub);
}  // namespace prompts
