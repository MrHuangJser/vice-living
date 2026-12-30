// Vice Living - the game's own button prompts (v1.27). The game has a small definition for each button's prompt, among them ones
// for E / D-pad right and R / X that show in the corner and belong to the player. VISE can give them words of our own, so
// scripts\vice_living_phone.luau makes the two, and we tell it what they say. The game draws them, knows the button's picture for
// the pad or the keyboard, and hides them when it hides its own.
#include "prompts.h"
#include "kerosene.h"
#include "lang.h"
#include <atomic>

namespace bank { bool send(const char* name, const std::string& json); }  // to the scripts
namespace phone { std::string js(const std::string& s); void touch(); }

namespace prompts {
namespace {
enum Style { kGame, kNames, kBar };
int g_style = kGame;
bool g_fade = false, g_loaded = false;
std::string g_state;                 // "ok": they're on the screen; "none": this VISE can't
double g_waiting = 0, g_shownAt = -100, g_sentAt = -100, g_since = 0;  // g_waiting: since when we wait for the script's answer (0: we don't)
std::string g_tap, g_second, g_sent;  // what they should say now, and what we've sent
std::atomic<bool> g_secondNow{false}, g_secondHeld{false};
constexpr double kFadeAfter = 7.0;

std::wstring path() { return util::dataDir() + L"prompts.ini"; }  // (for all saves, like the language)
void load() {
    if (g_loaded) return;
    g_loaded = true;
    util::Ini ini;
    ini.load(path());
    g_style = std::clamp(ini.geti("style", kGame), 0, 2), g_fade = ini.geti("fade", 0) == 1;
}
void save() {
    util::Ini ini;
    ini.seti("style", g_style), ini.seti("fade", g_fade ? 1 : 0);
    ini.save(path(), "# Vice Living's button prompts. style: 0 the game's own, 1 the game's own and the things' names, 2 our bar; fade: 1 they go after a few seconds\n");
}
// The game's font has the letters of the game's own language: with an English game, Russian, Chinese and Arabic come out empty.
bool drawable(const std::string& s) {
    for (size_t i = 0; i < s.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c >= 0xC8 && c != 0xE2) return false;  // from U+0200 up, but for the dashes and quotes (U+2000...)
    }
    return true;
}
void tell(const std::string& tap, const std::string& second, double now) {
    const std::string j = "{\"v\":1,\"a\":" + phone::js(tap) + ",\"b\":" + phone::js(second) + "}";
    if (j == g_sent && (now - g_sentAt < 1.0 || (tap.empty() && second.empty()))) return;  // (while they're on: once a second, the script takes them away without)
    if (!bank::send("vice_living.prompt", j)) return;
    g_sent = j, g_sentAt = now;
    if (g_waiting <= 0) g_waiting = now;
}
}  // namespace

bool own() { load(); return g_style != kBar && g_state == "ok" && (g_waiting <= 0 || util::now() - g_waiting < 3.0); }
bool names() { load(); return g_style != kGame || !own(); }
bool faded() { load(); return g_fade && own() && util::now() - g_shownAt < 0.5 && util::now() - g_since > kFadeAfter; }
bool secondNow() { return g_secondNow; }
bool secondHeld() { return g_secondHeld; }

bool show(const std::string& tap, const std::string& second, double now) {
    load();
    if (g_style == kBar) return false;
    // (what costs money, writes over an outfit or packs a camp away: a press is also reload, or jump)
    const bool spends = second.find('$') != std::string::npos || second == "Buy it" || second.rfind("Save over", 0) == 0 || second == "Pack up the camp";
    const std::string a = lang::show(tap), b = (spends ? lang::show("Hold") + ": " : std::string()) + lang::show(second);
    if (!drawable(a) || !drawable(b) || a.size() > 200 || b.size() > 200) return false;
    if (a != g_tap || b != g_second || now - g_shownAt > 0.5) g_since = now;
    g_tap = a, g_second = b, g_shownAt = now;
    const bool gone = g_fade && now - g_since > kFadeAfter;
    tell(gone ? "" : a, gone ? "" : b, now);
    // Until the script has said that it can (or if it no longer answers): our bar
    const bool on = own();
    g_secondNow = on && !second.empty(), g_secondHeld = on && spends;
    return on;
}
void tick(double now) {
    if (now - g_shownAt < 0.15 || g_shownAt < 0) return;
    g_secondNow = false, g_secondHeld = false;
    tell("", "", now);
}
void heard(const std::string& state, const std::string& why) {
    if (state != g_state) util::log("prompts: the game's own: %s%s", state.c_str(), why.empty() ? "" : (" (" + why + ")").c_str());
    g_state = state, g_waiting = 0;
}
std::string nextStyle() {
    load();
    g_style = (g_style + 1) % 3, save(), phone::touch();
    return g_style == kGame ? "Button prompts look like the game's own" : g_style == kNames ? "Button prompts like the game's own, with the names of things" : "Button prompts in a bar, with the names of things";
}
std::string fadeOnOff() {
    load();
    g_fade = !g_fade, save(), phone::touch();
    return g_fade ? "Button prompts go away after a few seconds" : "Button prompts stay while there's something to do";
}
std::string json() { load(); return util::fmt("{\"style\":%d,\"fade\":%s}", g_style, g_fade ? "true" : "false"); }
std::string lab(const std::string& sub) {
    if (sub == "style") return nextStyle();
    if (sub == "fade") return fadeOnOff();
    return util::fmt("style %d, fade %d, the script says %s, waiting %.1f s; [%s] [%s] R %s", g_style, int(g_fade), g_state.empty() ? "nothing" : g_state.c_str(), g_waiting > 0 ? util::now() - g_waiting : 0.0, g_tap.c_str(), g_second.c_str(), g_secondNow ? "on" : "off");
}
}  // namespace prompts
