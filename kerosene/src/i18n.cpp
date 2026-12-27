// Kerosene - runtime internationalization.
// Written by xuanwoa (github.com/xuanwoa, pull request #15), 0.10.0. English from the data files and the format check
// at load added on merge.
//
// Locale files deliberately use stable hashes for source strings. This keeps the C++ call sites
// readable, lets English remain the fallback, and avoids putting translated text in game-facing
// identifiers such as model names, hashes and location IDs.
//
// English comes from the code and the data files themselves (vehicles.txt, locations.txt, weapons.txt...), never
// from en-US.ini: that file is the translators' list of keys and English texts, so a name changed in a data file
// shows at once instead of being hidden by an old copy. When another language loads, en-US.ini is read only to
// check its format strings: a translation whose %d / %s don't match the English (it would crash a printf) is
// dropped, and English shows in its place.
//
// More languages (0.11.0): one table of the languages Kerosene ships (kLanguages below), headings upper-cased the
// way the selected language does it (Turkish i -> I with a dot, accents and Cyrillic kept), after the language list
// of pull requests #80 (French, urattems), #73 (Brazilian Portuguese, Guilherme) and #51 (Turkish, akarakalp). Polish
// (0.12.1): An0th3r, pull request #141.
#include "kerosene.h"

#include <cctype>
#include <cstring>
#include <iterator>
#include <map>

namespace i18n {
namespace {
// The languages in the Language list, in its order: settings.ini code, and the name in the language itself (so
// anyone can find theirs whatever language the menu is in). A locale file is data/locales/<code>.ini.
struct Language {
    const char* code;
    const char* name;
};
constexpr Language kLanguages[] = {
    {"en-US", "English (US)"},
    {"zh-CN", "\xE7\xAE\x80\xE4\xBD\x93\xE4\xB8\xAD\xE6\x96\x87"},  // 简体中文
    {"fr-FR", "Fran\xC3\xA7" "ais"},                                          // Français
    {"de-DE", "Deutsch"},
    {"pl-PL", "Polski"},  // 0.12.1: An0th3r (github.com/An0th3r), pull request #141
    {"es-MX", "Espa\xC3\xB1ol (Latinoam\xC3\xA9rica)"},                     // Español (Latinoamérica)
    {"pt-BR", "Portugu\xC3\xAAs (Brasil)"},                                   // Português (Brasil)
    {"ru-RU", "\xD0\xA0\xD1\x83\xD1\x81\xD1\x81\xD0\xBA\xD0\xB8\xD0\xB9"},  // Русский
    {"tr-TR", "T\xC3\xBCrk\xC3\xA7" "e"},                                   // Türkçe
};
std::string g_language = "zh-CN";
std::map<std::string, std::string> g_active;  // the selected language's entries; empty for English
bool g_builtinSeeded = false;

uint64_t fnv1a(std::string_view s) {
    uint64_t h = 14695981039346656037ull;
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ull;
    }
    return h;
}

std::string textKey(std::string_view source) {
    char b[32];
    snprintf(b, sizeof(b), "text.%016llX", static_cast<unsigned long long>(fnv1a(source)));
    return b;
}

std::map<std::string, std::string> readLocale(const std::string& file) {
    std::map<std::string, std::string> out;
    const std::vector<std::string> lines = util::readLines(util::dataDir() + L"locales\\" + util::toWide(file));
    for (const std::string& raw : lines) {
        std::string line = raw;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const std::string trimmed = util::trim(line);
        if (trimmed.empty() || trimmed[0] == '#' || trimmed[0] == ';' || trimmed[0] == '[') continue;
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = util::trim(line.substr(0, eq));
        if (key.empty()) continue;
        out[key] = line.substr(eq + 1);  // Preserve intentional leading spaces in format strings.
    }
    return out;
}

// The printf conversions in a string, found the way tools/validate_locales.py finds them (so "100% is" is prose,
// not "% i"): %%, then flags -+#0, width, .precision, ll / l / z, and one of diuoxXfFeEgGcs.
std::vector<std::string> formatSpecs(const std::string& s) {
    auto conv = [](char c) { return c != 0 && std::strchr("diuoxXfFeEgGcs", c) != nullptr; };
    auto digit = [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; };
    std::vector<std::string> out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '%') continue;
        if (i + 1 < s.size() && s[i + 1] == '%') {
            out.push_back("%%");
            ++i;
            continue;
        }
        size_t j = i + 1;
        while (j < s.size() && s[j] != 0 && std::strchr("-+#0", s[j])) ++j;
        while (j < s.size() && digit(s[j])) ++j;
        if (j + 1 < s.size() && s[j] == '.' && digit(s[j + 1])) {
            j += 2;
            while (j < s.size() && digit(s[j])) ++j;
        }
        size_t k = j;
        if (s.compare(k, 2, "ll") == 0 && k + 2 < s.size() && conv(s[k + 2])) k += 2;
        else if (k + 1 < s.size() && (s[k] == 'l' || s[k] == 'z') && conv(s[k + 1])) ++k;
        if (k < s.size() && conv(s[k])) {
            out.push_back(s.substr(i, k + 1 - i));
            i = k;
        }
    }
    return out;
}

