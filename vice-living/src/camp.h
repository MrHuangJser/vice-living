// camp.h: a camp of your own (v1.25), part of homes.cpp. A tent, a fire and two chairs, all things the game has: buy the gear once in Real
// Estate, set it up on any open ground, sleep there, cook on the fire, pack it up again. It stays where you put it, and it's on the map.
namespace camp {
constexpr int64_t kPrice = 450;
struct Thing { const char* model; float x, y, turn; const char* what; };  // seen from where you stood: x to the right, y away from you, metres from the fire
const Thing kThings[] = {
    {"prop_am_firepit_01a", 0.f, 0.f, 0.f, "fire"},
    {"prop_am_camping_tent_s_01a", 0.f, 3.1f, 0.f, "tent"},
    {"prop_am_chair_camping_01a", -1.55f, 0.1f, 1.5708f, "chair"},
    {"prop_am_chair_camping_01a", 1.55f, 0.1f, -1.5708f, "chair"},
    {"prop_am_con_bag_player_fish_cooler_01a", 1.75f, 1.35f, 1.2f, "cooler"},
    {"prop_am_lantern_01a", -1.35f, 1.75f, 0.f, "lantern"},
};
constexpr int kCount = int(sizeof(kThings) / sizeof(kThings[0]));
Entity g_things[kCount];
bool partOf(const Entity& e) { for (const Entity& x : g_things) if (x == e && e.valid()) return true; return false; }
int g_blip = 0, g_flame = 0;
bool g_working = false, g_lit = false;
double g_nextTry = 0;
int g_failed[kCount] = {};  // a model that won't load is let go of after three tries: everything else waits behind it

bool bought() { return g_ini.geti("camp.gear", 0) == 1; }
bool up() { return g_ini.geti("camp.up", 0) == 1; }
Vector3 fireAt() {
    const auto f = util::split(g_ini.get("camp.at", "0,0,0,0"), ',');
    return f.size() < 4 ? Vector3{} : game::vec(strtof(f[0].c_str(), nullptr), strtof(f[1].c_str(), nullptr), strtof(f[2].c_str(), nullptr));
}
float facing() {
    const auto f = util::split(g_ini.get("camp.at", "0,0,0,0"), ',');
    return f.size() < 4 ? 0.f : strtof(f[3].c_str(), nullptr);
}
Vector3 spotOf(const Thing& t, const Vector3& at, float hd) {  // on the ground there
    const float c = std::cos(hd), s = std::sin(hd);
    Vector3 p = game::vec(at.x + t.x * c - t.y * s, at.y + t.x * s + t.y * c, at.z);
    float z = 0;
    if (game::groundZ(game::vec(p.x, p.y, at.z + 1.2f), &z) && std::fabs(z - at.z) < 0.8f) p.z = z;
    return p;
}
// Open, level ground for all of it: under the sky, on no road or drive, in no house and no water, nobody and nothing in the way.
bool fits(const Vector3& at, float hd, std::string* why) {
    const auto no = [&](const char* w) { if (why) *why = w; return false; };
    const float c = std::cos(hd), s = std::sin(hd);
    float lo = 1e9f, hi = -1e9f;
    for (float x = -2.4f; x <= 2.41f; x += 1.2f)
        for (float y = -1.4f; y <= 4.7f; y += 1.5f) {
            const float px = at.x + x * c - y * s, py = at.y + x * s + y * c;
            float z = 0;
            if (!game::groundZ(game::vec(px, py, at.z + 1.4f), &z) || std::fabs(z - at.z) > 1.f) return no("too steep");
            lo = std::min(lo, z), hi = std::max(hi, z);
            const Vector3 g = game::vec(px, py, z);
            if (PATHFIND::IS_POINT_ON_ROAD(g, Entity{})) return no("on a road");
            if (underWater(g)) return no("in the water");
            if (garages::onDrive(g)) return no("on a garage's drive");
            if (carOrPedOn(game::vec(px, py, z + 2.4f), game::vec(px, py, z + 0.25f))) return no("somebody is in the way");
        }
    if (hi - lo > 0.55f) return no("too steep");
    for (const auto& q : {std::pair<float, float>{0.f, 0.f}, {0.f, 3.1f}, {-1.5f, 1.5f}, {1.5f, 1.5f}}) {
        const Vector3 g = game::vec(at.x + q.first * c - q.second * s, at.y + q.first * s + q.second * c, hi);
        if (rayHit17(game::vec(g.x, g.y, g.z + 1.9f), game::vec(g.x, g.y, g.z + 9.f), nullptr)) return no("under a roof");
    }
    for (const Home& h : g_homes) if (!h.lot && std::hypot(h.origin.x - at.x, h.origin.y - at.y) < 60.f && onFootprint(h, game::vec(at.x, at.y, at.z + 1.f), 5.f)) return no("too close to a house");
    for (const Thing& t : kThings) {
        const Vector3 p = spotOf(t, at, hd);
        if (!roomFor(util::modelKey(t.model), game::vec(p.x, p.y, p.z + 0.12f), hd + t.turn, Entity{})) return no("no room");
    }
    return true;
}
bool find(Vector3* at, float* hd, std::string* why) {
    const Vector3 me = game::coords(game::me());
    const float look = game::heading(game::me());
    std::string w, first;
    for (const float d : {2.6f, 4.f, 6.f, 8.5f, 11.f})
        for (const float turn : {0.f, 0.45f, -0.45f, 0.9f, -0.9f, 1.5f, -1.5f, 2.2f, -2.2f, 3.1f}) {
            const float a = look + turn, x = me.x - std::sin(a) * d, y = me.y + std::cos(a) * d;
            float z = 0;
            if (!game::groundZ(game::vec(x, y, me.z + 1.f), &z) || std::fabs(z - (me.z - 1.f)) > 1.6f) continue;
            const Vector3 p = game::vec(x, y, z);
            if (rayHit17(game::vec(me.x, me.y, me.z + 0.3f), game::vec(x, y, z + 1.2f), nullptr)) continue;
            if (fits(p, a, &w)) { *at = p, *hd = a; return true; }
            if (first.empty()) first = w;
        }
    if (why) *why = first.empty() ? "no open ground" : first;
    return false;
}
void flameOff() {
    if (g_flame > 0) GRAPHICS::STOP_PARTICLE_FX_LOOPED(g_flame, FALSE), GRAPHICS::REMOVE_PARTICLE_FX(g_flame, FALSE);
    g_flame = 0;
}
// The flames of the game's own fires (Kerosene's sandbox.cpp found the call and the names)
int flameAt(const Entity& e, const Vector3& off, float scale) {
    constexpr uint32_t kCore = 0xC27BFEA1u;  // "core": the game keeps it loaded
    if (!STREAMING::HAS_NAMED_PTFX_ASSET_LOADED(kCore)) { STREAMING::REQUEST_NAMED_PTFX_ASSET(kCore); return 0; }
    GRAPHICS::USE_PARTICLE_FX_ASSET(int(kCore));
    return vh::invoke<int>(0x5841BD5608DDAE5Full, int(util::joaat("ent_amb_fire_torch")), e, off, Vector3{}, scale, FALSE, FALSE, FALSE, FALSE, 0);
}
void away() {  // the things only; the place is kept
    flameOff(), g_lit = false;
    for (Entity& e : g_things) if (game::exists(e)) game::deleteEntity(e), e = Entity{};
}
void blip() {
    if (!engine::blips::available()) return;
    if (g_blip && (!up() || !engine::blips::exists(g_blip))) { if (engine::blips::exists(g_blip)) engine::blips::remove(g_blip); g_blip = 0; }
    if (!up() || g_blip) return;
    const Vector3 p = fireAt();
    g_blip = engine::blips::addAt(engine::Vec3{p.x, p.y, p.z}, util::joaat("blip_style_safehouse"));
    engine::blips::setIcon(g_blip, util::joaat(g_ini.get("camp.icon", "blip_house").c_str()));
    engine::blips::setScale(g_blip, 0.8f);
    labels::nameBlip(g_blip, "vl_camp", "Your camp");
}
void raise(bool first) {  // jobs only
    const Vector3 at = fireAt();
    const float hd = facing();
    int made = 0;
    for (int k = 0; k < kCount; ++k) {
        if (game::exists(g_things[k])) { ++made; continue; }
        const uint64_t key = util::modelKey(kThings[k].model);
        if (first) g_failed[k] = 0;
        if (g_failed[k] >= 3) continue;
        if (!game::loadModel(key, 3000)) { ++g_failed[k], util::log("camp: %s didn't load", kThings[k].model); continue; }
        Entity o;
        std::string why;
        const Vector3 p = spotOf(kThings[k], at, hd);
        const bool ok = vspawn::object(key, p, &o, &why);
        game::releaseModel(key);
        if (!ok) { util::log("camp: %s: %s", kThings[k].model, why.c_str()); continue; }
        parts::made(o.a, o.b, key);
        ENTITY::SET_ENTITY_HEADING(o, hd + kThings[k].turn);
        ENTITY::FREEZE_ENTITY_POSITION(o, TRUE);
        g_things[k] = o, ++made;
    }
    util::log("camp: %d of %d things at %.1f %.1f %.1f, heading %.2f%s", made, kCount, at.x, at.y, at.z, hd, first ? ", just set up" : "");
}
std::string buy() {
    if (bought()) return "You have the gear already";
    const std::string no = cantAfford(kPrice);
    if (!no.empty()) return no;
    jobs::post("camping gear", [] {
        std::string how;
        if (bought()) return;
        if (!pay(kPrice, &how)) return util::notify("%s", how.c_str());
        g_ini.seti("camp.gear", 1), saveIni(), phone::touch();
        util::notify("Camping gear: %s (%s). Set it up on open ground, from Real Estate.", money(kPrice).c_str(), how.c_str());
    });
    return "Buying it";
}
std::string setUp() {
    if (!bought()) return "You need the gear first";
    if (up()) return "Your camp stands already: pack it up first";
    if (g_working) return "One moment";
    const Ped me = game::me();
    if (story::on()) return "Not during a mission";
    if (const int in = homeYouAreIn(); (in >= 0 && !g_homes[size_t(in)].lot) || PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE)) return "On foot, on open ground";
    if (PLAYER::GET_PLAYER_WANTED_LEVEL(me) > 0) return "Not with the police behind you";
    Vector3 at; float hd = 0; std::string why;
    if (!find(&at, &hd, &why)) return "No place for a camp here: " + why;
    if (!jobs::post("camp up", [at, hd, mark = parts::held(g_working)] {
            g_fadeStart = util::now(), g_fadeUntil = g_fadeStart + 4.0;
            WAIT(1500);
            g_ini.set("camp.at", util::fmt("%.3f,%.3f,%.3f,%.4f", at.x, at.y, at.z, hd)), g_ini.seti("camp.up", 1), saveIni();
            raise(true);
            CLOCK::ADD_TO_CLOCK_TIME(0, 20, 0);
            blip(), phone::touch();
            util::notify("Your camp is up. Sleep in the tent, cook on the fire, or sit down by it.");
        })) return "Too much is going on: try again in a moment";
    return "Setting up camp";
}
std::string pack() {
    if (!up()) return "There's no camp to pack up";
    if (g_working) return "One moment";
    const bool here = game::dist(game::coords(game::me()), fireAt()) < 40.f;
    if (!jobs::post("camp down", [here, mark = parts::held(g_working)] {
            if (here) { g_fadeStart = util::now(), g_fadeUntil = g_fadeStart + 3.0; WAIT(1500); }
            away();
            g_ini.seti("camp.up", 0), saveIni(), blip(), phone::touch();
            util::notify("Your camp is packed up");
            util::log("camp: packed up");
        })) return "Too much is going on: try again in a moment";
    return "Packing up";
}
void tick(double now) {
    static double next = 0;
    if (now < next) return;
    next = now + 1.0;
    if (!parts::settled()) return;
    blip();
    if (!up() || g_working) return;
    const Vector3 at = fireAt();
    const float d = game::dist(game::coords(game::me()), at);
    bool all = true, any = false;
    for (int k = 0; k < kCount; ++k)
        if (game::exists(g_things[k])) any = true;
        else if (g_failed[k] < 3) all = false;
    if (d > 170.f && any) return away();
    if (d < 45.f && g_lit && game::exists(g_things[0]) && !(g_flame > 0 && GRAPHICS::DOES_PARTICLE_FX_LOOPED_EXIST(g_flame))) g_flame = flameAt(g_things[0], game::vec(0.f, 0.f, g_ini.geti("camp.flame_cm", 42) / 100.f), 0.8f);
    if (d > 120.f || all || now < g_nextTry) return;
    g_nextTry = now + 6.0;
    jobs::post("camp", [mark = parts::held(g_working)] { raise(false); });
}
// Asleep on your own boat: dark all the way, and it's morning. (No lying down: the boat moves under you.)
void sleepAboard() {
    jobs::post("sleep aboard", [mark = parts::held(g_acting)] {
        const Ped me = game::me();
        g_fadeStart = util::now(), g_fadeUntil = g_fadeStart + 6.0;
        WAIT(1700);
        if (!game::exists(me) || !(me == game::me()) || ENTITY::IS_ENTITY_DEAD(me)) return;
        bool night = false;
        const int mins = sleepMinutes(&night), hours = (mins + 30) / 60;
        CLOCK::ADD_TO_CLOCK_TIME(mins / 60, mins % 60, 0);
        const std::string rested = needs::slept(hours, night);
        ENTITY::SET_ENTITY_HEALTH(me, ENTITY::GET_ENTITY_MAX_HEALTH(me, FALSE), Entity{}, FALSE, FALSE);
        PED::_RESTORE_PED_STAMINA(me, 100.f);
        WAIT(2800);
        util::log("camp: slept aboard, %d min", mins);
        util::notify(!night ? "Napped on board. It's %02d:%02d%s" : "Good morning, Captain. It's %02d:%02d%s", CLOCK::GET_CLOCK_HOURS(), CLOCK::GET_CLOCK_MINUTES(), rested.c_str());
    });
}
void boatSpot(const Vector3& me) {
    Entity b;
    std::string name;
    if (g_acting || story::on() || PLAYER::GET_PLAYER_WANTED_LEVEL(game::me()) > 0 || !garage::boatUnderYou(&b, &name)) return;
    const Box x = modelBox(game::modelOf(b));
    if (x.ok && x.y1 - x.y0 < 6.5f) return;  // a jet ski or a skiff: nowhere to lie down
    Spot sp{Use::Camp, me, 1.6f, -1, -2, name, sleepWord(), ""};
    sp.e = b;
    g_spots.push_back(sp);
}
void spots(const Vector3& me) {
    boatSpot(me);
    if (!up() || g_working || game::exists(g_seatedEnt) || story::on() || game::dist(me, fireAt()) > 12.f) return;
    for (int k = 0; k < kCount; ++k) {
        const std::string what = kThings[k].what;
        if (!game::exists(g_things[k]) || what == "chair" || what == "lantern") continue;  // (chairs: the same prompt as for every chair outdoors)
        const Vector3 c = game::coords(g_things[k]);
        Spot sp{Use::Camp, game::vec(c.x, c.y, c.z + 0.6f), what == "tent" ? 2.6f : 1.8f, -1, k, "", "", ""};
        if (what == "tent") sp.label = "Your tent", sp.tap = sleepWord(), sp.hold = "Pack up the camp";
        else if (what == "fire") sp.label = "Campfire", sp.tap = g_lit ? "Put it out" : "Light it", sp.hold = g_lit ? "Cook something" : "";
        else sp.label = "Cooler", sp.tap = "Get a drink";
        sp.e = g_things[k];
        g_spots.push_back(sp);
    }
}
void have(const char* clip, const char* kind, bool held) {  // something to eat or drink, seen
    jobs::post("camp food", [clip = std::string(clip), kind = std::string(kind), held, mark = parts::held(g_acting)] {
        Act act;
        if (actLine(clip, game::lead() == 0, &act) && clips::load(act.dict.c_str(), 2500)) actPlay(act, Entity{}), clips::drop(act.dict.c_str());
        lifeEffect(kind, held);
    });
}
void use(const Spot& sp, bool hold) {
    if (sp.arg == -2) { if (!hold) sleepAboard(); return; }
    if (sp.arg < 0 || sp.arg >= kCount || !game::exists(g_things[sp.arg])) return;
    const std::string what = kThings[sp.arg].what;
    if (what == "tent") {
        if (hold) return util::notify("%s", pack().c_str());
        const float hd = game::heading(g_things[sp.arg]);
        const Vector3 c = game::coords(g_things[sp.arg]);
        return sleepInBed(Bed{game::vec(c.x, c.y, c.z + 0.12f), hd, -1}, true);
    }
    if (what == "cooler") { if (!hold) have("fridge>", "fridge", false); return; }
    if (hold && g_lit) return have("fridge+>", "stove", false);
    g_lit = !g_lit;
    if (!g_lit) flameOff();
    util::log("camp: fire %s", g_lit ? "lit" : "out");
}
std::string json() {
    std::string where;
    if (up()) {
        const Vector3 at = fireAt();
        float best = 1e9f;
        for (const Home& h : g_homes) if (const float d = std::hypot(h.origin.x - at.x, h.origin.y - at.y); d < best) best = d, where = h.district;
    }
    return util::fmt("{\"gear\":%s,\"up\":%s,\"price\":%lld,\"near\":%s}", bought() ? "true" : "false", up() ? "true" : "false", (long long)kPrice, phone::js(where).c_str());
}
std::string dispatch(const std::string& what) { return what == "buy" ? buy() : what == "up" ? setUp() : what == "pack" ? pack() : "?"; }
std::string lab(const std::string& arg) {
    if (arg == "gear") { g_ini.seti("camp.gear", 1), saveIni(), phone::touch(); return "yours"; }
    if (arg == "forget") { away(); g_ini.set("camp.gear", ""), g_ini.set("camp.up", ""), g_ini.set("camp.at", ""), saveIni(), blip(), phone::touch(); return "forgotten"; }
    if (arg.rfind("icon ", 0) == 0) {  // which of the game's map icons there are: tried on the camp's own marker
        g_ini.set("camp.icon", arg.substr(5));
        if (g_blip && engine::blips::exists(g_blip)) engine::blips::remove(g_blip), g_blip = 0;
        blip();
        return "icon " + arg.substr(5);
    }
    if (arg == "fits") { Vector3 at; float hd = 0; std::string why; return find(&at, &hd, &why) ? util::fmt("at %.1f %.1f %.1f, %.2f", at.x, at.y, at.z, hd) : "no: " + why; }
    if (arg == "state") {
        std::string s = util::fmt("gear %d, up %d, lit %d, flame %d", bought(), up(), g_lit, g_flame);
        for (int k = 0; k < kCount; ++k) if (game::exists(g_things[k])) { const Vector3 c = game::coords(g_things[k]); s += util::fmt("; %s %.2f %.2f %.2f h %.2f", kThings[k].what, c.x, c.y, c.z, game::heading(g_things[k])); }
        return s;
    }
    return dispatch(arg);
}
}  // namespace camp
