// haunt.cpp (v1.28): see haunt.h. Everything here is the game's own: its ghost, its witches, its lamps, doors and chairs.
// Whoever appears stands where you walked a moment ago (the trail), so never in a wall or a wardrobe, and is gone when you look too long.
#include "haunt.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

#include "config.h"
#include "doors.h"
#include "engine.h"
#include "parts.h"
#include "story.h"
#include "worlds.h"

namespace biz { void clockByUs(); }
namespace homes {
struct Lying { Entity e; uint64_t key = 0; Vector3 at{}; };
void flicker(int secs);
std::string homeHereId();
bool owns(const std::string& id);
std::string lonely();                             // the house on the market farthest from every other home
bool askOnly(const std::string& id, int64_t price);  // 0: its own price again
std::string nameOf(const std::string& id);
bool chairTurns(const std::string& id, const Vector3& me, Entity* e, float* was);  // one of the house's own chairs you aren't looking at now faces you
bool wallTo(const Vector3& a, const Vector3& b, bool glass);
bool screenDark();
void dark(double secs);  // the screen goes dark, and comes back by then
bool visitFree();
}
namespace bank { void tell(const std::string& from, const std::string& plain, const std::string& text, bool first = false); }
namespace phone { void touch(); }

namespace haunt {
namespace {
constexpr int kStones = 8;             // that many of them, over time (selling them doesn't matter)
constexpr int64_t kPrice = 666;
constexpr int kNights = 5;             // nights you stay till five: then it's worth what a house is worth
constexpr Hash kStone = 0x737FF884;    // the collectible, from the game's item catalogue (30 Dec)
struct Sign { const char* name; float x, y, r; const char* who; };  // be there at night, or meet who belongs to it
const Sign kSigns[] = {
#include "haunt_signs.inc"
};
constexpr int kAll = int(sizeof(kSigns) / sizeof(kSigns[0]));
std::mt19937 g_rng{std::random_device{}()};
int roll(int n) { return n > 0 ? int(g_rng() % unsigned(n)) : 0; }

util::Ini g_ini;
bool g_read = false;
std::string path() { return util::toUtf8(worlds::dir()) + "haunt.ini"; }
void save() { g_ini.save(worlds::dir() + L"haunt.ini", "Vice Living"); }
void load() { if (!g_read) g_read = true, g_ini.load(worlds::dir() + L"haunt.ini"); }
bool isOpen() { return g_ini.geti("open", 0) == 1; }
bool quiet() { return g_ini.geti("quiet", 0) == 1; }
std::string house() { return g_ini.get("home"); }

enum What { Lamps, Door, Chair, Figure, Note, Lost, kWhats };
const char* const kNames[] = {"lamps", "door", "chair", "figure", "note", "lost"};
std::string g_whoTest;  // (tests)
const char* const kWho[] = {"cs_swamp_witch", "cs_firewitch", "cs_kyle_monster"};
const char* const kNotes[] = {"Behind you.", "You left the light on. We didn't mind.", "Who's the other one in the photo?", "We heard you come in.", "Don't look at the chair.", "She only wants to know what time it is."};

struct Night {
    bool on = false, noted = false, lost = false;
    double next = 0, step = 0;
    int last = -1, scares = 0, date = -1;
    std::vector<Vector3> trail;
    // whoever is there
    Ped who{};
    uint64_t made = 0;
    double born = 0, seen = 0, rush = 0, was = 0;
    float alpha = 0;
    bool leaving = false;
    // the door and the chair
    uint64_t door = 0;
    float ratio = 0, to = 0;
    double back = 0;
    Entity chair{};
    float faced = 0;
} n;
bool g_making = false, g_force = false;  // g_force: any house, any hour (tests)

bool night() { const int h = CLOCK::GET_CLOCK_HOURS(); return h >= 22 || h < 5; }
Vector3 look() {  // where the camera points; radians here (game::rotIsDegrees knows)
    const Vector3 r = CAM::GET_FINAL_RENDERED_CAM_ROT(2);
    const float k = game::rotUnitsKnown() && game::rotIsDegrees() ? 0.01745329252f : 1.f;
    return game::vec(-std::sin(r.z * k) * std::cos(r.x * k), std::cos(r.z * k) * std::cos(r.x * k), std::sin(r.x * k));
}
float facing(const Vector3& p) {  // 1: in the middle of the view, 0: beside you, -1: behind you
    const Vector3 c = CAM::GET_FINAL_RENDERED_CAM_COORD(), d = look();
    const float x = p.x - c.x, y = p.y - c.y, z = p.z - c.z, l = std::max(0.01f, std::sqrt(x * x + y * y + z * z));
    return (x * d.x + y * d.y + z * d.z) / l;
}
float towards(const Vector3& from, const Vector3& to) { return std::atan2(-(to.x - from.x), to.y - from.y); }

void endFigure(const char* why) {
    if (game::exists(n.who)) {
        util::log("haunt: they're gone (%s), seen %.1f s", why, n.seen);
        game::deleteEntity(n.who);
    }
    n.who = Ped{}, n.alpha = 0, n.leaving = false, n.rush = 0;
}
void over() {  // you're out, or it's morning: everything as it was
    endFigure("over");
    if (n.door) doors::setOpen(n.door, 0);
    if (game::exists(n.chair)) ENTITY::SET_ENTITY_HEADING(n.chair, n.faced);
    n = Night{};
}

// ---- the signs ----
void stones(double) {
    static int same[2] = {0, 0}, was[2] = {-1, -1};
    const int who = game::lead();
    if (who < 0 || game::me() != game::basePed()) return;
    const int count = INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(game::me()), kStone, FALSE);
    if (count != was[who]) { was[who] = count, same[who] = 0; return; }
    if (++same[who] < 4 || count < 0 || count > 999) return;  // (while a save loads its pockets are empty for a moment)
    const std::string key = who ? "had.j" : "had.l";
    const int had = g_ini.geti(key, 0);
    if (count == had) return;
    if (count > had) g_ini.seti("stones", g_ini.geti("stones", 0) + count - had), util::log("haunt: %d stones so far", g_ini.geti("stones", 0));
    g_ini.seti(key, count), save();
}
void places() {
    const int have = g_ini.geti("signs", 0);
    int now = have;
    const Vector3 me = game::coords(game::me());
    for (int i = 0; i < kAll; ++i)
        if (!(have >> i & 1) && night() && kSigns[i].r > 0 && std::hypot(me.x - kSigns[i].x, me.y - kSigns[i].y) < kSigns[i].r) now |= 1 << i;
    if (now == have && night() && std::any_of(std::begin(kSigns), std::end(kSigns), [&](const Sign& s) { return *s.who && !(have >> (&s - kSigns) & 1); }))
        for (const auto& p : doors::poolPeds()) {
            if (game::dist(p.at, me) > 45.f) continue;
            for (int i = 0; i < kAll; ++i) if (*kSigns[i].who && util::modelKey(kSigns[i].who) == p.model) now |= 1 << i;
        }
    if (now == have) return;
    g_ini.seti("signs", now), save();
    util::log("haunt: a sign (%X of %X)", now, (1 << kAll) - 1);
    util::notify("Something noticed you");  // (the only hint there is)
}
int signs() { const int s = g_ini.geti("signs", 0); int c = 0; for (int i = 0; i < kAll; ++i) c += s >> i & 1; return c; }
bool open(const std::string& id) {
    if (id.empty()) return false;
    g_ini.set("home", id), g_ini.seti("open", 1), save();
    homes::askOnly(id, kPrice);
    phone::touch();
    util::log("haunt: %s is on the market", id.c_str());
    bank::tell("Unknown", "", "You've seen them too, then. There's a house nobody stays in: " + homes::nameOf(id) + ". It's in the listings now. Don't ask about the price.");
    return true;
}

// ---- what happens ----
bool lamps() { homes::flicker(n.scares >= 4 && roll(2) ? 6 + roll(9) : 0); return true; }
bool door(const Vector3& me) {
    if (n.door) return false;
    std::vector<doors::Door> v;
    doors::Door mine;
    const bool own = doors::ownDoor(me, 12.f, &mine);
    for (const doors::Door& d : doors::around(me, 9.f))
        if (d.placed && std::fabs(d.at.z - me.z) < 2.f && game::dist(d.at, me) > 1.8f && !(own && d.id == mine.id)) v.push_back(d);
    if (v.empty()) return false;
    const doors::Door& d = v[size_t(roll(int(v.size())))];
    n.door = d.id, n.ratio = d.ratio, n.to = std::fabs(d.ratio) > 0.3f ? 0.f : 0.85f, n.back = 0;
    util::log("haunt: door %016llX goes %s", (unsigned long long)d.id, n.to > 0 ? "open" : "shut");
    return true;
}
bool chair(const Vector3& me) {
    if (game::exists(n.chair)) return false;
    if (!homes::chairTurns(homes::homeHereId(), me, &n.chair, &n.faced)) return false;
    util::log("haunt: a chair turned round");
    return true;
}
bool spot(const Vector3& me, float lo, float hi, Vector3* out) {  // somewhere you walked before, that you could see from here
    std::vector<Vector3> v;
    for (const Vector3& p : n.trail) {
        const float d = game::dist(p, me);
        if (d < lo || d > hi || std::fabs(p.z - me.z) > 0.8f || homes::wallTo(me, game::vec(p.x, p.y, p.z + 0.5f), true)) continue;
        v.push_back(p);
    }
    if (!g_whoTest.empty()) {  // (tests: the first way from where the camera looks that's free for a step more than it takes)
        const Vector3 l = look();
        v.clear();
        for (int k = 0; k < 16 && v.empty(); ++k) {
            const float a = std::atan2(l.x, l.y) + 0.3927f * float((k + 1) / 2) * (k & 1 ? 1.f : -1.f), sn = std::sin(a), cs = std::cos(a);
            if (!homes::wallTo(me, game::vec(me.x + sn * (lo + 1), me.y + cs * (lo + 1), me.z + 0.3f), true)) v.push_back(game::vec(me.x + sn * (lo + 0.2f), me.y + cs * (lo + 0.2f), me.z));
        }
        if (!v.empty()) { *out = v[0]; return true; }
    }
    if (v.empty()) return false;
    std::stable_partition(v.begin(), v.end(), [](const Vector3& p) { return facing(p) < 0.5f; });  // rather where you aren't looking
    *out = v[size_t(roll(int(std::min<size_t>(v.size(), 3))))];
    return true;
}
bool clothed(const Ped& p) {  // jobs only: something on above and below, or they don't show themselves
    static const std::vector<const char*> kTop = {"tshirts", "tanktops", "shirts", "sweatshirts", "hoodies", "jackets", "coats", "vests", "dress", "costume"}, kLegs = {"pants", "shorts", "skirts", "dress", "costume"};
    bool top = false, legs = false;
    std::string on, why;
    for (const double t = util::now(); util::now() - t < 2.5 && game::exists(p); WAIT(100)) {
        std::vector<metaped::Worn> is;
        if (!metaped::worn(p, &is, &why)) continue;
        on.clear();
        for (const metaped::Worn& w : is) on += util::fmt(" %08X", w.cat);
        const auto has = [&](const std::vector<const char*>& l) { return std::any_of(is.begin(), is.end(), [&](const metaped::Worn& w) { return std::any_of(l.begin(), l.end(), [&](const char* c) { return w.cat == util::joaat(c); }); }); };
        if ((top = has(kTop)) && (legs = has(kLegs))) return true;
    }
    util::log("haunt: top %d, legs %d, on:%s %s", top, legs, on.c_str(), why.c_str());
    return false;
}
bool figure(const Vector3& me) {
    Vector3 at;
    if (game::exists(n.who) || g_making || !spot(me, 3.8f, 12.f, &at)) return false;
    return jobs::post("somebody in the house", [at, held = parts::held(g_making)] {
        std::vector<std::string> who;  // those this game has
        for (const char* w : kWho) if (game::modelValid(util::modelKey(w))) who.push_back(w);
        if (!g_whoTest.empty()) who = {g_whoTest};
        if (who.empty()) return util::log("haunt: nobody there: none of them is in this game");
        std::shuffle(who.begin(), who.end(), g_rng);
        Ped p{};
        std::string name;
        const Vector3 me = game::coords(game::me());
        for (const std::string& w : who) {  // the first who turns up dressed: some of them come in several outfits, and not all are enough
            const uint64_t key = util::modelKey(w);
            std::string why = "the model didn't load";
            if (!game::loadModel(key, 4000) || !config::person(key, at, towards(at, me), &p, &why)) { util::log("haunt: nobody there: %s: %s", w.c_str(), why.c_str()); continue; }
            parts::made(p.a, p.b, key);
            ENTITY::SET_ENTITY_VISIBLE(p, FALSE), ENTITY::SET_ENTITY_ALPHA(p, 0, FALSE);
            ENTITY::SET_ENTITY_COLLISION(p, FALSE, FALSE, FALSE), ENTITY::SET_ENTITY_INVINCIBLE(p, TRUE);
            ENTITY::FREEZE_ENTITY_POSITION(p, TRUE);
            ENTITY::SET_ENTITY_COORDS_NO_OFFSET(p, at, FALSE, FALSE, FALSE, -1.f);  // your own height there: the game puts whoever it makes a metre above the point it's given
            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, TRUE);
            const bool ok = clothed(p);
            if (ok && n.on && game::exists(p)) { name = w; break; }
            if (!ok) util::log("haunt: %s isn't dressed for it", w.c_str());
            if (game::exists(p)) game::deleteEntity(p);
            if (!n.on) return;
        }
        if (name.empty()) return util::log("haunt: nobody there");
        ENTITY::SET_ENTITY_VISIBLE(p, TRUE);
        n.who = p, n.born = n.was = util::now(), n.seen = 0, n.alpha = 0, n.leaving = false, n.rush = 0;
        util::log("haunt: %s stands %.1f m away, %s you, at %.2f %.2f %.2f", name.c_str(), game::dist(at, me), facing(at) > 0.3f ? "in front of" : "behind", at.x, at.y, at.z);
    });
}
void figureTick(double now) {
    if (!game::exists(n.who)) return;
    const float dt = float(std::clamp(now - n.was, 0.0, 0.1));
    n.was = now;
    const Vector3 me = game::coords(game::me()), at = game::coords(n.who);
    const float d = std::hypot(me.x - at.x, me.y - at.y);
    const bool sees = facing(game::vec(at.x, at.y, at.z + 0.4f)) > 0.86f && !homes::wallTo(me, at, true);
    if (sees && n.alpha > 60) {
        if (n.seen <= 0) homes::flicker(0);  // your eyes meet: the lights jump once
        n.seen += dt;
    }
    if (n.rush > 0) {  // at you, and gone
        const float go = 16.f * dt;
        if (d < 0.9f || now - n.rush > 0.6) { homes::flicker(0); return endFigure("through you"); }
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(n.who, game::vec(at.x + (me.x - at.x) / d * go, at.y + (me.y - at.y) / d * go, at.z), FALSE, FALSE, FALSE, -1.f);
        return;
    }
    if (!n.leaving) {
        n.alpha = std::min(190.f, n.alpha + 260.f * dt);
        ENTITY::SET_ENTITY_HEADING(n.who, towards(at, me));
        if (n.seen > 1.1 && n.scares >= 5 && d > 2.5f && d < 8.f && roll(3) == 0) n.rush = now;
        else if (g_whoTest.empty() ? n.seen > 1.5 || d < 2.f || now - n.born > 20 : now - n.born > 10) n.leaving = true;
    } else if ((n.alpha -= 520.f * dt) <= 0) return endFigure(n.seen > 0 ? "looked at" : "never seen");
    ENTITY::SET_ENTITY_ALPHA(n.who, int(std::clamp(n.alpha, 0.f, 190.f)), FALSE);
}
bool lost(const Vector3& me) {  // three quarters of an hour are missing, and you stand somewhere else
    Vector3 at;
    std::vector<Vector3> far_;
    for (const Vector3& p : n.trail) if (game::dist(p, me) > 4.5f) far_.push_back(p);
    if (n.lost || far_.empty() || g_making) return false;
    at = far_[size_t(roll(int(far_.size())))];
    n.lost = true;
    return jobs::post("time went missing", [at, held = parts::held(g_making)] {
        const Ped me = game::me();
        homes::dark(4.0);
        WAIT(1000);
        if (!n.on || !homes::visitFree()) return;
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(me, at, FALSE, FALSE, FALSE, -1.f);
        ENTITY::SET_ENTITY_HEADING(me, float(roll(628)) / 100.f);
        biz::clockByUs(), config::clockOn(0, 43);  // (it moves on BY that much, when it may)
        WAIT(1400);
        util::notify("It's %02d:%02d. You don't remember walking here", CLOCK::GET_CLOCK_HOURS(), CLOCK::GET_CLOCK_MINUTES());
    });
}
bool note() {
    if (n.noted) return false;
    n.noted = true;
    bank::tell("Unknown", "", kNotes[roll(int(sizeof(kNotes) / sizeof(kNotes[0])))]);
    return true;
}
bool happens(int w, const Vector3& me) {
    return w == Lamps ? lamps() : w == Door ? door(me) : w == Chair ? chair(me) : w == Figure ? figure(me) : w == Note ? note() : lost(me);
}
void doorTick(double now) {
    if (!n.door) return;
    static double was = 0;
    const float dt = float(std::clamp(now - was, 0.0, 0.1));
    was = now;
    if (n.back > 0) { if (now > n.back) doors::setOpen(n.door, 0), n.door = 0; return; }
    const float rate = n.to > 0 ? 0.28f : 4.f;  // slowly open, or slammed
    n.ratio = n.ratio < n.to ? std::min(n.to, n.ratio + rate * dt) : std::max(n.to, n.ratio - rate * dt);
    doors::setOpen(n.door, n.ratio);
    if (n.ratio == n.to) { if (n.to > 0) n.back = now + 14 + roll(12); else n.door = 0; }
}
}  // namespace