// A %n anywhere (printf would write through it): never accepted from a locale file.
bool hasPercentN(const std::string& s) {
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '%') continue;
        if (i + 1 < s.size() && s[i + 1] == '%') { ++i; continue; }
        size_t j = i + 1;
        while (j < s.size() && s[j] != 0 && std::strchr("-+ #0123456789.*hlLzjtI", s[j])) ++j;
        if (j < s.size() && s[j] == 'n') return true;
    }
    return false;
}

void seedBuiltinZhCn() {
    struct Pair { const char* en; const char* zh; };
    static constexpr Pair kBuiltin[] = {
        // jobs.cpp
        {"Busy: %s is still running", "正忙：%s 仍在运行"},
        {"a job", "后台任务"},
        // teleport.cpp
        {"Can't teleport right now", "当前无法传送"},
        {"there", "目标位置"},
        {"Teleported to %s", "已传送至 %s"},
        {"Teleported to %s (in the water)", "已传送至 %s（水面）"},
        {"%s: the ground there didn't load (off the map?), so you're back where you were", "%s：目标地面未加载（可能超出地图），已返回原处"},
        {"Turn the freecam off first", "请先关闭自由视角"},
        {"Still teleporting", "正在传送中"},
        {"Teleporting", "传送"},
        {"%s: the ground there wouldn't hold you, so you're back where you were", "%s：目标地面无法承载，已返回原处"},
        // trackers.cpp
        {"this vehicle", "该载具"},
        {"%s has no tracker", "%s 没有追踪器"},
        {"Tracker removed from %s (now on a tracker-free preset)", "已移除 %s 的追踪器（已切换为无追踪器预设）"},
        {"Tracker removed from %s", "已移除 %s 的追踪器"},
        {"Couldn't remove the tracker from %s (the game refused)", "无法移除 %s 的追踪器（游戏拒绝操作）"},
        {"Remove Tracker done on %s (this game build can't confirm it)", "已对 %s 执行移除追踪器（当前游戏版本无法确认）"},
        // game.cpp
        {"Jason", "杰森"},
        {"Lucia", "露西娅"},
        {"No player character to switch from", "当前没有可切换的玩家角色"},
        {"Wait for the character switch to finish", "请等待角色切换完成"},
        {"Wait for the loading screen to finish", "请等待加载画面结束"},
        {"Get out of the vehicle first", "请先下车"},
        {"you aren't Jason or Lucia right now", "当前操控角色不是杰森或露西娅"},
        {"the game wouldn't bring %s into the world right now", "游戏当前无法将 %s 载入世界"},
        {"%s is down right now", "%s 当前倒地，无法切换"},
        {"the game didn't switch to %s", "游戏未能切换至 %s"},
        {"%s wasn't out in the world, so Kerosene brought them in for the swap. If this part of the story is the other one's, swap back before starting a mission or saving",
         "%s 原本不在世界中，已将其唤出以完成切换。若当前剧情属于另一主角，请在开始任务或存档前切回"},
        {"the game wouldn't hand out Jason or Lucia right now: try again outside a mission or loading screen", "当前无法切换至杰森或露西娅：请在任务或加载画面外重试"},
        {"there's no player in the world yet", "世界中尚无玩家角色"},
        {"the game didn't hand control back", "游戏未能交还角色控制权"},
        {"Your ped died: back to your story character", "当前角色已死亡：已切回剧情主角"},
        // wardrobe.cpp
        {"No one to dress", "没有可换装的角色"},
        {"Dressing", "换装中"},
        {"Adding to the wardrobe", "正在添加至衣柜"},
        {"this ped has no wardrobe (only the story characters do)", "该角色没有衣柜（仅剧情主角拥有衣柜）"},
        {"no wardrobe in this character's inventory", "该角色背包中没有衣柜"},
        {"inventory root unreadable", "无法读取角色背包根节点"},
        {"no character wardrobe found", "未找到角色衣柜"},
        {"nothing is worn in the wardrobe", "衣柜中没有已穿戴的衣物"},
        {"the game's dressing changed nothing", "游戏换装未产生任何变化"},
        {"Wardrobe unavailable: %s", "衣柜不可用：%s"},
        {"Changing into %s...", "正在换上 %s..."},
        {"Changing into %s", "正在换上 %s"},
        {"Wearing %s", "正在穿上 %s"},
        {"Taking off %s", "正在脱下 %s"},
        {"%s is already in %s", "%s 已经穿着 %s"},
        {"%s: %s, exactly as saved", "%s：已换上 %s（与保存完全一致）"},
        {"%s: %s (%d item%s changed), exactly as saved", "%s：已换上 %s（变更 %d 件%s，与保存完全一致）"},
        {"%s: %s (%d item%s changed)", "%s：已换上 %s（变更 %d 件%s）"},
        {"%s: %s, except %d piece%s the game wouldn't change (ViceHook.log)", "%s：已换上 %s，但有 %d 件%s游戏未能更换（详见 ViceHook.log）"},
        {"%s isn't here to put the look on", "%s 不在附近，无法套用造型"},
        {"look %d didn't go on", "造型 %d 未能套用"},
        {"%s: %s saved in the wardrobe (%d item%s), worn the next time %s appears", "%s：%s 已保存至衣柜（%d 件%s），将在 %s 下次出现时穿戴"},
        {"%s: %s saved in the wardrobe (%d), but it couldn't be shown: %s", "%s：%s 已保存至衣柜（%d 件），但无法立即显示：%s"},
        {"%s: %s is on except %s (the game wouldn't keep it on). Select the outfit again to retry", "%s：已换上 %s，但缺少 %s（游戏未能保留），可再次选择该套装重试"},
        {"That's the body: it stays", "这是身体基础部件，无法移除"},
        {"%s stays on: the game keeps %s. Put another one on instead", "%s 保持穿戴：游戏要求保留该部位（%s），请直接换穿其他款式"},
        {"%s: %s didn't go on. Try again", "%s：%s 未能穿上，请重试"},
        {"%s: %s left the wardrobe", "%s：%s 已不在衣柜中"},
        {"%s isn't wearing %s", "%s 当前未穿戴 %s"},
        {"is on in", "已在"},
        {"is off in", "已从"},
        {"%s: %s %s the wardrobe, but it couldn't be shown: %s", "%s：%s %s衣柜中更新，但无法立即显示：%s"},
        {"%s: %s is on in the wardrobe (Stay Undressed is on)", "%s：%s 已在衣柜中穿戴（保持脱衣已开启）"},
        {"%s: %s is off in the wardrobe (Stay Undressed is on)", "%s：%s 已在衣柜中脱下（保持脱衣已开启）"},
        {"%s: %s is on in the wardrobe; worn the next time %s appears", "%s：%s 已在衣柜中穿戴，将在 %s 下次出现时生效"},
        {"%s: %s is off in the wardrobe; worn the next time %s appears", "%s：%s 已在衣柜中脱下，将在 %s 下次出现时生效"},
        {"%s took off %s", "%s 脱下了 %s"},
        {"%s can't go without %s (that slot stays filled)", "%s 无法脱下 %s（该部位必须保留衣物）"},
        {"%s is gone", "%s 已不在附近"},
        {"%s: %s can't go on: %s", "%s：无法穿上 %s：%s"},
        {"%s: %s, with its head", "%s：已换上 %s（含配套头部）"},
        {"%s is already wearing %s", "%s 已经穿戴着 %s"},
        {"%s: the game didn't load %s (%s)", "%s：游戏未能加载 %s（%s）"},
        {"%s: the game didn't load %s earlier, so it isn't waited for again", "%s：此前游戏未能加载 %s，已跳过重复等待"},
        {"%s: the game didn't load %s", "%s：游戏未能加载 %s"},
        {"%s: the game wouldn't put %s on (the ped may be too far away to change)", "%s：游戏未能换上 %s（角色距离可能过远）"},
        {"%s: %s was put on, but nothing changed on screen (it may not fit this body)", "%s：已套用 %s，但外观无变化（可能不适配当前体型）"},
        {"%s: %s is on, but colours only show on the catalog's hairstyles. Put one on from Hair & Body > Hairstyles first", "%s：已套用 %s，但发色仅对目录发型生效"},
        {"(Men's)", "（男款）"},
        {"(Women's)", "（女款）"},
        {"Extra Pieces", "额外服饰"},
        {"nothing", "无"},
        {"none", "无"},
        // myshop.cpp & heat.cpp
        {"Get in a car first", "请先上车"},
        {"This car's parts can't be read", "无法读取该载具的配件"},
        {"%s is on already", "已安装 %s"},
        {"%s (%s came off: they don't go together)", "已安装 %s（与 %s 冲突，已自动卸下）"},
        {"%s: no change. It doesn't go with the other parts on the car", "%s：未生效，与车上现有配件不兼容"},
        {"Nothing to undo", "没有可撤销的更改"},
        {"Undone", "已撤销"},
        {"Undone, but %d parts stayed different", "已撤销，但有 %d 个配件仍保持不同"},
        {"This car has no such paint", "该载具不支持此涂装"},
        {"Heat: needs game build 1.0.2.1", "通缉热度功能需要游戏版本 1.0.2.1"},
        {"Heat: still looking for the police records, a moment", "正在检索警方通缉记录，请稍候"},
        {"No heat to clear", "当前没有需要清除的通缉热度"},
    };
    for (const Pair& p : kBuiltin) {
        if (!hasPercentN(p.zh) && formatSpecs(p.en) == formatSpecs(p.zh)) g_active[textKey(p.en)] = p.zh;
    }
    g_active["name.category.Jason"] = "杰森";
    g_active["name.category.Lucia"] = "露西娅";
}

