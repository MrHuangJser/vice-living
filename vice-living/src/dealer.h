// dealer.h: the dealer career and dirty money (v1.28). What the rest of the mod asks of it.
#pragma once
#include "kerosene.h"
#include <functional>
#include <string>
#include <vector>

namespace dealer {
// Dirty money. WHERE, in what's told: "dirty money", or where it went when there's no such thing (config.ini: dirty_money)
void earn(const char* label, int64_t v, const std::function<void(const std::string& where)>& then);
std::string cantAfford(int64_t price);         // for what the Underworld sells: dirty money goes first
bool charge(int64_t price, std::string* how, int64_t* clean = nullptr);  // jobs only
void midnight(std::vector<std::string>* news);
int seized(int percent, int64_t* dirty);       // an arrest: every bag on you, and that share of the dirty money. How many bags
// For burglary.cpp
std::string fence();                           // what you carried out of a house goes to somebody at a garage. What to say
bool found(int good);                          // a bag of the goods into your pocket; false: no room, or no dealing here
// Selling
void tick(double now);
bool spot(const Vector3& me, Vector3* at, std::string* label, std::string* tap, std::string* hold);
void use(bool hold);
bool isThem(const Entity& e);
std::string phoneJson();
std::string phoneAct(const std::string& act, const std::string& id);
std::string lab(const std::string& sub, const std::string& arg);
}  // namespace dealer
