// The mod's messages in the corner (v1.26). ViceHook's own box is as wide as a third of the screen and no wider, so a longer sentence ran out of
// it over the picture, and it went after four seconds however much there was to read. This one breaks lines, stays as long as the text takes,
// and waits while the screen is black (a trip, a load). The measuring of text is Kerosene's (MIT, src/ui.cpp).
#include "kerosene.h"
#include "lang.h"
#include <deque>
#include <mutex>
namespace notes {
namespace {
const float kAdvance[95] = {
    0.275f, 0.313f, 0.459f, 0.592f, 0.563f, 0.851f, 0.833f, 0.272f, 0.347f, 0.347f, 0.442f, 0.699f, 0.253f, 0.403f, 0.253f, 0.425f, 0.563f, 0.563f, 0.563f, 0.563f,
    0.563f, 0.563f, 0.563f, 0.563f, 0.563f, 0.563f, 0.253f, 0.253f, 0.699f, 0.699f, 0.699f, 0.441f, 0.954f, 0.684f, 0.618f, 0.622f, 0.725f, 0.523f, 0.509f, 0.703f,
    0.747f, 0.300f, 0.416f, 0.626f, 0.498f, 0.937f, 0.776f, 0.757f, 0.596f, 0.757f, 0.635f, 0.551f, 0.565f, 0.711f, 0.652f, 0.981f, 0.633f, 0.589f, 0.595f, 0.347f,
    0.417f, 0.347f, 0.699f, 0.415f, 0.299f, 0.528f, 0.609f, 0.474f, 0.609f, 0.535f, 0.360f, 0.609f, 0.590f, 0.270f, 0.270f, 0.538f, 0.270f, 0.898f, 0.592f, 0.603f,
    0.609f, 0.609f, 0.381f, 0.435f, 0.372f, 0.592f, 0.521f, 0.772f, 0.521f, 0.520f, 0.470f, 0.347f, 0.297f, 0.347f, 0.699f,
};
uint32_t nextCp(const std::string& s, size_t& i) {
    const unsigned char c = (unsigned char)(s[i]);
    const size_t n = (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
    if (n == 1 || i + n > s.size()) return ++i, c;
    uint32_t cp = c & (0xFFu >> (n + 1));
    for (size_t k = 1; k < n; ++k) cp = cp << 6 | ((unsigned char)(s[i + k]) & 0x3F);
    i += n;
    return cp;
}
bool wide(uint32_t cp) { return cp >= 0x1100 && (cp <= 0x115F || cp >= 0x2E80); }
float advance(uint32_t cp) { return cp >= 32 && cp <= 126 ? kAdvance[cp - 32] : wide(cp) ? 1.f : cp >= 0x400 && cp < 0x530 ? 0.60f : cp == 0x2026 ? 0.852f : 0.567f; }
float g_shape = 9.f / 16.f;  // the window's height over its width
float width(const std::string& s, float size) {
    float em = 0;
    for (size_t i = 0; i < s.size();) em += advance(nextCp(s, i));
    return em * 1.03f * size * g_shape;
}
std::vector<std::string> lines(const std::string& t, float most, float size) {  // at the spaces; between the characters of Chinese, which has none
    std::vector<std::string> out;
    std::string cur;
    size_t i = 0;
    while (i < t.size()) {
        const size_t from = i;
        const bool one = wide(nextCp(t, i));
        while (!one && i < t.size() && t[i - 1] != ' ') { size_t k = i; if (wide(nextCp(t, k))) break; i = k; }
        const std::string piece = t.substr(from, i - from);
        if (!cur.empty() && width(cur + piece, size) > most + 0.002f) out.push_back(cur), cur.clear();
        if (!(cur.empty() && piece == " ")) cur += piece;
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}
struct Note { std::string text; double till = 0; };
std::deque<Note> g_notes;
std::mutex g_lock;
double g_ticked = -99;
constexpr float kSize = 0.0185f, kLine = 0.0255f, kLeft = 0.0165f, kBottom = 0.795f, kMost = 0.262f;
}  // namespace
// Any thread. False: nobody draws them at the moment (the game is just starting): ViceHook's box does
bool say(const char* text) {
    if (!text || !*text || util::now() - g_ticked > 2.0) return false;
    std::lock_guard<std::mutex> hold(g_lock);
    for (Note& n : g_notes) if (n.text == text) { n.till = 0; return true; }  // said again: it stays longer
    if (g_notes.size() > 12) g_notes.pop_front();
    g_notes.push_back(Note{text, 0});
    return true;
}
void tick(double now) {
    g_ticked = now;
    std::lock_guard<std::mutex> hold(g_lock);
    if (g_notes.empty() || CAM::IS_SCREEN_FADED_OUT()) return;
    static double measured = -99;
    if (now - measured > 3.0) {
        measured = now;
        RECT r{};
        const HWND w = GetForegroundWindow();
        DWORD pid = 0;
        if (w) GetWindowThreadProcessId(w, &pid);
        if (pid == GetCurrentProcessId() && GetClientRect(w, &r) && r.right > 64 && r.bottom > 64) g_shape = float(r.bottom) / float(r.right);
    }
    g_notes.erase(std::remove_if(g_notes.begin(), g_notes.end(), [&](const Note& n) { return n.till > 0 && now > n.till; }), g_notes.end());
    std::vector<std::vector<std::string>> all;  // the oldest that fit one over the other, four at most: the others wait for their turn
    float tall = 0;
    for (const Note& n : g_notes) {
        std::vector<std::string> l = lines(n.text, kMost, kSize);
        tall += float(l.size()) * kLine + 0.023f;
        if (!all.empty() && (all.size() >= 4 || kBottom - tall < 0.25f)) break;
        all.push_back(std::move(l));
    }
    float y = kBottom;
    for (size_t k = all.size(); k-- > 0;) {  // the newest of them at the bottom
        Note& n = g_notes[k];
        const std::vector<std::string>& l = all[k];
        if (n.till <= 0) n.till = now + std::clamp(2.8 + double(n.text.size()) * 0.05, 4.0, 11.0);
        float w = 0;
        for (const std::string& s : l) w = std::max(w, width(s, kSize));
        const float h = float(l.size()) * kLine + 0.016f, a = float(std::clamp((n.till - now) / 0.35, 0.0, 1.0));
        y -= h;
        drawRect(kLeft, y, 0.0028f, h, 0x2FD0A800u | uint32_t(255.f * a));
        drawRect(kLeft + 0.0028f, y, w + 0.018f, h, 0x0C0F1400u | uint32_t(214.f * a));
        for (size_t i = 0; i < l.size(); ++i) drawText(lang::rtl(l[i]).c_str(), kLeft + 0.0105f, y + 0.0075f + float(i) * kLine, kSize, 0xFFFFFF00u | uint32_t(255.f * a), 0);
        y -= 0.007f;
    }
}
void begin() { util::g_draw = say; }
}  // namespace notes
