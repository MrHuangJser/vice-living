#include "padkeys.h"

#include <atomic>

#include "kerosene.h"

namespace pads { bool readHid(util::Pad* io, int* family); }
namespace homes { void onKey(DWORD key, BOOL wasDown, BOOL isUp); }

namespace padkeys {
namespace {
struct Button { unsigned bit; DWORD vk; const char* control; };  // XInput's bit, ViceHook's key, the game's own control
const Button kButtons[] = {
    {0x0001, 0xCB, "INPUT_FRONTEND_UP"},     {0x0002, 0xCC, "INPUT_FRONTEND_DOWN"},   {0x0004, 0xCD, "INPUT_FRONTEND_LEFT"}, {0x0008, 0xCE, "INPUT_FRONTEND_RIGHT"},
    {0x0100, 0xC8, "INPUT_FRONTEND_LB"},     {0x0200, 0xC7, "INPUT_FRONTEND_RB"},     {0x1000, 0xC3, "INPUT_FRONTEND_ACCEPT"}, {0x2000, 0xC4, "INPUT_FRONTEND_CANCEL"},
    {0x4000, 0xC5, "INPUT_FRONTEND_X"},      {0x8000, 0xC6, "INPUT_FRONTEND_Y"},      {0x0010, 0xCF, ""},                    {0x0020, 0xD0, ""},
    {0x0040, 0xD1, ""},                      {0x0080, 0xD2, ""}};
constexpr int kN = int(sizeof kButtons / sizeof kButtons[0]);
constexpr double kLook = 0.08;  // how long ViceHook may take to say the same
struct Now { bool was = false, asked = false, ours = false, sure = false; double since = 0; } g_now[kN];
std::atomic<double> g_heard[256];
std::atomic<double> g_typed{-10};  // the last key of the keyboard, up or down: Enter is the game's ACCEPT as well
unsigned g_bits = 0, g_fake = 0;
double g_fakeUntil = 0;

unsigned byGame() {  // what the game takes for the buttons of the pad in the player's hands (whatever its make and the runner)
    if (PAD::IS_USING_KEYBOARD_AND_MOUSE(0)) return 0;
    static uint32_t control[kN] = {};
    unsigned b = 0;
    for (int i = 0; i < kN; ++i) {
        if (!*kButtons[i].control) continue;
        if (!control[i]) control[i] = util::joaat(kButtons[i].control);
        if (PAD::IS_CONTROL_PRESSED(0, control[i])) b |= kButtons[i].bit;
    }
    return b;
}
bool front() {  // a pad used in another window isn't meant for the game
    DWORD p = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &p);
    return p == GetCurrentProcessId();
}
void send(int i, bool up) {
    static bool said = false;
    if (!said) said = true, util::log("pads: ViceHook says nothing about this controller's buttons: Vice Living listens to it itself");
    homes::onKey(kButtons[i].vk, up, up);
}
}  // namespace

void heard(unsigned long vk) {
    if (vk >= VK_GAMEPAD_A && vk <= VK_GAMEPAD_RIGHT_THUMBSTICK_LEFT) g_heard[vk] = util::now();
    else g_typed = util::now();
}
bool held(unsigned bits) { return (g_bits & bits) != 0; }
void tick(double now) {
    for (int m : {VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2}) if (GetAsyncKeyState(m) & 0x8000) g_typed = util::now();  // (the mouse is no controller either)
    unsigned b = 0, seen = 0;  // seen: by our own reader, not only by the game
    if (front()) {
        util::Pad raw{};
        int family = -1;
        pads::readHid(&raw, &family);  // only what ViceHook's own layer doesn't show
        seen = raw.buttons, b = seen | byGame();
    }
    if (g_fakeUntil > 0) { if (now < g_fakeUntil) b |= g_fake, seen |= g_fake; else g_fakeUntil = 0; }
    g_bits = seen;
    for (int i = 0; i < kN; ++i) {
        Now& n = g_now[i];
        const bool down = (b & kButtons[i].bit) != 0;
        const auto silent = [&] { return g_heard[kButtons[i].vk] < n.since - 0.3 && (n.sure || g_typed < n.since - 0.5); };
        if (down && !n.was) n.since = now, n.asked = n.ours = n.sure = false;
        if (seen & kButtons[i].bit) n.sure = true;
        if (down && !n.asked && now - n.since >= kLook) {
            n.asked = true;
            if (silent()) n.ours = true, send(i, false);
        } else if (!down && n.was) {
            if (!n.asked && silent() && (n.sure || now - n.since > 0.04)) send(i, false), send(i, true);  // shorter than the look (one frame only, seen by the game alone: the mouse wheel)
            else if (n.ours) send(i, true);
            n.ours = false;
        }
        n.was = down;
        if (down && n.ours) g_bits |= kButtons[i].bit;
    }
}
std::string lab(const std::string& sub, const std::string& arg) {
    if (sub == "press") {  // press BITS MS: as if a pad only we can hear had them down
        int bits = 8, ms = 200;
        sscanf_s(arg.c_str(), "%i %i", &bits, &ms);
        g_fake = unsigned(bits), g_fakeUntil = util::now() + ms / 1000.0;
        return util::fmt("0x%x for %d ms", bits, ms);
    }
    std::string on;  // what the game itself reports now, also from the keyboard
    for (const Button& k : kButtons)
        if (*k.control) for (int group : {0, 2}) if (PAD::IS_CONTROL_PRESSED(group, util::joaat(k.control))) on += util::fmt(" %s/%d", k.control + 15, group);
    return util::fmt("buttons 0x%x, by the game 0x%x, %s, the game says:%s", g_bits, byGame(), PAD::IS_USING_KEYBOARD_AND_MOUSE(0) ? "keyboard" : "controller", on.empty() ? " none" : on.c_str());
}
}  // namespace padkeys
