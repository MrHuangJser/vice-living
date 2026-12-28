// owed.h: money on its way to you (v1.24). Paying waits its turn behind whatever else is being done, and the mods can be reloaded or the game
// closed meanwhile: what is due is written down together with what it's for, and paid the next time when it wasn't.
#pragma once
#include "kerosene.h"
#include "parts.h"
#include <atomic>
#include <cstdint>
#include <functional>
#include <string>

namespace homes { std::string payBack(int64_t amount); std::string moneyText(int64_t v); }
namespace phone { void touch(); }
struct Owed {
    util::Ini& ini;
    void (*save)();
    std::atomic<int> going{0};
    Owed(util::Ini& i, void (*s)()) : ini(i), save(s) {}
    int64_t sum() { return _atoi64(ini.get("owed", "0").c_str()); }
    void add(int64_t v) { ini.set("owed", sum() + v > 0 ? std::to_string(sum() + v) : ""); }  // not saved yet: with what it's for, in one go
    // Paid now, after add() and save(). THEN: what to say, with where it went.
    void pay(const char* label, int64_t v, const std::function<void(const std::string& where)>& then) {
        jobs::post(label, [this, v, then, mark = parts::counted(going)] {
            const std::string where = v > 0 ? homes::payBack(v) : std::string();
            if (v > 0) add(-v), save();
            then(where);
            phone::touch();
        });
    }
    void look() {  // now and then: what was cut short
        const int64_t v = sum();
        if (v <= 0 || going > 0) return;
        util::log("owed: %lld still to be paid", (long long)v);
        pay("still owed", v, [v](const std::string& where) { util::notify("%s was still on its way to you: it's there now, %s", homes::moneyText(v).c_str(), where.c_str()); });
    }
};
