// lots.h: empty lots (v1.26, asked for by players), part of homes.cpp. A piece of open land you choose yourself: stand at its edge, look at it, buy it in
// Real Estate, and build on it with Rearrange House: the game's own walls, floors, doorframes, fences, cabins and all the furniture. A lot is a home whose
// one room is the ground itself. The six places in the list of homes are there from the start (lotRead in homes.cpp), so the list never grows later on.
namespace lots {
constexpr int kSides[] = {10, 16, 24};  // metres
const char* const kNames[] = {"Small", "Medium", "Large"};
struct Place { Vector3 at{}; float turn = 0; int size = -1; double when = -999; };
Place g_shown;              // what Show Me marked last: Buy takes exactly that
Entity g_marks[4];
double g_marksUntil = 0;
Place g_marksFor;
bool g_marking = false, g_looking = false;

Home* homeOf(const std::string& id) { for (Home& h : g_homes) if (h.lot && h.id == id) return &h; return nullptr; }
int yoursNow() { int n = 0; for (const Home& h : g_homes) n += h.lot && owned(h); return n; }
int places() { int n = 0; for (const Home& h : g_homes) n += h.lot; return n; }
Vector3 pointOf(const Place& p, float x, float y) {
    const float c = std::cos(p.turn), s = std::sin(p.turn);
    return game::vec(p.at.x + x * c - y * s, p.at.y + x * s + y * c, p.at.z);
}
// A tenth of what a square metre costs in the three homes nearest to it. `where`: the nearest one, for the name of the area.
int64_t basePrice(const Vector3& at, int size, const Home** where = nullptr) {
    std::vector<std::pair<float, const Home*>> n;
    for (const Home& h : g_homes)
        if (!h.lot && !h.motel && !h.rv && h.area > 1.f && h.price > 0) n.push_back({std::hypot(h.origin.x - at.x, h.origin.y - at.y), &h});
    if (n.size() < 3) return 0;
    std::partial_sort(n.begin(), n.begin() + 3, n.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    if (where) *where = n[0].second;
    double per = 0;
    for (int k = 0; k < 3; ++k) per += double(n[size_t(k)].second->price) / n[size_t(k)].second->area / 3;
    return std::clamp<int64_t>(int64_t(per * 0.1 * kSides[size] * kSides[size]) / 100 * 100, 2000, 900000);
}
int64_t priceAt(const Vector3& at, int size) {
    const Home* w = nullptr;
    const int64_t base = basePrice(at, size, &w);
    if (!w) return 0;
    const int pct = economy::homePrices();
    const int64_t v = economy::priceNow(w->district, base);
    return pct == 100 ? v : std::max<int64_t>(1000, v * pct / 100 / 100 * 100);
}
// Open land for all of it: fairly level, under the sky, no road, no water, no building, nobody's home or garage drive, no other lot.
bool fits(const Place& p, std::string* why) {
    const auto no = [&](const char* w) { if (why) *why = w; return false; };
    const float side = float(kSides[p.size]), half = side / 2;
    for (const MissionPlace& m : kMissionPlaces) if (std::hypot(p.at.x - m.x, p.at.y - m.y) < m.r + half) return no("a story mission takes place there");
    for (const Home& h : g_homes) {
        if (h.rv || (h.lot && !owned(h)) || std::hypot(h.origin.x - p.at.x, h.origin.y - p.at.y) > 90.f) continue;
        if (h.lot ? std::hypot(h.origin.x - p.at.x, h.origin.y - p.at.y) < (std::sqrt(h.area) + side) * 0.6f : onFootprint(h, game::vec(p.at.x, p.at.y, h.origin.z + h.lz + 1.f), half + 3.f))
            return no(h.lot ? "it's part of a lot of yours" : "too close to a house");
    }
    if (INTERIOR::GET_INTERIOR_AT_COORDS(p.at)) return no("that's inside a building");
    const int n = kSides[p.size] / 2;  // every two metres
    float lo = 1e9f, hi = -1e9f;
    int covered = 0, crossed = 0;
    std::vector<Vector3> row;
    for (int iy = 0; iy <= n; ++iy) {
        std::vector<Vector3> now;
        for (int ix = 0; ix <= n; ++ix) {
            Vector3 g = pointOf(p, -half + float(ix) * 2.f, -half + float(iy) * 2.f);
            float z = 0;
            if (!game::groundZ(game::vec(g.x, g.y, p.at.z + 2.2f), &z) || std::fabs(z - p.at.z) > 1.6f) return no("too steep");
            g.z = z, lo = std::min(lo, z), hi = std::max(hi, z);
            if (PATHFIND::IS_POINT_ON_ROAD(g, Entity{})) return no("on a road");
            if (underWater(g)) return no("in the water");
            if (garages::onDrive(g)) return no("on a garage's drive");
            if (rayHit17(game::vec(g.x, g.y, z + 0.6f), game::vec(g.x, g.y, z + 14.f), nullptr)) ++covered;
            // across, at chest height: a wall, a fence (chain-link too), a tree's trunk
            const auto across = [&](const Vector3& a, const Vector3& b) { return build::probe(a, b, 17, game::me(), 4).ok; };
            if (ix && across(game::vec(now.back().x, now.back().y, now.back().z + 1.1f), game::vec(g.x, g.y, z + 1.1f))) ++crossed;
            if (iy && across(game::vec(row[size_t(ix)].x, row[size_t(ix)].y, row[size_t(ix)].z + 1.1f), game::vec(g.x, g.y, z + 1.1f))) ++crossed;
            now.push_back(g);
        }
        row.swap(now);
    }
    if (hi - lo > 0.5f + side * 0.05f) return no("too steep");
    if (crossed > 2 || covered > 1 + (n + 1) * (n + 1) / 12) return no("something stands on it");  // (a palm or two is fine; a fence across it meets more lines)
    for (const doors::PoolVeh& v : doors::poolVehicles()) {  // a car park: the cars there would come back into your living room
        const float dx = v.at.x - p.at.x, dy = v.at.y - p.at.y, c = std::cos(p.turn), s = std::sin(p.turn);
        if (std::fabs(v.at.z - p.at.z) < 4.f && std::fabs(dx * c + dy * s) < half + 1.f && std::fabs(dy * c - dx * s) < half + 1.f) return no("a car stands on it");
    }
    return true;
}
// In front of you, its near edge a step away; turned or moved a little where that fits better. Worker fiber: a try a frame.
bool find(int size, Place* out, std::string* why) {
    const Vector3 me = game::coords(game::me());
    const float look = game::heading(game::me()), half = float(kSides[size]) / 2;
    std::string first;
    for (const float more : {1.2f, 4.f, 8.f})
        for (const float turn : {0.f, 0.35f, -0.35f, 0.8f, -0.8f}) {
            const float a = look + turn, d = half + more;
            Place p;
            p.at = game::vec(me.x - std::sin(a) * d, me.y + std::cos(a) * d, me.z - 1.f), p.turn = a, p.size = size;
            float z = 0;
            std::string w = "too steep";
            if (game::groundZ(game::vec(p.at.x, p.at.y, me.z + 2.f), &z) && std::fabs(z - (me.z - 1.f)) < 2.2f) {
                p.at.z = z;
                if (fits(p, &w)) { p.when = util::now(), *out = p; return true; }
            }
            if (first.empty()) first = w;
            WAIT(0);
        }
    if (why) *why = first.empty() ? "no open land" : first;
    return false;
}
// ---- its corners: four cones, while you look at it or build on it ----
void marksOff() { for (Entity& e : g_marks) if (game::exists(e)) game::deleteEntity(e), e = Entity{}; g_marksUntil = 0; }
void marksOn(const Place& p, double secs) {  // worker fiber
    constexpr const char* kCone = "prop_am_beach_cone_01a";
    marksOff();
    const uint64_t key = util::modelKey(kCone);
    if (!game::loadModel(key, 4000)) return util::log("lots: no cones");
    const float half = float(kSides[p.size]) / 2;
    for (int k = 0; k < 4; ++k) {
        Vector3 c = pointOf(p, (k & 1 ? half : -half), (k & 2 ? half : -half));
        float z = 0;
        if (game::groundZ(game::vec(c.x, c.y, p.at.z + 2.2f), &z)) c.z = z;
        std::string why;
        if (!vspawn::object(key, c, &g_marks[k], &why)) { util::log("lots: cone: %s", why.c_str()); continue; }
        parts::made(g_marks[k].a, g_marks[k].b, key);
        ENTITY::FREEZE_ENTITY_POSITION(g_marks[k], TRUE), ENTITY::SET_ENTITY_COLLISION(g_marks[k], FALSE, FALSE, FALSE);
    }
    game::releaseModel(key);
    g_marksFor = p, g_marksUntil = util::now() + secs;
}
Place placeOf(const Home& h) {
    Place p;
    p.at = h.origin, p.turn = h.turn;
    for (int k = 0; k < 3; ++k) if (std::fabs(std::sqrt(h.area) - float(kSides[k])) < 0.6f) p.size = k;
    return p;
}
void streetCars(const Home& h, bool on) {  // the places where the game puts parked cars, on this land and at its kerb
    const float r = std::sqrt(h.area) / 2 * 1.3f;
    VEHICLE::SET_ALL_VEHICLE_GENERATORS_ACTIVE_IN_AREA(game::vec(h.origin.x - r, h.origin.y - r, h.origin.z - 3.f), game::vec(h.origin.x + r, h.origin.y + r, h.origin.z + 4.f), on ? TRUE : FALSE, FALSE);
}
std::map<std::string, double> g_carless;  // when they were last switched off there
void streetAgain(const Home& h) { if (g_carless.erase(h.id)) streetCars(h, true); }  // sold
// Your land isn't a car park any more: cars the street leaves standing on it go (nobody in them, never driven by you), and it makes no new ones there
void noStreetCars(double now) {
    static double next = 0;
    if (now < next || CAM::IS_SCREEN_FADED_OUT()) return;
    next = now + 3.0;
    const Vector3 me = game::coords(game::me());
    for (const Home& h : g_homes) {
        if (!h.lot || !owned(h) || game::dist(me, h.origin) > 160.f) continue;
        const float half = std::sqrt(h.area) / 2, c = std::cos(h.turn), s = std::sin(h.turn);
        if (now - g_carless[h.id] > 60.0) g_carless[h.id] = now, streetCars(h, false);
        const auto on = [&](const Vector3& at) {
            const float dx = at.x - h.origin.x, dy = at.y - h.origin.y;
            return std::fabs(at.z - h.origin.z) < 5.f && std::fabs(dx * c + dy * s) < half + 2.4f && std::fabs(dy * c - dx * s) < half + 2.4f;
        };
        // Asking for them by handle costs one of the game's handles each: only when others stand there than last time (your own car may stay for days)
        double there = 0;
        for (const doors::PoolVeh& v : doors::poolVehicles()) if (on(v.at)) there += 1000.0 + std::round(v.at.x * 2) * 0.37 + std::round(v.at.y * 2) * 0.73;
        static std::map<std::string, double> last;
        if (there == 0 || last[h.id] == there) continue;
        last[h.id] = there;
        bool stay = true;
        for (Vehicle v : game::nearbyVehicles(160.f, 64)) {
            if (!on(game::coords(v))) continue;
            const uint32_t pop = uint32_t(ENTITY::GET_ENTITY_POPULATION_TYPE(v));
            if (pop < 1 || pop > 5 || ENTITY::IS_ENTITY_A_MISSION_ENTITY(v) || game::spawnedByKerosene(v) || v == game::vehicle()) continue;
            if (VEHICLE::GET_VEHICLE_MODEL_NUMBER_OF_SEATS(ENTITY::GET_ENTITY_MODEL(v)) < 1) continue;  // a trailer: you may have brought it
            if (ENTITY::GET_ENTITY_SPEED(v) > 0.3f || !VEHICLE::IS_VEHICLE_SEAT_FREE(v, -1)) { stay = false; continue; }  // looked at again when it stands empty
            util::log("lots: a street car (population %u) on %s: gone", pop, h.label.c_str());
            game::deleteEntity(v);
        }
        if (!stay) last[h.id] = 0;
    }
}
void tick(double now) {
    noStreetCars(now);
    static double next = 0;
    if (now < next) return;
    next = now + 0.5;
    const bool building = build::g_on && build::g_home >= 0 && g_homes[size_t(build::g_home)].lot;
    if (building && !g_marking && now > g_marksUntil - 5.0) {
        const Place p = placeOf(g_homes[size_t(build::g_home)]);
        if (p.size >= 0) {
            if (g_marksUntil > 0 && game::dist(p.at, g_marksFor.at) < 0.1f) g_marksUntil = now + 20.0;
            else jobs::post("the lot's corners", [p, mark = parts::held(g_marking)] { marksOn(p, 20.0); });
        }
    }
    if (g_marksUntil > 0 && now > g_marksUntil && !g_marking) marksOff();
}
// ---- buying and selling ----
std::string cant() {  // why not now, "" when it can be looked for
    const Ped me = game::me();
    if (g_looking) return "Still looking at the land";
    if (story::on()) return "Not during a mission";
    if (homeYouAreIn() >= 0 || INTERIOR::GET_INTERIOR_FROM_ENTITY(me)) return "Outside, on open land";
    if (PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE)) return "Get out and stand at the edge of the land";
    if (PLAYER::GET_PLAYER_WANTED_LEVEL(me) > 0) return "Lose the police first";
    if (yoursNow() >= places()) return util::fmt("You have %d lots already: sell one first", places());
    return "";
}
std::string show(int size) {
    const std::string no = cant();
    if (!no.empty()) return no;
    if (!jobs::post("a lot to look at", [size, mark = parts::held(g_looking)] {
            Place p;
            std::string why;
            if (!find(size, &p, &why)) return util::log("lots: none here: %s", why.c_str()), util::notify("No room for a lot here: %s. Stand at the edge of open, level land and look at it", why.c_str());
            g_shown = p, phone::touch();
            marksOn(p, 45.0);
            util::log("lots: %d m at %.1f %.1f %.1f turned %.2f, %lld", kSides[size], p.at.x, p.at.y, p.at.z, p.turn, (long long)priceAt(p.at, size));
            util::notify("%d x %d m between the cones: %s. Buy it in Real Estate, under Empty Lots", kSides[size], kSides[size], money(priceAt(p.at, size)).c_str());
        })) return "Too much is going on: try again in a moment";
    return "Looking at the land in front of you";
}
bool marked(int size) {  // the cones still stand for land you're at
    return g_shown.size == size && util::now() - g_shown.when < 300.0 && game::dist(g_shown.at, game::coords(game::me())) < float(kSides[size]) + 12.f;
}
std::string buy(int size, int64_t said) {  // SAID: the price on the button; the land in front of you can cost another than where you stand
    const std::string no = cant();
    if (!no.empty()) return no;
    const std::string poor = cantAfford(said > 0 ? said : priceAt(game::coords(game::me()), size));
    if (!poor.empty()) return poor;
    if (!jobs::post("buy a lot", [size, said, mark = parts::held(g_looking)] {
            Place p;
            std::string why;
            if (marked(size) && fits(g_shown, &why)) p = g_shown;
            else if (!find(size, &p, &why)) return util::notify("No room for a lot here: %s", why.c_str());
            Home* h = nullptr;
            for (Home& x : g_homes) if (x.lot && !owned(x)) { h = &x; break; }
            const Home* near1 = nullptr;
            const int64_t base = basePrice(p.at, size, &near1), price = priceAt(p.at, size);
            if (!h || !near1 || price <= 0) return util::notify("There's no land for sale here");
            if (said > 0 && said != price) {
                g_shown = p, phone::touch(), marksOn(p, 45.0);
                return util::notify("The land between the cones costs %s. Press Buy again if you want it", money(price).c_str());
            }
            const int scale = economy::homePrices();
            const std::string district = near1->district, region = near1->region;
            std::string how;
            if (!pay(price, &how)) return util::notify("%s", how.c_str());
            g_ini.set("lot." + h->id, util::fmt("%.3f|%.3f|%.3f|%.4f|%d|%lld|%s|%s", p.at.x, p.at.y, p.at.z, p.turn, kSides[size], (long long)base, district.c_str(), region.c_str()));
            g_ini.set("scale." + h->id, scale != 100 ? std::to_string(scale) : std::string());
            g_ini.seti("own." + h->id, 1), g_ini.set("paid." + h->id, std::to_string(price));
            lotRead(*h);
            saveIni(), updateBlips(), phone::touch(), ui::refresh();
            g_shown = Place{};
            marksOn(p, 40.0);
            util::log("lots: %s bought: %d m at %.1f %.1f %.1f turned %.2f, %lld", h->id.c_str(), kSides[size], p.at.x, p.at.y, p.at.z, p.turn, (long long)price);
            util::notify("%s is yours for %s (%s). Build on it: walls, floors and fences are in the Furniture app, Rearrange House puts them up", h->label.c_str(), money(price).c_str(), how.c_str());
        })) return "Too much is going on: try again in a moment";
    return "Buying the land in front of you";
}
// "land": what a lot costs where you stand
std::string json() {
    const Vector3 at = game::coords(game::me());
    const Home* w = nullptr;
    basePrice(at, 0, &w);
    std::string s = util::fmt("{\"have\":%d,\"most\":%d,\"area\":%s,\"sizes\":[", yoursNow(), places(), phone::js(w ? w->district : "").c_str());
    for (int k = 0; k < 3; ++k) s += util::fmt("%s[%s,%d,%lld]", k ? "," : "", phone::js(kNames[k]).c_str(), kSides[k], (long long)priceAt(marked(k) ? g_shown.at : at, k));
    return s + "]}";
}
std::string dispatch(const std::string& what) {  // show:1 | buy:1[:the price on the button]
    const size_t c = what.find(':'), c2 = c == std::string::npos ? c : what.find(':', c + 1);
    const int size = c == std::string::npos ? -1 : atoi(what.c_str() + c + 1);
    if (size < 0 || size > 2) return "Which size?";
    return what.compare(0, c, "show") == 0 ? show(size) : what.compare(0, c, "buy") == 0 ? buy(size, c2 == std::string::npos ? 0 : atoll(what.c_str() + c2 + 1)) : "?";
}
std::string lab(const std::string& arg) {  // show:1 | buy:1 | state | off
    if (arg == "off") return marksOff(), "cones away";
    if (arg != "state") return dispatch(arg);
    std::string s = json();
    for (const Home& h : g_homes) if (h.lot && owned(h)) s += util::fmt("; %s %s %.1f %.1f %.1f turn %.2f, %.0f m2, %lld", h.id.c_str(), h.label.c_str(), h.origin.x, h.origin.y, h.origin.z, h.turn, h.area, (long long)priceOf(h));
    if (g_shown.size >= 0) s += util::fmt("; shown %d m at %.1f %.1f %.1f", kSides[g_shown.size], g_shown.at.x, g_shown.at.y, g_shown.at.z);
    return s;
}
}  // namespace lots
