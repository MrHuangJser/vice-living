// The sums of src/snap.h, without the game:  cl /EHsc /std:c++17 tests\snap-test.cpp && snap-test
#include "../src/snap.h"
#include <cstdio>
using namespace snap;
int bad = 0;
void is(const char* what, const Result& r, bool ok, float x, float y, float hd, float dz = 0) {
    const bool good = r.ok == ok && (!ok || (std::fabs(r.x - x) < 0.006f && std::fabs(r.y - y) < 0.006f && std::fabs(wrap(r.hd - hd)) < 0.002f && std::fabs(r.dz - dz) < 0.002f));
    if (!good) ++bad;
    std::printf("%s  %s: %d %.3f %.3f turned %.3f, %.2f up%s\n", good ? "PASS" : "FAIL", what, r.ok, r.x, r.y, r.hd, r.dz, r.touching ? ", touching" : "");
}
int main() {
    const float q = 1.57079633f;
    const Block wall{0, 0, 0, -1.5f, -0.1f, 1.5f, 0.1f, 0, 3, 1};  // 3 m along x, 20 cm thick
    auto at = [&](float x, float y, float hd, float z = 0) { Block b = wall; b.x = x, b.y = y, b.hd = hd, b.z0 = z, b.z1 = z + 3; return b; };
    is("end to end", to(at(3.15f, 0.08f, 0.05f), {wall}), true, 3.f, 0.f, 0.f);
    is("the other end, turned half round", to(at(-3.2f, -0.1f, 3.1f), {wall}), true, -3.f, 0.f, 2 * q);
    is("a corner: its end against the wall's side, flush with the wall's end", to(at(1.35f, 1.7f, q + 0.04f), {wall}), true, 1.4f, 1.6f, q);
    is("off square: left alone", to(at(3.1f, 0.f, 0.5f), {wall}), false, 0, 0, 0);
    is("too far: left alone", to(at(3.f, 5.f, 0.f), {wall}), false, 0, 0, 0);
    is("in line across a doorway", to(at(4.2f, 0.12f, 0.02f), {wall}), true, 4.2f, 0.f, 0.f);
    is("level with its neighbour on a slope", to(at(3.05f, 0.f, 0.f, 0.2f), {wall}), true, 3.f, 0.f, 0.f, -0.2f);
    is("never into it", to(at(0.2f, 0.05f, 0.f), {wall}), true, 0.f, 0.2f, 0.f);
    const Block slab{10, 10, 0.3f, -2.5f, -2.5f, 2.5f, 2.5f, 0, 0.3f, 2};
    Block on = at(0, 0, 0.3f, 0.3f);
    on.x = 10 + 0.1f * std::cos(0.3f) + 2.3f * std::sin(0.3f), on.y = 10 + 0.1f * std::sin(0.3f) - 2.3f * std::cos(0.3f);
    is("a wall on a floor's edge", to(on, {slab}), true, 10 + 2.4f * std::sin(0.3f), 10 - 2.4f * std::cos(0.3f), 0.3f);
    // a model whose origin is at its end
    Block off = at(0, 0, 0);
    off.x0 = 0, off.x1 = 3, off.x = 1.6f, off.y = 0.05f;
    is("a model with its origin at one end", to(off, {wall}), true, 1.5f, 0.f, 0.f);
    std::printf("%s\n", bad ? "some failed" : "all fit");
    return bad;
}
