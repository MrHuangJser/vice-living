// addons.h: add-ons (v1.26). A folder in ViceLiving\addons is one: lists and pictures only, never a program. What's in it joins the
// shops, the dealer, the listings and the designs; the phone shows each with a switch and says in plain words what couldn't be read.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace addon {
struct Folder { std::string name; std::wstring dir; };  // one that's switched on; dir ends with a backslash
struct Line { int nr = 0; std::vector<std::string> f; };  // one line of a list, cut at the |, each part trimmed
void load();                                   // before anything else reads a list
void tick(double now);
const std::vector<Folder>& on();
std::vector<Line> lines(const Folder& a, const char* file, size_t least);  // with at least that many parts; the others are named as wrong
void bad(const std::string& name, const char* file, int line, const std::string& what);  // for the phone and the log
void added(const std::string& name, const char* what, int n = 1);  // "pieces", "clothes", "outfits", "designs", "places", "cars"
std::string clean(const std::string& in, size_t most);  // plain text out of somebody else's file
bool modelName(const std::string& s);          // could that be a model's name?
int64_t price(const std::string& s);           // 1 to 10,000,000, else 0
void photo(const Folder& a, const std::string& name, const std::wstring& to);  // pictures\NAME.jpg for the phone
void model(const std::string& name, const char* file, int line, const std::string& model, bool car);  // one that has to be in the game: looked at when the game runs
bool gone(const std::string& model);           // it isn't in the game after all: not for sale
std::vector<std::string> carLines();           // as vehicles.txt has them
std::string carName(uint64_t key);  // what an add-on calls the car it sells; "": none does
int64_t carPrice(const std::string& model);    // 0: not from an add-on
std::vector<std::string> designs();            // "Folder/File" of each, without .txt
std::wstring designAt(const std::string& s);   // where that one is, without .txt
std::string phoneJson();
std::string phoneAct(const std::string& act, const std::string& id);
std::string command(const std::string& line);  // for tests

// Making one in the game (v1.26): the phone's Make an Add-on. What you add is written into its folder at once.
std::string picking();                         // the add-on you're picking things in the world for, "" when you aren't
void stopPicking();
void keep(const std::string& title, const std::string& model, const std::wstring& photo);  // into its pictures folder
int pick(const std::string& model, const std::string& label, int price);  // into its furniture.txt; how many it has now, 0: couldn't
}  // namespace addon
