// snap.h: building pieces click together (v1.26): a wall, a floor or a fence held near another one turns square to it and moves flush with it, end to end,
// round a corner, or in line with it across the gap for a door. Only sums, nothing of the game: tests/snap-test.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace snap {
struct Block {
    float x, y, hd;          // the model's origin on the map, its heading (radians)
    float x0, y0, x1, y1;    // its footprint round the origin, in its own axes
    float z0, z1;            // its bottom and top in the world
    int kind;                // the same kind (walls with walls): brought to the same height too
};
struct Result { bool ok = false; float x = 0, y = 0, hd = 0, dz = 0; bool touching = false; };
inline float wrap(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }
// reach: how far it moves at most to touch; across: how wide a gap may be that it's still brought in line over
inline Result to(const Block& a, const std::vector<Block>& others, float reach = 0.3f, float across = 3.2f) {
    Result best;
    float bestCost = 1e9f;
    const float ca = std::cos(a.hd), sa = std::sin(a.hd), ax = (a.x0 + a.x1) / 2, ay = (a.y0 + a.y1) / 2;
    const float midX = a.x + ax * ca - ay * sa, midY = a.y + ax * sa + ay * ca;
    for (const Block& b : others) {
        const float rel = wrap(a.hd - b.hd), quarter = std::round(rel / 1.57079633f), off = std::fabs(rel - quarter * 1.57079633f);
        if (off > 0.21f) continue;  // more than 12 degrees off square: it's meant so
        const float cb = std::cos(b.hd), sb = std::sin(b.hd), wx = midX - b.x, wy = midY - b.y;
        const float mx = wx * cb + wy * sb, my = -wx * sb + wy * cb;  // its middle in the other's axes
        float hx = (a.x1 - a.x0) / 2, hy = (a.y1 - a.y0) / 2;
        if (int(std::fabs(quarter)) % 2) std::swap(hx, hy);
        const bool stacked = a.z0 > b.z1 - 0.06f || a.z1 < b.z0 + 0.06f;  // on top of it: edges in line, over it as you like
        // the moves worth a look along one axis: end to end (two), edges in line (two), middles in line; the last is staying put
        const auto moves = [](float m, float h, float lo, float hi, float* s) { s[0] = hi - (m - h), s[1] = lo - (m + h), s[2] = lo - (m - h), s[3] = hi - (m + h), s[4] = (lo + hi) / 2 - m, s[5] = 0; };
        float sx[6], sy[6];
        moves(mx, hx, b.x0, b.x1, sx), moves(my, hy, b.y0, b.y1, sy);
        for (int i = 0; i < 6; ++i)
            for (int j = 0; j < 6; ++j) {
                if (i == 5 && j == 5) continue;
                if (std::fabs(sx[i]) > reach || std::fabs(sy[j]) > reach) continue;
                const float nx = mx + sx[i], ny = my + sy[j];
                const float gx = std::max(b.x0 - (nx + hx), (nx - hx) - b.x1), gy = std::max(b.y0 - (ny + hy), (ny - hy) - b.y1);  // under 0: that much into each other
                if (!stacked && gx < -0.03f && gy < -0.03f) continue;
                if (!stacked && gx > -0.02f && gy > -0.02f) continue;  // corner to corner: nobody builds like that
                const bool touching = gx < 0.01f && gy < 0.01f;
                if (!touching && (stacked || std::max(gx, gy) > across || std::min(gx, gy) > 0.01f)) continue;  // in line across a gap, not off to a corner
                if (!touching && i != 2 && i != 3 && i != 4 && j != 2 && j != 3 && j != 4) continue;
                // staying put along an axis costs a little, so that a corner is met when there's one near; middles are the least likely wish
                const auto cost = [&](int k, float s) { return k == 5 ? reach * 0.75f : std::fabs(s) + (k == 4 ? 0.02f : 0.f); };
                const float c = cost(i, sx[i]) + cost(j, sy[j]) + (touching ? 0.f : 2.f) + off * 0.1f;
                if (c >= bestCost) continue;
                bestCost = c;
                const float hd = b.hd + quarter * 1.57079633f, ch = std::cos(hd), sh = std::sin(hd);
                const float px = b.x + nx * cb - ny * sb, py = b.y + nx * sb + ny * cb;
                best.ok = true, best.touching = touching, best.hd = hd;
                best.x = px - (ax * ch - ay * sh), best.y = py - (ax * sh + ay * ch);
                best.dz = a.kind == b.kind && std::fabs(b.z0 - a.z0) < 0.35f ? b.z0 - a.z0 : 0.f;
            }
    }
    return best;
}
}  // namespace snap
