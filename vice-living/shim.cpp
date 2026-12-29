// Vice Living: Kerosene's shared helpers (MIT, see LICENSE-Kerosene) are compiled into this mod; this file stands in for the
// Kerosene parts they call that this mod doesn't have: the on-screen menu (the phone apps are this mod's screen) and
// Kerosene's own features (freecam, noclip, ...), which from here are simply off.
#include "src/addons.h"
#include "kerosene.h"
#include <atomic>
#include <deque>

namespace ui {
Settings settings;
namespace {
std::deque<Menu> g_menus;  // pages the feature code builds; nothing draws them
}
Menu& Menu::action(std::string l, std::string d, std::function<void()> fn) { Item it; it.label = l; it.fn = fn; items.push_back(it); return *this; }
Menu& Menu::toggle(std::string l, bool*, std::string, std::function<void()>) { return *this; }
Menu& Menu::integer(std::string, int*, int, int, int, const char*, std::string, std::function<void()>) { return *this; }
Menu& Menu::real(std::string, float*, float, float, float, const char*, std::string, std::function<void()>) { return *this; }
Menu& Menu::list(std::string, int*, std::vector<std::string>, std::string, std::function<void()>) { return *this; }
Menu& Menu::link(std::string, int, std::string, std::function<void()>) { return *this; }
Menu& Menu::info(std::string, std::string, std::function<std::string()>) { return *this; }
Menu& Menu::exp() { return *this; }
Menu& Menu::na() { return *this; }
Menu& Menu::val(std::function<std::string()>) { return *this; }
Menu& Menu::right(std::function<void()>, std::string) { return *this; }
Menu& Menu::noWrap() { return *this; }
Menu& Menu::onEnter(std::function<void()>) { return *this; }
Menu& Menu::noSave() { return *this; }
Menu& Menu::quietRestore() { return *this; }
Menu& Menu::keyNames() { return *this; }
Menu& Menu::saveAs(std::string) { return *this; }
Menu& Menu::markNew(const char*) { return *this; }
Menu& Menu::rememberUnder(const char*) { return *this; }
Menu& Menu::photo(std::string) { return *this; }
int create(const char* title, const char*) { g_menus.emplace_back(); g_menus.back().title = title ? title : ""; return int(g_menus.size()) - 1; }
Menu& get(int id) { return g_menus.at(size_t(id)); }
void push(int) {}
void pop() {}
void open() {}
void close() {}
bool isOpen() { return false; }
void refresh() {}
// The game's window, as last seen in front: with another program there, texts were measured for that one's shape (found by yBRONZ3).
float winAspect() {
    static std::atomic<float> last{16.f / 9.f};
    RECT r{};
    DWORD pid = 0;
    const HWND w = GetForegroundWindow();
    if (w && GetWindowThreadProcessId(w, &pid) && pid == GetCurrentProcessId() && GetClientRect(w, &r) && r.right > 200 && r.bottom > 200) last = float(r.right) / float(r.bottom);
    return last;
}
int currentMenu() { return -1; }
void textInput(const std::string&, const std::string&, std::function<void(const std::string&)>) {}
// The photo studio stops when you pick up the controller or press a key: a pad button, a trigger or a stick pushed
// (XInput, the way the layer shows the pad), or any key.
bool anyInputHeld() {
    for (int vk = 8; vk < 256; vk++)
        if (vk != VK_LBUTTON && vk != VK_RBUTTON && (GetAsyncKeyState(vk) & 0x8000)) return true;
    struct XState { DWORD packet; WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };
    using GetState = DWORD(WINAPI*)(DWORD, XState*);
    static GetState get = [] {
        HMODULE m = GetModuleHandleW(L"xinput1_4.dll");
        if (!m) m = LoadLibraryW(L"xinput1_4.dll");
        return m ? reinterpret_cast<GetState>(reinterpret_cast<void*>(GetProcAddress(m, "XInputGetState"))) : nullptr;
    }();
    if (!get) return false;
    for (DWORD i = 0; i < 4; ++i) {
        XState x{};
        if (get(i, &x) != 0) continue;
        if (x.buttons || x.lt > 40 || x.rt > 40) return true;
        for (SHORT v : {x.lx, x.ly, x.rx, x.ry})
            if (v > 12000 || v < -12000) return true;
    }
    return false;
}
}  // namespace ui

