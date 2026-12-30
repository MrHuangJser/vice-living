// vihomes.cpp: see vihomes.h. The functions' names and what they do are from that mod's sdk/vi_interiors.h, "may be used in any mod,
// whatever its licence". They are asked for each time: the order in which mods load isn't certain.
#include "vihomes.h"
#include "kerosene.h"
#include <windows.h>
#include <map>

namespace vihomes {
namespace {
struct Handle { unsigned long long a, b; };  // the game's own 16 bytes
struct Api {
    int(WINAPI* version)();
    int(WINAPI* count)();
    int(WINAPI* name)(int, char*, int);
    int(WINAPI* place)(int, float*);
    int(WINAPI* inside)();
    int(WINAPI* people)(int, Handle*, int);
    int(WINAPI* locked)(int);
    int(WINAPI* lock)(int);
    int(WINAPI* unlock)(int);
    int(WINAPI* away)(int, int);
};
bool find(Api& x) {
    const HMODULE m = GetModuleHandleW(L"addon-packs.asi");
    if (!m) return false;
    const auto get = [&](auto& f, const char* n) { f = reinterpret_cast<std::decay_t<decltype(f)>>(GetProcAddress(m, n)); return f != nullptr; };
    get(x.locked, "ViInteriorLocked"), get(x.lock, "ViInteriorLock"), get(x.unlock, "ViInteriorUnlock"), get(x.away, "ViInteriorPeopleAway");
    return get(x.version, "ViInteriorsApi") && get(x.count, "ViInteriorCount") && get(x.name, "ViInteriorName") && get(x.place, "ViInteriorPlace") && get(x.inside, "ViPlayerInterior") && get(x.people, "ViInteriorPeople");
}
std::string nameOf(const Api& x, int i) {
    char n[96]{};
    return x.name(i, n, sizeof n) >= 0 ? n : "";
}
int which(const Api& x, const std::string& s) {  // a number or a name
    if (!s.empty() && s.find_first_not_of("0123456789") == std::string::npos) return atoi(s.c_str());
    for (int i = 0, n = x.count(); i < n; ++i) if (nameOf(x, i) == s) return i;
    return -1;
}
// Its buildings by name: a number holds until the game stops, a name between versions too. At its first start it has none yet
const std::map<std::string, int>& names() {
    static std::map<std::string, int> s_all;
    static ULONGLONG s_at = 0;
    const ULONGLONG t = GetTickCount64();
    if (s_at && t - s_at < 2000) return s_all;
    s_at = t;
    Api x{};
    const int n = find(x) ? x.count() : 0;
    if (n == int(s_all.size())) return s_all;
    s_all.clear();
    for (int i = 0; i < n; ++i) s_all[nameOf(x, i)] = i;
    util::log("vihomes: VI Interiors has %d buildings", n);
    return s_all;
}
}  // namespace

bool here(const std::string& name) { return names().count(name) > 0; }
void keep(const std::string& name, bool yours) {
    static std::map<std::string, bool> s_empty;  // what it was told in this run
    const auto k = names().find(name);
    Api x{};
    if (k == names().end() || !find(x)) return;
    const auto was = s_empty.find(name);
    if (x.away && (was == s_empty.end() ? yours : was->second != yours)) {
        const int ok = x.away(k->second, yours ? 1 : 0);
        s_empty[name] = yours;
        util::log("vihomes: %s: %s (%d)", name.c_str(), yours ? "yours, nobody of theirs at home from now on" : "their people may come back", ok);
    }
    if (yours && x.locked && x.unlock && x.locked(k->second) == 1) util::log("vihomes: %s: unlocked (%d)", name.c_str(), x.unlock(k->second));
}

std::string lab(const std::string& sub, const std::string& arg) {
    Api x{};
    if (!find(x)) return "VI Interiors isn't here";
    const size_t gap = arg.find(' ');
    const std::string first = arg.substr(0, gap), second = gap == std::string::npos ? "" : arg.substr(gap + 1);
    if (sub == "list") {
        std::string out;
        for (int i = 0, n = x.count(); i < n; ++i) {
            float p[3]{};
            const int ok = x.place(i, p);
            out += util::fmt("%d|%s|%d|%.2f|%.2f|%.2f|%d\n", i, nameOf(x, i).c_str(), ok, p[0], p[1], p[2], x.locked ? x.locked(i) : -1);
        }
        util::writeFile(util::dataDir() + L"vi-list.txt", out);
        return util::fmt("vi: %d interiors, in vi-list.txt", x.count());
    }
    const int i = first.empty() ? x.inside() : which(x, first);
    if (sub.empty() || sub == "here") return util::fmt("vi: api %d, %d interiors, you are in %d %s", x.version(), x.count(), x.inside(), x.inside() >= 0 ? nameOf(x, x.inside()).c_str() : "(none)");
    if (i < 0 || i >= x.count()) return "vi: no such interior";
    if (sub == "away" && x.away) return util::fmt("vi: %s, people away %s: %d", nameOf(x, i).c_str(), second.c_str(), x.away(i, atoi(second.c_str())));
    if (sub == "lock" && x.lock) return util::fmt("vi: %s, lock: %d", nameOf(x, i).c_str(), x.lock(i));
    if (sub == "unlock" && x.unlock) return util::fmt("vi: %s, unlock: %d", nameOf(x, i).c_str(), x.unlock(i));
    if (sub == "people") {
        Handle h[32]{};
        return util::fmt("vi: %s, people there now: %d, locked %d", nameOf(x, i).c_str(), x.people(i, h, 32), x.locked ? x.locked(i) : -1);
    }
    return "vi | vi list | vi here | vi away N|NAME 0/1 | vi lock|unlock|people N|NAME";
}
}  // namespace vihomes