std::string lookup(const std::string& key, std::string_view fallback) {
    if (!g_builtinSeeded && g_language == "zh-CN") {
        g_builtinSeeded = true;
        seedBuiltinZhCn();
    }
    auto it = g_active.find(key);
    return it == g_active.end() ? std::string(fallback) : it->second;
}
}  // namespace

bool setLanguage(const std::string& requested) {
    const std::string selected = languageCode(languageIndex(requested));
    g_active.clear();
    g_builtinSeeded = true;
    if (selected == "zh-CN") seedBuiltinZhCn();
    if (selected != "en-US") {
        const std::map<std::string, std::string> english = readLocale("en-US.ini");
        int dropped = 0;
        for (const auto& p : readLocale(selected + ".ini")) {
            // Any text can reach a printf (util::fmt / notify translate their format): check every one with a %.
            if (p.second.find('%') != std::string::npos) {
                const auto en = english.find(p.first);
                const bool ok = !hasPercentN(p.second) &&
                                (en == english.end() ? formatSpecs(p.second).empty() : formatSpecs(en->second) == formatSpecs(p.second));
                if (!ok) {
                    if (++dropped <= 5) util::log("i18n: %s %s: its format doesn't match the English; English is shown", selected.c_str(), p.first.c_str());
                    continue;
                }
            }
            g_active[p.first] = p.second;
        }
        util::log("i18n: %s loaded, %zu entries (%d dropped for a format mismatch)", selected.c_str(), g_active.size(), dropped);
    }
    g_language = selected;
    return selected == requested || requested.empty();
}

