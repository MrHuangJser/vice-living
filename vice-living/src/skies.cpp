// skies.cpp (v1.28): see skies.h. How the game takes its weather call is from Kerosene's notes (MIT, weather.cpp): (hash, now, persist, over
// time, seconds, flags, 0). Over time is what we use: a slow change. Once it's complete the game HOLDS that weather (seen 30 Dec: its cycle
// stops), so the way back is ours to make: over to the weather it had before, then handed to its cycle there (release(), also Kerosene's
// finding). Never during a mission, and never when something else (another mod, a story part) holds the weather.
#include "skies.h"

#include <algorithm>
#include <random>
#include <string>
#include <vector>

#include "config.h"
#include "kerosene.h"
#include "parts.h"
#include "story.h"
#include "worlds.h"

namespace homes { void flicker(int secs); std::string homeHereId(); }  // the lamps blink, and stay out that long
namespace bank { void tell(const std::string& from, const std::string& plain, const std::string& text, bool first = false); }
namespace phone { void touch(); }

namespace skies {
namespace {
constexpr uint64_t kSet = 0x01F6A4A5A6E8B0E5ull, kForced = 0x0A2C87B322A9F541ull;
struct Phase { const char* type; float secs, over, wind, flash; };  // how long, how slowly it comes, the wind (-1: the weather's), seconds between flashes
struct Front { const char *id, *name, *note; int from, to; int often; std::vector<Phase> phases; };  // hours it may begin in
const std::vector<Front>& fronts() {
    static const std::vector<Front> v = {
        {"storm", "A Thunderstorm", "A thunderstorm is building up. It'll be here in a minute or two", 12, 23, 4,
         {{"am_convection", 100, 45, 6, 0}, {"am_thunder", 70, 30, 8, 16}, {"am_thunder_lightning", 190, 25, 10, 9}, {"am_heavyrain", 90, 25, 7, 0}, {"am_shower", 70, 30, 4, 0}, {"am_misty", 80, 40, -1, 0}}},
        {"shower", "A Shower", "", 8, 21, 5, {{"am_mixed_heavy", 60, 40, 4, 0}, {"am_shower", 140, 25, 4, 0}, {"am_scattered_clouds", 90, 40, 2, 0}}},
        {"downpour", "A Downpour", "", 9, 24, 2, {{"am_overcast", 80, 45, 5, 0}, {"am_heavyshowera", 150, 25, 7, 0}, {"am_drizzle", 70, 30, 3, 0}, {"am_mixed", 70, 40, -1, 0}}},
        {"evening", "A Wet Evening", "", 17, 26, 3, {{"am_overcast_light", 60, 45, -1, 0}, {"am_drizzle", 90, 35, 2, 0}, {"am_rain", 210, 30, 4, 0}, {"am_drizzle", 80, 35, 2, 0}}},
        {"fog", "Fog", "", 2, 7, 4, {{"am_patchymist", 70, 45, 0, 0}, {"am_fog", 200, 60, 0, 0}, {"am_misty", 90, 60, -1, 0}}},
        {"wind", "A Windy Day", "", 9, 19, 2, {{"am_mixed", 60, 40, 7, 0}, {"am_mixed_heavy", 200, 40, 10, 0}, {"am_scattered_clouds", 70, 40, 5, 0}}},
    };
    return v;
}
util::Ini g_ini;
const char* const kIniText = "Vice Living: the weather (often: 0 never, 1 now and then, 2 often)";
bool g_read = false;
std::mt19937 g_rng{std::random_device{}()};
struct Now { int front = -1, phase = -1; double until = 0, flash = 0, blink = 0; uint32_t own = 0; bool dark = false, last = false; } g;  // own: the game's own weather, from before
struct Named { const char* id; const char* label; int group; };
namespace names {
using Type = Named;
#include "weather_types.inc"  // kTypes: every weather of the game (Kerosene)
}
bool rainy(uint32_t h) {
    static const std::vector<uint32_t> v = [] {
        std::vector<uint32_t> r;
        for (const Named& t : names::kTypes) { const std::string s = t.id; for (const char* w : {"rain", "drizzle", "thunder", "shower", "storm", "tropical", "hurricane"}) if (s.find(w) != std::string::npos && s.find("sand") == std::string::npos) { r.push_back(util::joaat(t.id)); break; } }
        return r;
    }();
    return h && std::find(v.begin(), v.end(), h) != v.end();
}
bool ofOurs(uint32_t h) { for (const Front& f : fronts()) for (const Phase& p : f.phases) if (util::joaat(p.type) == h) return true; return false; }
double g_next = 0;  // when the next one may begin
double g_again = 0;  // a weather of ours that was still on its way when the mods stopped: looked at once more when it has come

std::wstring path() { return util::dataDir() + L"skies.ini"; }
int often() { return std::clamp(g_ini.geti("often", 1), 0, 2); }  // 0 never, 1 now and then, 2 often
float some(float a, float b) { return std::uniform_real_distribution<float>(a, b)(g_rng); }
void later() { g_next = util::now() + (often() == 2 ? some(420, 900) : some(1500, 3000)); }
uint32_t held() {  // a weather somebody holds on to: a mission, another mod
    if (!game::nativeOk(kForced)) return 0;
    uint32_t persist = 0, other = 0;
    vh::invoke<void>(kForced, &persist, &other);
    return persist;
}
void to(uint32_t type, float seconds) { if (game::nativeOk(kSet)) vh::invoke<void>(kSet, type, 0, 0, 1, seconds, 0, 0); }
void release(uint32_t own) {  // nothing held any more: the game's cycle goes on from the weather it had
    MISC::CLEAR_OVERRIDE_WEATHER();
    MISC::CLEAR_WEATHER_TYPE_PERSIST();
    MISC::SET_WIND_SPEED(-1.f);
    if (!game::nativeOk(kSet)) return;
    if (own) vh::invoke<void>(kSet, own, 1, 0, 0, 0.f, 0, 0);
    if (const uint32_t n = MISC::GET_NEXT_WEATHER_TYPE_HASH_NAME(); held() && n) vh::invoke<void>(kSet, n, 1, 0, 0, 0.f, 0, 0);
    if (held()) {  // its own one isn't in the cycle either: any that is
        MISC::SET_RANDOM_WEATHER_TYPE(FALSE, FALSE);
        if (const uint32_t n = MISC::GET_NEXT_WEATHER_TYPE_HASH_NAME()) vh::invoke<void>(kSet, n, 1, 0, 0, 0.f, 0, 0);
    }
}
void mark(uint32_t own) { g_ini.set("own", own ? util::fmt("%u", own) : ""), g_ini.save(path(), kIniText); }  // what to go back to, should the game stop or the mods reload meanwhile
void clear(const char* why, bool ours = true) {  // ours = false: somebody else holds it now, so it's theirs
    if (g.front < 0) return;
    if (ours) release(g.own); else MISC::SET_WIND_SPEED(-1.f);
    util::log("skies: %s is over: %s (the game's now: 0x%08X, held 0x%08X)", fronts()[size_t(g.front)].id, why, MISC::GET_NEXT_WEATHER_TYPE_HASH_NAME(), held());
    g = {}, later(), mark(0), phone::touch();
}
void enter(int phase) {
    const Front& f = fronts()[size_t(g.front)];
    g.phase = phase;
    if (phase >= int(f.phases.size())) {  // back to what the game has by now, as slowly as the rest
        g.last = true, g.until = util::now() + 42, g.flash = 0;
        MISC::SET_WIND_SPEED(-1.f);
        to(g.own, 40.f);
        return;
    }
    const Phase& p = f.phases[size_t(phase)];
    to(util::joaat(p.type), p.over);
    if (p.wind >= 0.f) MISC::SET_WIND_SPEED(p.wind); else MISC::SET_WIND_SPEED(-1.f);
    g.until = util::now() + p.secs * some(0.8f, 1.25f), g.flash = p.flash > 0 ? util::now() + p.over + some(1, p.flash) : 0;
    util::log("skies: %s, %s over %.0f s (the game's own: 0x%08X)", f.id, p.type, p.over, g.own);
}
std::string start(int front) {
    if (front < 0 || front >= int(fronts().size())) return "no such weather";
    if (g.front >= 0) clear("another one comes");
    g = {}, g_again = 0, g.front = front, g.own = MISC::GET_NEXT_WEATHER_TYPE_HASH_NAME();
    mark(g.own), enter(0), phone::touch();
    if (*fronts()[size_t(front)].note && often() == 1) bank::tell("Weather", fronts()[size_t(front)].note, "");
    return std::string("coming: ") + fronts()[size_t(front)].name;
}
int pick(int hour) {
    std::vector<int> v;
    for (size_t k = 0; k < fronts().size(); ++k) {
        const Front& f = fronts()[k];
        if ((hour >= f.from && hour < f.to) || hour + 24 < f.to) for (int n = 0; n < f.often; ++n) v.push_back(int(k));
    }
    return v.empty() ? -1 : v[g_rng() % v.size()];
}
}  // namespace

bool wet() { return MISC::GET_RAIN_LEVEL() > 0.25f || rainy(MISC::GET_NEXT_WEATHER_TYPE_HASH_NAME()); }
bool thunder() { return g.front >= 0 && !g.last && g.phase >= 0 && fronts()[size_t(g.front)].phases[size_t(g.phase)].flash > 0; }

void tick(double now) {
    if (!g_read) g_read = true, g_ini.load(path()), later();
    static bool wasLoading = true;
    if (!parts::settled()) { wasLoading = true; return; }
    if (wasLoading) {  // another save, or the mods loaded again: a weather of ours that's still held goes back
        wasLoading = false;
        const uint32_t own = uint32_t(strtoul(g_ini.get("own", "").c_str(), nullptr, 10));
        if (own && ofOurs(held())) release(own), util::log("skies: one of ours was still on: back to the game's (0x%08X, held 0x%08X)", MISC::GET_NEXT_WEATHER_TYPE_HASH_NAME(), held());
        else if (own && g.front < 0) g_again = now + 90;  // (the game holds it only once the change is complete)
        if (own && !g_again) mark(0);
        if (g.front >= 0) MISC::CLEAR_OVERRIDE_WEATHER(), MISC::SET_WIND_SPEED(-1.f), g = {}, later(), phone::touch();
    }
    if (g.front >= 0) {
        if (story::on()) return clear("a mission");
        if (!config::may(config::Weather) || often() == 0) return clear("switched off");
        if (const uint32_t h = held(); h && h != g.own && !ofOurs(h)) return clear("something else holds the weather", false);
        if (now >= g.until) { if (g.last) return clear("it went by"); enter(g.phase + 1); }
        if (g.flash && now >= g.flash) {
            MISC::FORCE_LIGHTNING_FLASH();
            g.flash = now + some(0.5f, 1.5f) * fronts()[size_t(g.front)].phases[size_t(g.phase)].flash;
            if (now > g.blink && !homes::homeHereId().empty()) {  // at home the lights feel it, and once in a storm they may go out
                const bool out = !g.dark && g_rng() % 6 == 0;
                if (out) g.dark = true;
                g.blink = now + (out ? 90 : some(15, 40));
                homes::flicker(out ? 25 + int(g_rng() % 30) : 0);
            }
        }
        return;
    }
    if (g_again && now >= g_again) {
        if (story::on()) { g_again = now + 30; return; }
        g_again = 0;
        const uint32_t own = uint32_t(strtoul(g_ini.get("own", "").c_str(), nullptr, 10));
        if (own && ofOurs(held())) release(own), util::log("skies: one of ours had come after all: back to the game's (0x%08X)", MISC::GET_NEXT_WEATHER_TYPE_HASH_NAME());
        mark(0);
    }
    if (now < g_next || !parts::settled()) return;
    g_next = now + 30;
    if (often() == 0 || !config::may(config::Weather) || story::on() || held() || CAM::IS_SCREEN_FADED_OUT() || wet()) return;
    if (const int f = pick(CLOCK::GET_CLOCK_HOURS()); f >= 0) start(f);
}
std::string act(const std::string&) {  // the phone: never, now and then, often
    const int n = (often() + 1) % 3;
    g_ini.seti("often", n), g_ini.save(path(), kIniText), later(), phone::touch();
    return n == 0 ? "The weather stays the game's own" : n == 1 ? "Storms, showers and fog now and then" : "Storms, showers and fog often";
}
std::string json() {
    if (!g_read) return "{}";
    return util::fmt("{\"on\":%s,\"often\":%d,\"now\":\"%s\"}", config::may(config::Weather) ? "true" : "false", often(), g.front >= 0 && !g.last ? fronts()[size_t(g.front)].name : "");
}
std::string lab(const std::string& sub, const std::string& arg) {
    if (!g_read) g_read = true, g_ini.load(path()), later();
    if (sub == "start") { for (size_t k = 0; k < fronts().size(); ++k) if (arg == fronts()[k].id) return start(int(k)); return "no such weather"; }
    if (sub == "next") { if (g.front < 0) return "nothing on its way"; g.until = 0; return "the next part of it"; }
    if (sub == "stop") { clear("stopped by hand"); return "stopped"; }
    if (sub == "due") { g_next = 0; return "one may come now"; }
    if (sub == "flash") { g.flash = 0.01, g.blink = 0, g.dark = false; return "a flash"; }
    if (sub == "out") { homes::flicker(std::clamp(atoi(arg.c_str()), 0, 120)); return "the lights"; }
    if (sub == "to") { const auto f = util::split(arg, ' '); to(util::joaat(f[0].c_str()), f.size() > 1 ? float(atof(f[1].c_str())) : 10.f); return "over to " + f[0]; }  // to TYPE [SECS]: what the game makes of it
    if (sub == "often") return act("");
    return util::fmt("%s, part %d, %.0f s left, next in %.0f s, often %d; the game: 0x%08X to 0x%08X, held 0x%08X, rain %d, wind %.1f", g.front >= 0 ? fronts()[size_t(g.front)].id : "none", g.phase,
                     g.front >= 0 ? g.until - util::now() : 0., g_next - util::now(), often(), MISC::GET_PREV_WEATHER_TYPE_HASH_NAME(), MISC::GET_NEXT_WEATHER_TYPE_HASH_NAME(), held(), wet() ? 1 : 0, MISC::GET_WIND_SPEED());
}
}  // namespace skies
