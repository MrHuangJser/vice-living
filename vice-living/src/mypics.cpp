#include "mypics.h"

#include <cmath>
#include <map>
#include <windows.h>
#include <shellapi.h>

#include "addons.h"
#include "kerosene.h"
#pragma comment(lib, "shell32.lib")

namespace phone { std::string js(const std::string& s); void touch(); }

namespace mypics {
namespace {
struct Frame { std::string model; float w, h; };
std::vector<Frame> g_frames;
std::vector<Shown> g_shown;
std::vector<std::string> g_bad;  // files that aren't pictures the PC can read
std::map<std::string, std::string> g_moves;  // picture -> the frame it gets the next time; until then it hangs where the game has it
const std::string& frameOf(const Shown& x) { const auto it = g_moves.find(x.file); return it == g_moves.end() ? x.model : it->second; }
std::wstring dir() { return util::dataDir() + L"my-pictures\\"; }
int state(const std::string& model) {  // 2 in the game, 1 the game hasn't taken it, 0 it isn't one
    static int (*ask)(const char*) = nullptr;
    if (!ask) if (HMODULE m = GetModuleHandleW(L"ViceLivingPictures.dll")) ask = reinterpret_cast<int (*)(const char*)>(GetProcAddress(m, "vlPicturesOwn"));
    return ask ? ask(model.c_str()) : 0;
}
int waiting() {  // pictures in the folder that got no frame yet: put there since the game started, or one too many
    static int n = 0;
    static double next = 0;
    if (util::now() < next) return n;
    next = util::now() + 5;
    int all = 0;
    WIN32_FIND_DATAW d{};
    if (const HANDLE h = FindFirstFileW((dir() + L"*").c_str(), &d); h != INVALID_HANDLE_VALUE) {
        do {
            const std::string f = util::lower(util::toUtf8(d.cFileName));
            const size_t dot = f.rfind('.');
            const std::string e = dot == std::string::npos ? "" : f.substr(dot);
            if ((d.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN)) || (e != ".png" && e != ".jpg" && e != ".jpeg" && e != ".bmp" && e != ".webp" && e != ".gif" && e != ".tif" && e != ".tiff" && e != ".heic")) continue;
            bool on = false;
            for (const Shown& s : g_shown) on = on || util::lower(s.file) == f;
            for (const std::string& b : g_bad) on = on || util::lower(b) == f;
            all += !on;
        } while (FindNextFileW(h, &d));
        FindClose(h);
    }
    return n = all;
}
void write() {
    std::string s = "# Which of your pictures hangs in which frame. Vice Living writes this when the game starts; delete a line and that picture gets a new frame.\r\n";
    for (const Shown& x : g_shown) s += frameOf(x) + "|" + x.file + "\r\n";
    for (const std::string& b : g_bad) s += "?|" + b + "\r\n";
    util::writeFile(dir() + L"places.txt", s);
}
}  // namespace

const std::vector<Shown>& load() {
    g_frames.clear(), g_shown.clear(), g_bad.clear();
    for (const std::string& raw : util::readLines(util::dataDir() + L"own-pictures.txt")) {
        const auto f = util::split(util::trim(raw), '|');
        if (f.size() >= 8 && f[0][0] != '#') g_frames.push_back({f[0], float(atof(f[6].c_str())), float(atof(f[7].c_str()))});
    }
    for (const std::string& raw : util::readLines(dir() + L"places.txt")) {
        const auto f = util::split(util::trim(raw), '|');
        if (f.size() < 2 || f[0].empty() || f[0][0] == '#') continue;
        if (f[0] == "?") { g_bad.push_back(f[1]); continue; }
        for (const Frame& x : g_frames)
            if (x.model == f[0]) {
                std::string n = addon::clean(f[1].substr(0, f[1].rfind('.')), 40);
                g_shown.push_back({f[0], f[1], n.empty() ? "Your Picture" : n, x.w, x.h});
                break;
            }
    }
    if (!g_shown.empty()) util::log("my pictures: %zu of %zu frames show yours", g_shown.size(), g_frames.size());
    return g_shown;
}
bool has(const std::string& model) {
    for (const Shown& s : g_shown) if (s.model == model) return true;
    return false;
}
float shape(const std::string& model) {
    for (const Shown& s : g_shown) if (s.model == model && s.w > 0 && s.h > 0) return s.w / s.h;
    return 0;
}
std::string another(const std::string& model) {
    Shown* s = nullptr;
    for (Shown& x : g_shown) if (x.model == model) s = &x;
    if (!s) return "That picture isn't there any more";
    size_t at = 0;
    while (at < g_frames.size() && g_frames[at].model != frameOf(*s)) ++at;
    for (size_t k = 1; k < g_frames.size(); ++k) {
        const Frame& f = g_frames[(at + k) % g_frames.size()];
        bool taken = false;
        for (const Shown& x : g_shown) taken = taken || (&x != s && (x.model == f.model || frameOf(x) == f.model));
        if (taken || std::fabs(std::log((f.w / f.h) / (s->w / s->h))) > 0.32f) continue;
        g_moves[s->file] = f.model;
        write();
        util::log("my pictures: %s goes to %s", s->file.c_str(), f.model.c_str());
        return util::fmt("%s gets another frame, %.1f x %.1f m, the next time the game starts", s->name.c_str(), f.w, f.h);
    }
    return "There's no other free frame of its shape";
}
std::string open() {
    CreateDirectoryW(dir().c_str(), nullptr);
    return reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open", dir().c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32 ? "The folder is open on your PC: put your pictures there, then start the game again"
                                                                                                                         : "The folder didn't open. It's ViceLiving\\my-pictures, where the mod is installed";
}
std::string phoneJson() {
    std::string bad;
    for (size_t i = 0; i < g_bad.size() && i < 20; ++i) bad += (i ? "," : "") + phone::js(g_bad[i]);
    std::string s = util::fmt("\"mine\":{\"slots\":%zu,\"wait\":%d,\"bad\":[", g_frames.size(), waiting()) + bad + "],\"list\":[";  // (joined, not formatted: fmt cuts at 1024)
    for (size_t i = 0; i < g_shown.size(); ++i)
        s += util::fmt("%s[%s,%s,%.2f,%.2f,%d]", i ? "," : "", phone::js(g_shown[i].model).c_str(), phone::js(g_shown[i].name).c_str(), g_shown[i].w, g_shown[i].h, state(g_shown[i].model));
    return s + "]}";
}
}  // namespace mypics
