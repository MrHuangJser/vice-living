// screens.cpp: televisions, arcade machines and jukeboxes that run (v1.25). The game lights a set up by putting one of its glowing
// pictures (le_screen_...) on the glass, made at one size and scaled to fit: this does the same.
#include "screens.h"
#include "doors.h"
#include "parts.h"
#include <algorithm>
#include <map>
#include <memory>

namespace screens {
namespace {
// An object's place: +0x38 -> its transform: three rows and the position from +0x60, 16 bytes each (rows as in Kerosene's bodyshape.cpp).
constexpr uint32_t kRows = 0x60;
bool rows(uint64_t object, float (&m)[16], uint64_t* at = nullptr) {
    uint64_t t = 0;
    if (!object || !doors::peek(object + 0x38, &t, 8) || !t || !doors::peek(t + kRows, m, sizeof m)) return false;
    if (at) *at = t + kRows;
    return true;
}
// Bigger or smaller than it was made: a call without a name (found 27 Dec 2026)
void scale(const Entity& e, float size) { vh::invoke<void>(0xCC3E4B57B7CE42ABull, e, size); }
std::map<uint64_t, std::string>& names() {  // (tests: measure2\screens-names.txt, put into the mod's folder)
    static std::map<uint64_t, std::string> n;
    if (n.empty())
        for (const std::string& l : util::readLines(util::dataDir() + L"screens-names.txt"))
            if (const auto f = util::split(l, '|'); !f[0].empty()) n[util::modelKey(f[0])] = f[0];
    return n;
}
// Where a set's glass is, seen from the thing itself: x to its right, z up, metres. Its front is its -Y; how far out the glass is, a line
// from the front finds. w: how wide the picture is.
struct Set { const char* model; float x, z, w; int kind; };  // kind 0: a television, 1: an arcade machine, 2: the old set with its own small pictures, 3: an old one, as wide as it was then
const Set kSets[] = {
    {"prop_am_tv_01a", 0, 0.255f, 0.55f, 0}, {"prop_am_tv_01b", 0, -0.03f, 0.55f, 0},
    {"prop_am_tv_02a", 0, 0.31f, 0.74f, 0},  {"prop_am_tv_02c", 0, 0.005f, 0.74f, 0},
    {"prop_am_tv_03a", 0, 0.385f, 0.98f, 0}, {"prop_am_tv_03b", 0, -0.005f, 0.98f, 0},
    {"prop_am_tv_04a", 0, 0.42f, 1.22f, 0},  {"prop_am_tv_04b", 0, 0.f, 1.22f, 0},
    {"prop_am_tv_05a", 0, 0.f, 2.20f, 0},    {"prop_am_tv_10a", 0, 0.58f, 1.66f, 0},
    {"prop_am_tv_11a", 0, 0.005f, 2.90f, 0}, {"prop_am_tv_07a", -0.055f, 0.195f, 0.34f, 2},
    {"prop_am_tv_02b", 0, -0.52f, 0.74f, 0}, {"prop_am_tv_02d", 0, -0.05f, 0.74f, 0}, {"prop_am_tv_09a", 0, -0.52f, 0.74f, 0},  // (hanging, tilted down)
    {"prop_am_tv_08a", 0, -0.034f, 0.76f, 0}, {"prop_am_tv_08b", 0, -0.034f, 0.76f, 0},
    {"prop_am_tv_06a", 0, 0.33f, 0.58f, 3}, {"prop_am_tv_06b", 0, 0.34f, 0.80f, 0},
    {"prop_am_arcade_game_01a", 0, 1.28f, 0.50f, 1}, {"prop_am_arcade_game_02a", 0, 1.28f, 0.50f, 1},
    {"prop_am_arcade_game_03a", 0, 1.28f, 0.50f, 1}, {"prop_am_arcade_game_01b", 0, 1.28f, 0.50f, 1},  // (04a always shows its own game)
};
struct Channel { const char* name; std::vector<const char*> pics; float w; };  // one picture after the other; w: as wide as they're made
const std::vector<Channel>& channelsOf(int kind) {
    static const std::vector<Channel> all[] = {
        {{"Channel 1", {"le_screen_tv_16x9_01a"}, 0.54f}, {"Channel 2", {"le_screen_tv_16x9_02a"}, 0.54f}, {"Channel 3", {"le_screen_tv_16x9_03a"}, 0.54f},
         {"Basketball", {"le_screen_b_int_igm_2_basketball_02a", "le_screen_b_int_igm_2_basketball_03a", "le_screen_b_int_igm_2_basketball_04a", "le_screen_b_int_igm_2_basketball_01a"}, 0.54f},
         {"The Doctor", {"le_screen_b_int_igm_2_thedoctor_tv_01a"}, 0.54f},
         {"Commercials", {"le_screen_b_csr_ubermacht_tv_16x9_01a", "le_screen_b_shoe_podium_tv_16x9_01a", "le_screen_b_deli_mama_citas_tv_01a", "le_screen_b_techpoint_01", "le_screen_b_csr_ubermacht_tv_16x9_02a",
                          "le_screen_b_modshop_whisler_tv_16x9_01a", "le_screen_b_gym_zenith_tv_16x9_02a"}, 0.54f},
         {"Video game", {"le_screen_videogame_tv_16x9_01a"}, 0.54f}, {"Another game", {"le_screen_videogame_tv_16x9_02a"}, 0.54f},
         {"DVD", {"le_screen_dvd_16x9_01a"}, 0.54f}, {"Static", {"le_screen_static_16x9_01a"}, 0.54f}},
        {{"Street Trash", {"le_screen_b_arcade_street_trash_01a"}, 0.50f}, {"Hunting", {"le_screen_b_arcade_hunting_01a"}, 0.50f}, {"Faile", {"le_screen_b_arcade_faile_01a"}, 0.50f}},
        {{"No signal", {"le_screen_b_tv_07a_no_signal"}, 0.34f}, {"DVD", {"le_screen_b_tv_07a_dvd"}, 0.34f}, {"Static", {"le_screen_b_tv_07a_static"}, 0.34f}},
        {{"DVD", {"le_screen_dvd_4x3_01a"}, 0.556f}, {"Channel 1", {"le_screen_b_jet_01_flyus_tv_4x3_01a"}, 0.442f}, {"Static", {"le_screen_static_4x3_01a"}, 0.222f}}};
    return all[kind];
}
constexpr double kPicture = 9.0;  // how long each stays, seconds
const Set* setOf(uint64_t key) {
    static std::map<uint64_t, const Set*> by;
    if (by.empty()) for (const Set& s : kSets) by[util::modelKey(s.model)] = &s;
    const auto k = by.find(key);
    return k == by.end() ? nullptr : k->second;
}
const Channel* channelOf(uint64_t key, int channel) {
    const int n = channels(key);
    const Set* s = setOf(key);
    if (!s || n < 1) return nullptr;
    return &channelsOf(s->kind)[size_t((channel - 1 + n * 8) % n)];
}
struct Glass { Vector3 at{}, out{}; float pitch = 0, heading = 0; bool ok = false; };
bool line(const Vector3& a, const Vector3& b, const Entity& want, Vector3* at, Vector3* normal) {
    Vector3 from = a;
    Entity skip = game::me();
    for (int i = 0; i < 6; ++i) {  // (past a plant or a chair before it)
        const int h = SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(from, b, 16, skip, 4);
        alignas(16) uint64_t hit[2] = {}, ent[2] = {};
        alignas(16) float end[4] = {}, nrm[4] = {};
        if (vh::invoke<uint32_t>(0xAEF704E212175383ull, h, hit, end, nrm, ent, FALSE) != 2 || !(hit[0] & 0xFF)) return false;
        const Vector3 met = game::vec(end[0], end[1], end[2]);
        if (ent[0] == want.a && ent[1] == want.b) { *at = met, *normal = game::vec(nrm[0], nrm[1], nrm[2]); return true; }
        const float l = game::dist(from, b);
        if (l < 0.02f) return false;
        from = game::vec(met.x + (b.x - from.x) / l * 0.01f, met.y + (b.y - from.y) / l * 0.01f, met.z + (b.z - from.z) / l * 0.01f);
        skip.a = ent[0], skip.b = ent[1];
    }
    return false;
}
Glass glassOf(const Entity& tv, const Set& s) {
    Glass g;
    const Vector3 c = game::coords(tv);
    const float hd = game::heading(tv), rx = std::cos(hd), ry = std::sin(hd), fx = std::sin(hd), fy = -std::cos(hd);  // its right, and out of its front
    const Vector3 mid = game::vec(c.x + rx * s.x, c.y + ry * s.x, c.z + s.z);
    Vector3 at, n;
    g.heading = hd;
    if (!line(game::vec(mid.x + fx * 1.2f, mid.y + fy * 1.2f, mid.z), game::vec(mid.x - fx * 0.4f, mid.y - fy * 0.4f, mid.z), tv, &at, &n)) {
        g.at = mid;
        return g;
    }
    // tilted back (arcade machines): from the way its surface looks
    const float out = n.x * fx + n.y * fy;
    g.pitch = out > 0.3f ? std::atan2(n.z, out) : 0.f;
    g.at = at, g.out = n, g.ok = true;
    return g;
}
struct Shown { Want is; Entity pic{}; Vector3 at{}; float heading = 0, size = 1; uint64_t model = 0; float across = 1; bool making = false; double next = 0, turn = 0; int show = 0, on = 0; bool failed = false; };  // on: the channel whose picture it is
std::map<uint64_t, Shown> g_shown;  // by the set's own number
void drop(Shown& s) { if (game::exists(s.pic)) game::deleteEntity(s.pic); s.pic = Entity{}; }
std::map<uint64_t, int> g_failed;  // pictures that didn't load, how often (given up after three tries until you're away: everything else waits behind it)
void make(uint64_t id, const Want& w, int pic) {  // jobs only
    const Set* const made = setOf(w.key);
    Set is = made ? *made : Set{};
    is.x *= w.size, is.z *= w.size, is.w *= w.size;
    const Set* s = made ? &is : nullptr;
    const Channel* c = channelOf(w.key, w.channel);
    const auto k = g_shown.find(id);
    if (!s || !c || k == g_shown.end() || !game::exists(w.e)) return;
    const char* const model = c->pics[size_t(pic) % c->pics.size()];
    const uint64_t key = util::modelKey(model);
    const auto none = [id] { if (const auto n = g_shown.find(id); n != g_shown.end()) drop(n->second), n->second.failed = true; };  // (never the last channel's picture under this one's name)
    if (g_failed[key] >= 3) return none();
    if (!game::loadModel(key, 3000)) return ++g_failed[key], none(), util::log("screens: %s didn't load", model);
    Glass g = glassOf(w.e, *s);
    const float off = 0.004f + 0.01f * std::max(1.f, s->w / c->w);  // its picture lies 1 cm behind its middle, times its size
    g.at = game::vec(g.at.x + g.out.x * off, g.at.y + g.out.y * off, g.at.z + g.out.z * off);
    Entity o;
    std::string why;
    const bool ok = vspawn::object(key, g.at, &o, &why);
    game::releaseModel(key);
    if (!ok) return none(), util::log("screens: %s: %s", model, why.c_str());
    parts::made(o.a, o.b, key);
    ENTITY::SET_ENTITY_VISIBLE(o, FALSE);  // (shown once it has its size, the one before it gone only then)
    ENTITY::FREEZE_ENTITY_POSITION(o, TRUE);
    ENTITY::SET_ENTITY_COLLISION(o, FALSE, FALSE, FALSE);
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(o, g.at, FALSE, FALSE, FALSE, -1.0f);
    ENTITY::SET_ENTITY_ROTATION(o, game::vec(1.5707963f - g.pitch, 0.f, g.heading), 2, TRUE);
    const float across = s->w / c->w;
    WAIT(60);
    if (std::fabs(across - 1.f) > 0.03f) scale(o, across);
    const auto again = g_shown.find(id);
    if (again == g_shown.end() || again->second.is.channel != w.channel) return void(game::deleteEntity(o));  // (off again meanwhile)
    Shown& n = again->second;
    ENTITY::SET_ENTITY_VISIBLE(o, TRUE);
    drop(n);
    n.pic = o, n.at = game::coords(w.e), n.heading = game::heading(w.e), n.size = w.size, n.model = key, n.across = across, n.on = w.channel, n.failed = false;
    if (pic < int(c->pics.size())) util::log("screens: %s on %s at %.3f %.3f %.3f, pitch %.2f, %.2f times its size%s", model, s->model, g.at.x, g.at.y, g.at.z, g.pitch, n.across, g.ok ? "" : ", glass not found");
}
}  // namespace
int channels(uint64_t key) {
    const Set* s = setOf(key);
    return s ? int(channelsOf(s->kind).size()) : 0;
}
std::string channelName(uint64_t key, int channel) {
    const Channel* c = channelOf(key, channel);
    return c ? c->name : "";
}
std::string kindName(uint64_t key) { const Set* s = setOf(key); return s && s->kind == 1 ? "Arcade machine" : "TV"; }
float middle(uint64_t key) { const Set* s = setOf(key); return s ? s->z : 0.f; }
Entity heldFor(uint64_t key, const Vector3& at) {
    for (const auto& s : g_shown) if (s.second.is.key == key && game::exists(s.second.is.e) && std::hypot(s.second.at.x - at.x, s.second.at.y - at.y) < 0.6f && std::fabs(s.second.at.z - at.z) < 2.5f) return s.second.is.e;
    return Entity{};
}
void tick(const std::vector<Want>& on, double now) {
    for (auto it = g_shown.begin(); it != g_shown.end();) {
        Shown& s = it->second;
        const auto w = std::find_if(on.begin(), on.end(), [&](const Want& x) { return x.e.a == it->first; });
        if (w == on.end() || !game::exists(w->e)) {
            if (s.making) { ++it; continue; }
            drop(s), it = g_shown.erase(it);
            continue;
        }
        if (!s.making && game::exists(s.pic) && (game::dist(game::coords(w->e), s.at) > 0.01f || std::fabs(game::heading(w->e) - s.heading) > 0.01f || w->size != s.size)) drop(s), s.next = 0;  // the set was moved
        ++it;
    }
    for (const Want& w : on) {
        Shown& s = g_shown[w.e.a];
        const Channel* const c = channelOf(w.key, w.channel);
        const bool same = game::exists(s.pic) && s.on == w.channel, again = !same && s.failed && s.is.channel == w.channel, turn = same && c && c->pics.size() > 1 && now >= s.turn;
        if (s.making || now < s.next || (same && !turn)) continue;
        s.show = turn || again ? s.show + 1 : same ? s.show : 0, s.failed = false, s.turn = now + kPicture;
        s.is = w, s.making = true, s.next = now + 3.0;
        const uint64_t id = w.e.a;
        const std::shared_ptr<void> mark(nullptr, [id](void*) { if (const auto k = g_shown.find(id); k != g_shown.end()) k->second.making = false; });
        jobs::post("screen", [id, w, mark, pic = s.show] { make(id, w, pic); });
    }
}
void away() {
    for (auto& s : g_shown) drop(s.second);
    g_shown.clear(), g_failed.clear();
}
static Entity g_tried;  // the picture "try" made last
std::string lab(const std::string& arg) {
    const Vector3 me = game::coords(game::me());
    if (arg.rfind("try ", 0) == 0) {  // one of the game's pictures upright before you, that many times its size
        const auto f = util::split(arg.substr(4), ' ');
        const float size = f.size() > 1 ? float(atof(f[1].c_str())) : 1.f, power = f.size() > 2 ? float(atof(f[2].c_str())) : 0.f, hd = game::heading(game::me());
        jobs::post("screen try", [m = f[0], size, power, hd, me] {
            Entity& last = g_tried;
            if (game::exists(last)) game::deleteEntity(last);
            const uint64_t key = util::modelKey(m);
            if (!game::loadModel(key, 4000)) return util::log("screens: try: %s didn't load", m.c_str());
            const Vector3 at = game::vec(me.x - std::sin(hd) * 1.8f, me.y + std::cos(hd) * 1.8f, me.z + 0.3f);
            Entity o;
            std::string why;
            const bool ok = vspawn::object(key, at, &o, &why);
            game::releaseModel(key);
            if (!ok) return util::log("screens: try: %s", why.c_str());
            parts::made(o.a, o.b, key);
            last = o;
            ENTITY::FREEZE_ENTITY_POSITION(o, TRUE);
            ENTITY::SET_ENTITY_COLLISION(o, FALSE, FALSE, FALSE);
            ENTITY::SET_ENTITY_COORDS_NO_OFFSET(o, at, FALSE, FALSE, FALSE, -1.0f);
            ENTITY::SET_ENTITY_ROTATION(o, game::vec(1.5707963f, 0.f, hd), 2, TRUE);
            WAIT(100);
            scale(o, size);
            if (power > 0) GRAPHICS::_SET_LIGHTS_INTENSITY_FOR_ENTITY(o, power);
            util::log("screens: try: %s at %.2f %.2f %.2f, %.2f times", m.c_str(), at.x, at.y, at.z, size);
        });
        return "trying";
    }
    const float r = arg.empty() ? 12.f : float(atof(arg.c_str()));
    int n = 0;
    for (const auto& o : doors::poolObjects()) {
        const auto k = names().find(o.model);
        float m[16];
        if (k == names().end() || game::dist(o.at, me) > r || !rows(o.addr, m)) continue;
        util::log("screen %s | %.3f %.3f %.3f | %.4f %.4f %.4f %.4f | %.4f %.4f %.4f %.4f | %.4f %.4f %.4f %.4f", k->second.c_str(), m[12], m[13], m[14], m[0], m[1], m[2], m[3], m[4], m[5], m[6],
                  m[7], m[8], m[9], m[10], m[11]);
        ++n;
    }
    return util::fmt("%d of %zu kinds within %.0f m", n, names().size(), r);
}
}  // namespace screens
