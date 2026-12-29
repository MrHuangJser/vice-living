// scan3d.h: a home measured in 3D (v1.26, for the room viewer in tools\room-viewer; lab: homes scan3d). Part of homes.cpp. From the middle
// of the home the job walks through it in its mind, a metre at a time, stairs too, and from each spot looks 700 ways at once: what the lines
// meet is kept, a point every 6 cm, with the way it faces and what it is. Then the size and place of everything standing in it.
// scan-PLAN.bin: "VLS1", points (u32), things' length in bytes (u32); a point: x y z in cm (i16), the way it faces *127 (3 x i8), what (u8);
// What: 0 the building, 1 a thing that stays, 2 one that a design with "clear = 1" puts away first, 3 a door.
// then a line for each thing: kind|model key|name|x|y|z|heading|x0,y0,z0,x1,y1,z1. All in the plan's own metres (as home designs).
namespace scan3d {
enum What : uint8_t { Building = 0, Fixed = 1, Loose = 2, Door = 3 };
bool inPlan(const Home& h, const Vector3& p, float more) {
    const bool floors = h.kind != "Apartment" && h.kind != "Trailer" && !h.rv && !h.motel;  // (as clearHouse: over a flat is somebody else's, over a trailer its roof)
    if (p.z < h.lz - 2.0f || p.z > h.lz + (floors ? 9.5f : 3.3f)) return false;
    for (const Room& r : h.roomList) if (std::fabs(p.x - r.x) <= r.w / 2 + more && std::fabs(p.y - r.y) <= r.d / 2 + more) return true;
    return false;
}
// As high as a door, thin, and it turns round its edge or slides
bool doorLike(uint64_t key) {
    const Box b = modelBox(key);
    const float w = std::max(b.x1 - b.x0, b.y1 - b.y0), d = std::min(b.x1 - b.x0, b.y1 - b.y0), t = b.z1 - b.z0;
    return b.ok && t > 1.85f && t < 2.8f && d < 0.32f && w > 0.55f && w < 1.6f;
}
void run(int hi, const std::vector<Vector3>& more = {}) {  // more: other places to start from (a deck an open-air stair leads to), on the plan
    const Home& h = g_homes[size_t(hi)];
    const double t0 = util::now();
    // what the game itself counts as this home: our list of rooms may be missing some (v1.26: that's what it's there to find out)
    const int inside = INTERIOR::GET_INTERIOR_FROM_ENTITY(game::me());
    const auto here = [inside](const Vector3& p) { return inside && INTERIOR::GET_INTERIOR_FROM_COLLISION(p) == inside; };
    const auto cell = [](const Vector3& p, float s) { return (int64_t(std::floor(p.x / s)) & 0x1FFFFF) << 42 | (int64_t(std::floor(p.y / s)) & 0x1FFFFF) << 21 | (int64_t(std::floor(p.z / s)) & 0x1FFFFF); };
    std::unordered_set<int64_t> been, have;
    struct Step { Vector3 p; float floor; };  // floor: how high the last one was
    std::vector<Step> todo{{designs::local(h, game::coords(game::me())), -999.f}};
    for (const Vector3& p : more) todo.push_back({p, -999.f});
    size_t spots = 0;
    const bool mess = !tidyNow(hi) && messNow(hi) > 0;  // the last owner's mess isn't part of the layout: away while it's measured (a design tidies up first too)
    if (mess) tidyToggle(hi), WAIT(2500);
    std::vector<Entity> goes;
    { designs::Design d; d.plan = h.design; designs::clearHouse(d, h, &goes); }  // (it only says which)
    std::string pts;
    uint32_t n = 0;
    int lines = 0;
    std::map<std::pair<uint64_t, uint64_t>, uint8_t> kinds;
    std::vector<Entity> met;  // every thing a line met, the building's own shelves and sinks too
    const auto what = [&](const Entity& e) -> uint8_t {
        if (!game::exists(e)) return Building;
        const auto it = kinds.find({e.a, e.b});
        if (it != kinds.end()) return it->second;
        const uint64_t key = game::modelOf(e);
        if (std::find(goes.begin(), goes.end(), e) != goes.end()) {
            met.push_back(e);
            return kinds[{e.a, e.b}] = Loose;
        }
        if (!ENTITY::IS_ENTITY_AN_OBJECT(e)) {  // part of the building: its walls and floors, but its shelves, sinks and kitchens as well
            const Box b = modelBox(key);
            const bool thing = b.ok && std::max(b.x1 - b.x0, b.y1 - b.y0) < 3.2f && b.z1 - b.z0 < 2.3f && std::min(b.x1 - b.x0, b.y1 - b.y0) > 0.1f;
            if (thing) met.push_back(e);
            return kinds[{e.a, e.b}] = thing ? Fixed : Building;
        }
        met.push_back(e);
        const std::string name = [&] { const auto m = modelNames().find(key); return m == modelNames().end() ? std::string() : m->second; }();
        return kinds[{e.a, e.b}] = name.find("door") != std::string::npos ? Door : Fixed;
    };
    constexpr int kWays = 700;
    for (size_t k = 0; k < todo.size() && spots < 1400; ++k) {
        const Vector3 p = todo[k].p;
        Vector3 floor{};
        const Vector3 up = world(h, p.x, p.y, p.z, 1);
        if (!rayHit17(up, game::vec(up.x, up.y, up.z - 2.2f), &floor)) continue;
        Vector3 at = p;  // 1.3 m above whatever is there: the floor, a stair, a table
        const float low = p.z - (up.z - floor.z), step = low - todo[k].floor;
        at.z = low + 1.3f;
        // under a ceiling it may go up a stair, a table, or down; with the sky above only along the same floor (a terrace, never the roof)
        if (todo[k].floor > -900.f && (step > 0.95f || (std::fabs(step) > 0.35f && !build::probe(floor, game::vec(floor.x, floor.y, floor.z + 7.f), 1, game::me()).ok))) continue;
        if (!(inPlan(h, at, 0.2f) || here(world(h, at.x, at.y, at.z, 1))) || !been.insert(cell(at, 0.7f)).second) continue;
        ++spots;
        const Vector3 from = world(h, at.x, at.y, at.z, 1);
        for (int w = 0; w < kWays; ++w) {
            const float z = 1.f - 2.f * (float(w) + 0.5f) / kWays, r = std::sqrt(1.f - z * z), a = 2.39996323f * float(w) + float(k) * 0.71f;
            const Vector3 d = game::vec(r * std::cos(a), r * std::sin(a), z);
            const build::Hit hit = build::probe(from, game::vec(from.x + d.x * 13.f, from.y + d.y * 13.f, from.z + d.z * 13.f), 1 | 16, game::me());
            if (++lines % 260 == 0) { WAIT(0); if (homeYouAreIn() != hi) return util::log("homes: scan3d: you left"); }
            if (!hit.ok) continue;
            const Vector3 q = designs::local(h, hit.at);
            if (have.count(cell(q, 0.06f))) continue;
            if (!inPlan(h, q, 0.7f) && !here(game::vec(hit.at.x + hit.normal.x * 0.3f, hit.at.y + hit.normal.y * 0.3f, hit.at.z + hit.normal.z * 0.3f))) continue;
            have.insert(cell(q, 0.06f));
            const float c = std::cos(-h.turn), s = std::sin(-h.turn);
            const int16_t xyz[3] = {int16_t(std::lround(q.x * 100)), int16_t(std::lround(q.y * 100)), int16_t(std::lround(q.z * 100))};
            const int8_t nr[3] = {int8_t(std::lround((hit.normal.x * c - hit.normal.y * s) * 127)), int8_t(std::lround((hit.normal.x * s + hit.normal.y * c) * 127)), int8_t(std::lround(hit.normal.z * 127))};
            const uint8_t kind = what(hit.e);
            pts.append(reinterpret_cast<const char*>(xyz), 6), pts.append(reinterpret_cast<const char*>(nr), 3), pts.push_back(char(kind)), ++n;
        }
        for (const auto& [dx, dy] : std::initializer_list<std::pair<float, float>>{{1.f, 0.f}, {-1.f, 0.f}, {0.f, 1.f}, {0.f, -1.f}}) {
            const Vector3 to = world(h, at.x + dx, at.y + dy, at.z + 0.2f, 1), lo = world(h, at.x, at.y, at.z + 0.2f, 1);
            if (!rayHit17(lo, to, nullptr)) { todo.push_back({game::vec(at.x + dx, at.y + dy, at.z + 0.2f), low}); continue; }
            // a closed door isn't the end of the home: on behind it, if there's floor
            const build::Hit shut = build::probe(lo, to, 16, game::me());
            if (!shut.ok || !game::exists(shut.e) || !doorLike(game::modelOf(shut.e))) continue;
            const Vector3 q = designs::local(h, shut.at);
            todo.push_back({game::vec(q.x + dx * 0.6f, q.y + dy * 0.6f, at.z + 0.2f), low});
        }
    }
    std::string things;
    std::vector<Entity> list = build::houseThings(h, h.kind != "Apartment" && h.kind != "Trailer" && !h.rv && !h.motel);
    for (const Entity& e : met) if (std::find(list.begin(), list.end(), e) == list.end()) list.push_back(e);
    for (size_t k = 0; k < list.size(); ++k) {
        const Entity e = list[k];
        if (!game::exists(e)) continue;
        const uint64_t key = game::modelOf(e);
        const Vector3 p = designs::local(h, game::coords(e));
        const Box b = modelBox(key);
        const auto m = modelNames().find(key);
        const uint8_t w = what(e);
        things += util::fmt("%s|%016llX|%s|%.3f|%.3f|%.3f|%.3f|%.2f,%.2f,%.2f,%.2f,%.2f,%.2f\n", w == Door ? "door" : w == Loose ? "loose" : ENTITY::IS_ENTITY_AN_OBJECT(e) ? "fixed" : "part", (unsigned long long)key,
                            m == modelNames().end() ? "" : m->second.c_str(), p.x, p.y, p.z, game::heading(e) - h.turn, b.x0, b.y0, b.z0, b.x1, b.y1, b.z1);
    }
    if (mess) tidyToggle(hi);
    std::string out = "VLS1";
    const uint32_t len = uint32_t(things.size());
    out.append(reinterpret_cast<const char*>(&n), 4), out.append(reinterpret_cast<const char*>(&len), 4);
    util::writeFile(util::dataDir() + L"scan-" + util::toWide(h.design) + L".bin", out + pts + things);
    util::log("homes: scan3d: %s: %u points from %zu spots, %d lines, %zu things go, %.1f s", h.design.c_str(), n, spots, lines, goes.size(), util::now() - t0);
}
}  // namespace scan3d
