// Vice Living - organized crime (v1.24): the Underworld app. What the rest of the mod asks of it.
#pragma once
#include "kerosene.h"
#include <string>
#include <vector>

namespace crime {
void midnight(std::vector<std::string>* news);        // one midnight: product, protection money, raids (Payday's own job)
void payNight();                                      // the protection money of the night, now (Payday's job, when the bills need it)
void shopOver(int biz, bool paid, bool late);         // trouble.cpp: how the word with a shop owner went
bool spot(const Vector3& me, Vector3* at, std::string* label, std::string* tap);  // the buyer's door, with the goods in your trunk
void handOver();                                      // that, or E in the middle of a hideout you cleared
bool isThem(const Entity& e);                         // somebody of ours at a hideout
bool theirGround(const Vector3& at);                  // in or right by a gang's hideout that isn't yours
bool protects(const std::string& bizId);
void ownedIds(std::vector<std::string>* out);         // "op.<hideout>", for a career from nothing
std::string mapMarks();
}  // namespace crime