bool isThem(const Entity& e) { return game::exists(n.who) && e == n.who; }
int state(const std::string& home) {
    load();
    return !isOpen() || home != house() ? 0 : !homes::owns(home) ? 1 : quiet() ? 3 : 2;
}
std::string flip() {
    load();
    if (!isOpen() || !homes::owns(house())) return "That house isn't yours";
    g_ini.seti("quiet", quiet() ? 0 : 1), save();
    if (quiet()) over();
    phone::touch();
    return quiet() ? "The priest says they'll leave you alone" : "They're back";
}
void tick(double now) {
    load();
    figureTick(now), doorTick(now);
    static double next = 0;
    const bool look = now >= next;
    if (look) next = now + 3;
    if (!isOpen() && !g_force) {
        if (!look || !parts::settled() || story::on()) return;
        stones(now), places();
        if (g_ini.geti("stones", 0) >= kStones && signs() == kAll && CLOCK::GET_CLOCK_HOURS() < 5) open(homes::lonely());
        return;
    }
    static bool priced = false;
    if (look && !priced && parts::settled()) priced = true, g_ini.geti("nights", 0) < kNights ? homes::askOnly(house(), kPrice) : homes::askOnly(house(), 0);
    static bool in = false;
    if (look) in = g_force ? !homes::homeHereId().empty() : homes::homeHereId() == house() && homes::owns(house()) && !quiet();
    const bool on = in && (g_force || night());
    if (n.on && !on) {
        if (in && n.scares >= 4 && !g_force) {  // it's five, and you're still here
            const int k = g_ini.geti("nights", 0) + 1;
            g_ini.seti("nights", k), save();
            if (k == kNights) homes::askOnly(house(), 0), phone::touch(), util::notify("Five nights. They've got used to you, and people have heard: the house is worth what a house is worth");
            else if (k < kNights) util::notify("You made it through the night");
        }
        over();
    }
    if (!on) return;
    if (!n.on) n.on = true, n.next = now + 25 + roll(20);
    const Vector3 me = game::coords(game::me());
    if (now >= n.step) {
        n.step = now + 1;
        if (n.trail.empty() || std::none_of(n.trail.begin(), n.trail.end(), [&](const Vector3& p) { return game::dist(p, me) < 1.2f; })) {
            n.trail.push_back(me);
            if (n.trail.size() > 60) n.trail.erase(n.trail.begin());
        }
    }
    if (now < n.next) return;
    n.next = now + 5;
    if (story::on() || homes::screenDark() || !homes::visitFree() || PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(game::me(), FALSE) || PLAYER::GET_PLAYER_WANTED_LEVEL(game::me()) > 0) return;
    const int most = n.scares < 2 ? Chair : n.scares < 4 ? Note : Lost;  // it begins small
    for (int tries = 0; tries < 8; ++tries) {
        const int w = roll(most + 1);
        if (w == n.last || !happens(w, me)) continue;
        n.last = w, ++n.scares;
        n.next = now + (n.scares < 4 ? 40 : 28) + roll(45);
        util::log("haunt: %s (%d so far tonight)", kNames[w], n.scares);
        return;
    }
}
std::string lab(const std::string& sub, const std::string& arg) {
    load();
    if (sub == "open") return open(arg.empty() ? homes::lonely() : arg) ? "open: " + house() : "no house for it";
    if (sub == "shut") { over(); homes::askOnly(house(), 0); g_ini.seti("open", 0), g_ini.seti("quiet", 0), g_ini.seti("nights", 0), g_ini.set("home", ""), save(); phone::touch(); return "shut"; }
    if (sub == "stones") { g_ini.seti("stones", std::atoi(arg.c_str())), save(); return "stones " + arg; }
    if (sub == "signs") { g_ini.seti("signs", std::atoi(arg.c_str())), save(); return "signs " + arg; }
    if (sub == "force") { g_force = arg != "0"; if (!g_force) over(); return g_force ? "any house, any hour" : "only where it belongs"; }
    if (sub == "level") { n.scares = std::atoi(arg.c_str()); return "scares " + arg; }
    if (sub == "now") { n.next = 0; return "next one now"; }
    if (sub == "do") {
        for (int i = 0; i < kWhats; ++i) if (arg == kNames[i]) return n.on ? (happens(i, game::coords(game::me())) ? arg : arg + ": not possible here") : "not in the house at night";
        return "lamps door chair figure note lost";
    }
    if (sub == "who") {  // haunt who NAME...: does the game have them; the last one is who comes next
        std::string out;
        for (const std::string& w : util::split(arg, ' ')) out += w + (game::modelValid(util::modelKey(w)) ? " yes, " : " no, "), g_whoTest = w;
        if (arg.empty()) g_whoTest.clear();
        return out + "next: " + (g_whoTest.empty() ? "any" : g_whoTest);
    }
    if (sub == "see" && game::exists(n.who)) {  // is what's there really drawn?
        const Vector3 at = game::coords(n.who), me = game::coords(game::me());
        return util::fmt("at %.2f %.2f %.2f, you %.2f %.2f %.2f, visible %d, on screen %d, behind something %d, alpha %d (meant %.0f)", at.x, at.y, at.z, me.x, me.y, me.z, ENTITY::IS_ENTITY_VISIBLE(n.who) ? 1 : 0,
                         ENTITY::IS_ENTITY_ON_SCREEN(n.who) ? 1 : 0, ENTITY::IS_ENTITY_OCCLUDED(n.who) ? 1 : 0, ENTITY::GET_ENTITY_ALPHA(n.who), n.alpha);
    }
    return util::fmt("%s %s, stones %d, signs %X (%d of %d), nights %d, quiet %d; %s, scares %d, trail %zu, who %d alpha %.0f, next in %.0f s", isOpen() ? "open" : "shut", house().c_str(), g_ini.geti("stones", 0),
                     g_ini.geti("signs", 0), signs(), kAll, g_ini.geti("nights", 0), quiet() ? 1 : 0, n.on ? "on" : "off", n.scares, n.trail.size(), game::exists(n.who) ? 1 : 0, n.alpha, n.next - util::now());
}
}  // namespace haunt