namespace wine {
void noteToast() {}
std::string scripts(std::string s) { return s; }
}
// Kerosene's gamepad reader (pads.cpp) is built in for PlayStation and Switch pads. Only its reading half runs here:
// these are what its other half (the pad emulation, run from pads::tick, never called) would ask for.
namespace instance { bool otherCopyOwns() { return false; } }
namespace ui {
bool keyDown(int) { return false; }
std::string keyName(int) { return {}; }
int hotkey(Hotkey) { return 0; }
// How wide a text is drawn, as a part of the screen's width: near enough for laying names side by side.
float textWidth(const std::string& s, float size) {
    float em = 0;
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = (unsigned char)s[i];
        const size_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        em += n >= 3 ? 1.f : n == 2 ? 0.6f : strchr(" .,:;'!|()iljtfrI", c) ? 0.33f : (c >= 'A' && c <= 'Z') || c == 'm' || c == 'w' || c == '&' ? 0.72f : 0.56f;
        i += n;
    }
    return em * size / winAspect();
}
}
namespace addons {
void teleported(Vector3, bool) {}
void entitySpawned(int, uint64_t, const Entity&) {}
void playerModelChanged(uint64_t, uint64_t) {}
std::vector<std::string> dataLines(int kind) { return kind == 0 ? addon::carLines() : std::vector<std::string>{}; }  // (v1.26) add-ons' cars
}  // namespace addons
namespace animals { bool controlling() { return false; } void becameAnimal(const Ped&) {} }
namespace asplayer {
Snapshot capture(const Ped&) { return {}; }
void apply(const Ped&, const Snapshot&, bool, bool) {}
void keepOwn(const Ped&) {}
void release(const Ped&) {}
}  // namespace asplayer
namespace bodyguards { bool isBodyguard(const engine::Handle&) { return false; } }
namespace failsafe {
void beforeChange(const char*) {}
int buildMenu() { return -1; }
int health(const Ped&, int) { return -1; }
}  // namespace failsafe
// The home wardrobe (2026-12-17) compiles Kerosene's wardrobe code for its dressing; the pages and features around it that
// this mod doesn't have are off, as in the Character Creator.
namespace hashspawn { int buildMenu() { return -1; } void preset(int) {} }
namespace npc { void select(const Ped&) {} }
namespace wearlook {
bool active() { return false; }
bool anyOn() { return false; }
int look() { return -1; }
int start(uint64_t, int, std::string* why) { if (why) *why = "not in this mod"; return 0; }
int takeOff(std::string*, bool) { return 0; }
uint64_t model() { return 0; }
void chose(const Ped&) {}
}  // namespace wearlook
namespace bodyshape {
int buildMenu() { return -1; }
int rootMenu() { return -1; }
}  // namespace bodyshape
namespace peds {
bool isLookSaved(uint64_t, int) { return false; }
void toggleSavedLook(uint64_t, int) {}
Ped clothingCandidate() { return Ped{}; }
std::string nameOf(uint64_t key) {
    const models::Model* m = models::find(models::PEDS, key);
    return m ? m->name : util::fmt("0x%016llX", (unsigned long long)key);
}
}  // namespace peds
namespace freecam { bool active() { return false; } bool ghostOn() { return false; } }
namespace noclip { bool active() { return false; } }
namespace bookmarks { void rememberSpot() {} void forgetLastSpot() {} }
namespace player { State& state() { static State s; return s; } }