bool load() {
    util::Ini settings;
    settings.load(util::dataDir() + L"settings.ini");
    return setLanguage(settings.get("language", "zh-CN"));
}

const std::string& language() { return g_language; }

std::vector<std::string> languages() {
    std::vector<std::string> names;
    for (const Language& l : kLanguages) names.emplace_back(l.name);
    return names;
}

int languageIndex(std::string_view code) {
    for (int i = 0; i < int(std::size(kLanguages)); ++i)
        if (code == kLanguages[i].code) return i;
    return 0;
}

const char* languageCode(int index) {
    return index >= 0 && index < int(std::size(kLanguages)) ? kLanguages[index].code : kLanguages[0].code;
}

// The "s" of an English plural ("%d piece%s"): other languages get "", and write the word in a form that suits any
// count ("pièce(s)", "Teil(e)"), since their plurals aren't an added "s".
const char* plural(long long n) { return g_language == "en-US" && n != 1 ? "s" : ""; }

// A page title in capitals, the way the selected language writes them: Windows' linguistic casing for that locale
// (French and German accents, Cyrillic, Turkish i -> \xC4\xB0), ASCII only for English and Chinese.
std::string heading(std::string_view source) {
    std::string title = tr(source);
#ifdef _WIN32
    if (g_language != "en-US" && g_language != "zh-CN" && !title.empty()) {
        const std::wstring wide = util::toWide(title);
        const std::wstring locale = util::toWide(g_language);
        const DWORD how = LCMAP_UPPERCASE | LCMAP_LINGUISTIC_CASING;
        const int n = LCMapStringEx(locale.c_str(), how, wide.data(), int(wide.size()), nullptr, 0, nullptr, nullptr, 0);
        if (n > 0) {
            std::wstring up(size_t(n), L'\0');
            if (LCMapStringEx(locale.c_str(), how, wide.data(), int(wide.size()), up.data(), n, nullptr, nullptr, 0) > 0)
                return util::toUtf8(up);
        }
    }
#endif
    return util::upper(title);
}

std::string tr(std::string_view source) {
    if (source.empty()) return {};
    return lookup(textKey(source), source);
}

std::string name(const char* domain, std::string_view id, std::string_view fallback) {
    std::string key = "name.";
    key += domain ? domain : "text";
    key += ".";
    key.append(id.data(), id.size());
    return lookup(key, fallback);
}

std::string nameHash(const char* domain, uint32_t id, std::string_view fallback) {
    char b[16];
    snprintf(b, sizeof(b), "0X%08X", id);
    return name(domain, b, fallback);
}
}  // namespace i18n
