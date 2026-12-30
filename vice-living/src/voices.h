// voices.h: the game's own lines, said by Jason, Lucia or whoever stands there (v1.28).
#pragma once
#include "kerosene.h"

namespace voices {
enum class When { Home, Together, Greet, Hug, Ask, Sofa, Morning, Woken };
enum class Call { Goods, Work, Busy, Missed };  // Dook on the phone: you ordered, you took a run, you called too early, you missed them
void tick(double now);
bool about(When w, const Ped& them);  // the line for this moment, them answering or speaking first; false: nobody says anything (show words instead)
void call(Call c);                    // a moment after it: what he was recorded saying, nothing written for him
void woke();                          // you just got up in the morning, in a home of yours
bool quiet(bool hug = false);         // no room for it now: a mission, a talk, the phone, police
bool on();                            // "Voices at Home" in Settings
std::string flip();
std::string lab(const std::string& sub, const std::string& arg);  // voice try NAME | say NAME [me|partner] | here | moment N | names | off
}  // namespace voices
