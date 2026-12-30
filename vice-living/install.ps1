# Vice Living installer: copies the mod into a game folder (VODKA, Larp, LarpCity...): ViceLiving.asi and its folder where
# your ViceHook loads .asi files, plugins\ViceLivingLink.asi and scripts\vice_living_phone.luau for the phone apps.
#   powershell -ExecutionPolicy Bypass -File install.ps1 -Runner "C:\Games\vodka-win64"
# or drag the game folder (the one with vodka.exe or larp.exe in it) onto Install.cmd. Nothing of yours is touched: your homes, cars,
# furniture, garages and outfits live in files the release doesn't have (homes.ini, garage.txt, garages.ini, wardrobe.ini...), so they stay.
# Since v1.16 the phone apps are Vice Living's own (no phone-kit): this also undoes what older versions did to phone-kit.
#   -Uninstall takes the mod out and keeps everything of yours (Uninstall.cmd). -NoUpdateCheck doesn't ask GitHub for a newer version.
#   -Lang en|zh-CN overrides the automatic Windows UI language detection (Simplified Chinese on zh-CN/zh-Hans/zh-SG, English for all others).
param([string]$Runner, [switch]$NoApps, [switch]$NoBankLink, [ValidateSet('', 'mods', 'plugins')][string]$Into = '',
      [switch]$Uninstall, [switch]$NoUpdateCheck, [string]$Backups = '', [switch]$Restore,
      [ValidateSet('', 'en', 'zh-CN')][string]$Lang = '')
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$version = 'dev'   # the release's own number is written here when it's packed
$asks = -not $env:VL_NO_PAUSE   # someone is there to answer
$repo = 'https://github.com/pictoe/vice-living'

# ---- installer i18n: Simplified Chinese on Simplified Chinese Windows, English for all other languages ----
function Resolve-UiLang([string]$Override) {
    if ($Override) { return $Override }
    try {
        $ui = [Globalization.CultureInfo]::CurrentUICulture.Name
        if ($ui -match '^zh-(Hans|CN|SG)\b') { return 'zh-CN' }
    } catch { }
    try {
        $pref = (Get-ItemProperty -LiteralPath 'HKCU:\Control Panel\Desktop' -Name PreferredUILanguages -EA SilentlyContinue).PreferredUILanguages | Select-Object -First 1
        if ($pref) {
            if ($pref -match '^zh-(Hans|CN|SG)\b') { return 'zh-CN' }
            return 'en'
        }
    } catch { }
    try {
        if (-not [Globalization.CultureInfo]::CurrentUICulture.Name -and (Get-Command Get-WinSystemLocale -EA SilentlyContinue)) {
            if ((Get-WinSystemLocale).Name -match '^zh-(Hans|CN|SG)\b') { return 'zh-CN' }
        }
    } catch { }
    return 'en'
}
$uiLang = Resolve-UiLang $Lang

$L = @{
    en = @{
        press_enter_close         = 'Press Enter to close'
        missing_files             = "Vice Living's own files aren't beside this installer. Right-click the ViceLiving zip, choose Extract All, and run Install.cmd from the extracted folder.`nIf you did that already, your antivirus may have taken ViceLiving.asi away: look in its history and allow it."
        update_available          = 'Vice Living {0} is out. This is {1}.'
        update_prompt             = 'Type Y to download and install {0} instead, or press Enter to go on with {1}'
        update_no_sums            = 'That release has no checksum list to check the download with. Get it from {0}/releases yourself.'
        downloading               = 'Downloading (about 200 MB)...'
        download_failed           = "The download didn't work ({0}). Get it from {1}/releases, or run this again and press Enter to go on with {2}."
        checksum_mismatch         = "The download doesn't match its checksum, so it isn't used. Try again later, or get it from {0}/releases."
        download_ok               = 'Downloaded and checked. Installing {0}.'
        found_game                = 'Found your game folder: {0}'
        looking_game              = 'Looking for your game folder...'
        pick_one_prompt           = 'Press Enter to use it, or type N to pick another folder'
        pick_many_prompt          = 'Type the number of the one you play with (Enter: 1), or N to pick another folder'
        dialog_desc               = 'Vice Living: pick your game folder, the one with the game program in it (vodka.exe, larp.exe, tequila.exe...)'
        dialog_hint               = 'Pick your game folder in the window that opened (it may be behind this one).'
        runner_prompt             = 'Your game folder (the one with vodka.exe, larp.exe or tequila.exe in it, e.g. C:\Games\vodka-win64)'
        no_folder                 = 'There is no folder {0}.'
        kelvaroq_folder           = "{0} loads VISE from a folder of its own: the one with vise_kelvaroq_hook.dll and vise_core.dll in it (VISE's Kelvaroq package), which you add in {0}'s Mods tab. Drop that folder onto Install.cmd."
        one_folder_down           = 'The game is one folder down: {0}'
        multi_game_folders        = "More than one game folder in {0}. Drop the right one onto Install.cmd:`n  {1}"
        vise_in_native            = 'VISE is in {0}, so Vice Living goes there too.'
        native_to_main            = 'This Tequila uses the mods of its main folder with both engines, so Vice Living goes there: {0}'
        native_copy_off           = '  the second copy in {0} is turned off (ViceLiving.asi.off): with the native engine both ran at once'
        native_copy_yours         = '  your homes, cars and businesses came from that copy: it had more in it. Those of this folder are in the backup.'
        not_game_folder           = "{0} doesn't look like the game folder: no game program (vodka.exe, larp.exe, tequila.exe...), no VISE and no mods folder in it. Drop the folder that has them onto Install.cmd."
        into_bin_plugins          = 'VISE is in bin\, so Vice Living goes beside it, in bin\plugins\.'
        into_plugins              = "No ViceHook.dll in mods\, so Vice Living goes in plugins\ for VISE's own ViceHook bridge."
        everything_works          = '  Everything works there.'
        no_vise_for_plugins       = 'No VISE in {0} (vise_core.dll and its ViceHook.dll), so nothing would load plugins\ for Vice Living.'
        todo_no_mods_loader       = "Nothing loads mods\ here: there is no ViceHook.dll in it, and VISE's own bridge only loads plugins\. Run this again without -Into mods."
        todo_no_loader            = "There is no mod loader here yet, so the game won't load Vice Living. Install VISE 0.8 or newer (it brings its own ViceHook), or put ViceHook.dll in mods\, then run this installer again."
        ver_unknown               = '(version unknown)'
        ver_launcher              = "{0} (its launcher's number)"
        lmb_09_or_newer           = '0.9 or newer'
        tested_tequila            = 'Tequila 0.7.1 and 0.8.1, VODKA Continued 1.1.3'
        note_mixed_vodka          = "This folder mixes two VODKA versions: vodka.exe is {0}, its launcher {1}. That's a common cause of crashes. Unpack one version into a new, empty folder, or let the launcher update itself."
        note_untested_runner      = "We haven't played with this runner yet ({0}). It will most likely work. If it doesn't, post the report: that's how it gets on the list. Tested: VODKA {1}, larp-more-better {2}, {3}."
        todo_lmb09_vise_bin       = "VISE is in bin\, but {0} only loads it from the folder larp.exe is in. Get VISE from its own page, drop this folder onto its Install-VISE.cmd, then run this installer again."
        note_lmb09_vise_old       = "On larp-more-better 0.9, VISE 1.0.1 and older can't show any mod's phone apps, so you won't see Vice Living's either. Get VISE 1.1.0 or newer: with that one they're there."
        note_native_engine_vise   = "{0} keeps two sets of mods: this folder's for its classic engine, and those in native\ for its native one. If you play with the native engine, drop the native folder onto Install.cmd too."
        note_native_engine_novise = "{0} keeps two sets of mods: this folder's for its classic engine, and those in native\ for its native one. If you play with the native engine, drop the native folder onto VISE's Install-VISE.cmd first and then onto this Install.cmd."
        note_launcher_other       = "The VODKA launcher starts the game from another folder: {0}. Vice Living only runs in the folder it's installed in, so run Install.cmd for that one, or set the launcher's folder to this one (Settings > Launcher > Folders)."
        note_vise_090             = 'VISE 0.9.0 is one to skip: other mods have trouble with it. Get 0.9.1 or newer.'
        note_untested_vise        = "We haven't played with VISE {0} yet. It will most likely work. Tested: {1}."
        note_two_vicehooks        = "There's a ViceHook.dll in mods\ beside VISE {0}, which brings its own. Two of them can crash the game at the start: if that happens, take the one in mods\ out and run this installer again."
        note_f4_conflict          = "F4 opens two menus at once here, Kerosene's and VISE's, one on top of the other. To give VISE's another key: press Insert for VISE's menu alone, then Settings > Toggle Key > F9."
        close_game                = 'Close the game first, then run this again (still running: {0}).'
        backup_failed             = '  your homes, cars and outfits could not be copied to {0} ({1})'
        not_installed             = "Vice Living isn't in {0}."
        uninstall_confirm         = 'Take Vice Living out of {0} ? Your homes, cars and outfits are kept. Type Y'
        nothing_changed           = 'Nothing changed.'
        uninstall_backup_failed   = "Your homes, cars and outfits couldn't be copied to {0}, so nothing was taken out."
        yours_stays               = '  yours stays in {0}'
        backup_copy_in            = '  and a copy is in {0}'
        bank_link_removed         = '  the bank link is out of Leonida Account'
        uninstalled_ok            = 'Vice Living is taken out. Install it again whenever you like: everything you own will be there.'
        cc_warn_1                 = '  The Character Creator stays. Before you delete that one too: open its menu (End), choose Before You Take The Mod Out,'
        cc_warn_2                 = '  and save the game. A face it put on is only there while it is, and the save would open without one.'
        backup_saved              = '  a copy of your homes, cars and outfits is in {0}'
        installing_into           = 'Installing Vice Living into {0}'
        copying_photos            = '  {0} photos for the phone, a moment...'
        files_copied              = '  {0} files copied and checked'
        old_copy_off              = '  the old copy in {0} is turned off (ViceLiving.asi.off); {1} file(s) of yours brought over'
        restore_found             = "This game folder has no homes or cars yet, but there's a copy of yours from {0} (from the folder {1})."
        restore_hint              = 'They fit the story save you had then: bring them along if you play on with that save.'
        restore_prompt            = 'Type Y to bring them along, or press Enter to start fresh'
        restore_done              = '  your homes, cars and outfits are here now'
        apps_skipped              = 'Phone apps skipped (-NoApps).'
        todo_no_vise              = "No VISE in {0} (vise_core.dll), so the phone apps can't show, and that's where you buy everything. Install VISE 0.6 or newer, then run this installer again."
        loc_bin                   = 'bin\'
        loc_this_folder           = 'this folder'
        apps_installed            = '  phone apps: Real Estate, Cars, Furniture, Businesses, Rearrange House, Boutique, Pets, Career, Underworld ({0} photos)'
        todo_vise_old             = 'This VISE is {0}; the phone apps need 0.6 or newer. Update VISE, then run this installer again.'
        todo_no_luau              = "VISE's script plugin (plugins\vise-luau.asi) is missing, so the apps can't show on the phone. Put VISE's own plugins folder back (reinstall VISE)."
        todo_no_lib               = "VISE's script library (scripts\lib) is missing, so the apps can't show on the phone. Copy the whole scripts folder from VISE's download into your game folder, then run this installer again."
        todo_too_many_scripts     = 'There are {0} scripts in the scripts folder and VISE runs 64 at most (with more it runs none of them). Take some out, then run this installer again.'
        raised_max_scripts        = "  VISE's limit on scripts raised from {0} to 64 in vise.ini: you have {1}, and it runs none when there are too many"
        todo_no_webview2          = "Microsoft's WebView2 Runtime isn't on this PC, and the phone apps are drawn with it. Get the Evergreen Bootstrapper from https://developer.microsoft.com/microsoft-edge/webview2/ and run it."
        phone_kit_cleaned         = '  older Vice Living apps taken out of phone-kit ({0} folder(s)); {1} phone-kit file(s) put back as they were'
        bank_no_la                = '  bank link: installed; Leonida Account not found (it works with it once that mod is in)'
        bank_already              = '  bank link: already in Leonida Account'
        bank_updated              = '  bank link: Leonida Account updated'
        bank_custom               = '  bank link: Leonida Account has its own version of the link block, left as it is'
        bank_native               = '  bank link: Leonida Account answers Vice Living by itself, left as it is'
        bank_added                = '  bank link: added to Leonida Account; the old file is kept beside it'
        bank_mismatch             = '  bank link: a Leonida Account version this is not for, left as it is (Vice Living works without it)'
        copy_failed               = "These files didn't copy right (disk full, or the game still open?):`n  {0}"
        todo_av_lost              = "Your antivirus took away: {0}. Allow it in the antivirus's history (Windows Security > Protection history), then run this installer again."
        note_vodka_native_mods    = 'In the VODKA launcher, "Native mods" must be on: it loads the mods folder.'
        wont_work_yet             = "The files are in, but Vice Living WON'T WORK YET:"
        still_stuck               = 'Still stuck? Post {0} in an issue: https://github.com/pictoe/vice-living/issues'
        done_ok                   = 'Done. Start the game and open the phone (D-pad up or the Up arrow). The apps are on its last home page: press Down past the last row (with an older VISE, behind the Next Page tile).'
        good_to_know              = 'Good to know: {0}'
        wrong_in_game             = 'Something wrong in game? Post {0} in an issue: https://github.com/pictoe/vice-living/issues'
        like_it                   = 'Like it? A star at https://github.com/pictoe/vice-living helps other players find it.'
    }
    'zh-CN' = @{
        press_enter_close         = '按回车键关闭窗口'
        missing_files             = "安装脚本旁边缺少 Vice Living 模组文件。请右键点击 ViceLiving 压缩包，选择「全部解压缩」，然后从解压后的文件夹运行 Install.cmd。`n如果已经完整解压，请检查杀毒软件是否误删了 ViceLiving.asi：在隔离/保护历史记录中允许并恢复该文件。"
        update_available          = '发现新版本 Vice Living {0}，当前安装包为 {1}。'
        update_prompt             = '输入 Y 下载并安装 {0}，或直接按回车继续安装 {1}'
        update_no_sums            = '该版本缺少用于校验下载完整性的校验清单，请自行前往 {0}/releases 下载。'
        downloading               = '正在下载（约 200 MB）...'
        download_failed           = '下载失败（{0}）。请前往 {1}/releases 手动下载，或重新运行安装程序并直接按回车继续安装 {2}。'
        checksum_mismatch         = '下载文件的校验和不匹配，已中止安装。请稍后重试或前往 {0}/releases 手动下载。'
        download_ok               = '下载并校验完成，正在安装 {0}。'
        found_game                = '已自动定位游戏目录：{0}'
        looking_game              = '正在搜索游戏目录...'
        pick_one_prompt           = '按回车键使用该目录，或输入 N 手动选择其他文件夹'
        pick_many_prompt          = '输入要安装的游戏目录编号（直接回车选 1），或输入 N 手动选择其他文件夹'
        dialog_desc               = 'Vice Living：请选择包含游戏启动程序（vodka.exe、larp.exe、tequila.exe 等）的游戏目录'
        dialog_hint               = '请在弹出的文件夹选择窗口中选取游戏目录（窗口可能位于本窗口后方）。'
        runner_prompt             = '请输入游戏目录路径（包含 vodka.exe、larp.exe 或 tequila.exe 的文件夹，例如 C:\Games\vodka-win64）'
        no_folder                 = '找不到文件夹：{0}。'
        kelvaroq_folder           = '{0} 从独立的 VISE 目录加载模组（包含 vise_kelvaroq_hook.dll 和 vise_core.dll 的 VISE Kelvaroq 包目录，需在 {0} 的 Mods 选项卡中添加）。请将该目录拖放到 Install.cmd 上。'
        one_folder_down           = '已在下一级目录中找到游戏目录：{0}'
        multi_game_folders        = "{0} 中存在多个游戏目录，请将正确的目录拖放到 Install.cmd 上：`n  {1}"
        vise_in_native            = 'VISE 位于 {0}，因此 Vice Living 也会安装到该目录。'
        native_to_main            = '此版本的 Tequila 两种引擎都使用主目录中的模组，因此 Vice Living 将安装到主目录：{0}'
        native_copy_off           = '  已停用 {0} 中的第二份副本（重命名为 ViceLiving.asi.off）：使用原生引擎时两份会同时运行'
        native_copy_yours         = '  您的住宅、车辆和店铺取自该副本，因为其中内容更多。本目录原有的存档已在备份中。'
        not_game_folder           = '{0} 不像是有效的游戏目录：未找到游戏启动程序（vodka.exe、larp.exe、tequila.exe 等）、VISE 或 mods 文件夹。请将包含这些文件的目录拖放到 Install.cmd 上。'
        into_bin_plugins          = 'VISE 位于 bin\ 目录中，将把 Vice Living 安装到其旁的 bin\plugins\ 中。'
        into_plugins              = 'mods\ 中未检测到 ViceHook.dll，将安装到 plugins\ 以通过 VISE 内置的 ViceHook 桥接加载。'
        everything_works          = '  所有功能均可正常运行。'
        no_vise_for_plugins       = '{0} 中未找到 VISE（vise_core.dll 及其 ViceHook.dll），因此无法从 plugins\ 加载 Vice Living。'
        todo_no_mods_loader       = '当前没有加载器会读取 mods\：该目录中没有 ViceHook.dll，且 VISE 自带桥接只加载 plugins\。请不要附加 -Into mods 参数重新运行安装程序。'
        todo_no_loader            = '当前目录缺少模组加载器，游戏将无法加载 Vice Living。请安装 VISE 0.8 或更高版本（自带 ViceHook），或将 ViceHook.dll 放入 mods\ 后重新运行安装程序。'
        ver_unknown               = '版本未知'
        ver_launcher              = '{0}，启动器版本'
        lmb_09_or_newer           = '0.9 或更高版本'
        tested_tequila            = 'Tequila 0.7.1 和 0.8.1、VODKA Continued 1.1.3'
        note_mixed_vodka          = '该目录混用了两个 VODKA 版本：vodka.exe 为 {0}，启动器为 {1}，这常导致游戏崩溃。建议将单一版本解压到新的空目录，或让启动器自行更新。'
        note_untested_runner      = '尚未在该启动器版本上进行完整实测（{0}），但通常可以正常运行。若遇到问题请提交安装报告。已实测版本：VODKA {1}、larp-more-better {2}、{3}。'
        todo_lmb09_vise_bin       = 'VISE 位于 bin\ 中，但 {0} 只从 larp.exe 所在目录加载 VISE。请前往 VISE 页面下载后，将当前目录拖放到其 Install-VISE.cmd，再重新运行本安装程序。'
        note_lmb09_vise_old       = '在 larp-more-better 0.9 上，VISE 1.0.1 及更早版本无法显示任何模组的手机应用，请升级至 VISE 1.1.0 或更高版本。'
        note_native_engine_vise   = '{0} 维护两套模组目录：当前目录用于经典引擎，native\ 目录用于原生引擎。如果使用原生引擎游玩，请也将 native 文件夹拖放到 Install.cmd 上安装。'
        note_native_engine_novise = '{0} 维护两套模组目录：当前目录用于经典引擎，native\ 目录用于原生引擎。如果使用原生引擎游玩，请先将 native 文件夹拖放到 VISE 的 Install-VISE.cmd，再拖放到本 Install.cmd。'
        note_launcher_other       = 'VODKA 启动器当前配置的游戏目录是另一个位置：{0}。Vice Living 仅在其安装目录中生效，请针对该目录运行 Install.cmd，或在启动器中修改路径（Settings > Launcher > Folders）。'
        note_vise_090             = '建议跳过 VISE 0.9.0（已知与部分模组存在兼容问题），请升级至 0.9.1 或更高版本。'
        note_untested_vise        = '尚未在 VISE {0} 上进行完整实测，但通常可以正常运行。已实测版本：{1}。'
        note_two_vicehooks        = 'mods\ 中存在 ViceHook.dll，而 VISE {0} 也自带了 ViceHook，两者并存可能导致游戏启动崩溃；如遇崩溃请移除 mods\ 中的 ViceHook.dll 并重新运行安装程序。'
        note_f4_conflict          = '此处按 F4 会同时打开 Kerosene 与 VISE 两个重叠的菜单。如需为 VISE 更改快捷键：按 Insert 单独打开 VISE 菜单，然后前往 Settings > Toggle Key > F9。'
        close_game                = '请先关闭游戏再重新运行安装程序（以下进程仍在运行：{0}）。'
        backup_failed             = '  未能将你的房产、车辆与服装备份到 {0}（{1}）'
        not_installed             = '{0} 中未安装 Vice Living。'
        uninstall_confirm         = '确认从 {0} 卸载 Vice Living？（你的房产、车辆与服装存档将被保留）输入 Y 继续'
        nothing_changed           = '未做任何更改。'
        uninstall_backup_failed   = '未能将你的房产、车辆与服装备份到 {0}，已取消卸载。'
        yours_stays               = '  你的个人存档已保留在 {0}'
        backup_copy_in            = '  并已额外备份一份至 {0}'
        bank_link_removed         = '  已从 Leonida Account 中移除银行联动代码'
        uninstalled_ok            = 'Vice Living 已卸载完成。今后随时重新安装，你的全部资产存档都会自动恢复。'
        cc_warn_1                 = '  Character Creator 仍保留在目录中。在删除它之前，请先按 End 打开其菜单并选择「Before You Take The Mod Out（卸载前准备）」'
        cc_warn_2                 = '  然后保存游戏。它套用的捏脸仅在模组存在时生效，直接删除会导致读档后失去面部模型。'
        backup_saved              = '  已将你的房产、车辆与服装存档备份至 {0}'
        installing_into           = '正在将 Vice Living 安装到 {0}'
        copying_photos            = '  正在复制 {0} 张手机应用图片，请稍候...'
        files_copied              = '  已复制并校验 {0} 个文件'
        old_copy_off              = '  已停用 {0} 中的旧副本（重命名为 ViceLiving.asi.off），并迁移了 {1} 个个人存档文件'
        restore_found             = '当前游戏目录尚无房产或车辆存档，但检测到一份 {0} 的备份（来自目录 {1}）。'
        restore_hint              = '如果继续使用当时的剧情存档，可将其一并恢复过来。'
        restore_prompt            = '输入 Y 恢复该备份，或直接按回车从零开始'
        restore_done              = '  已恢复你的房产、车辆与服装存档'
        apps_skipped              = '已跳过手机应用安装（-NoApps）。'
        todo_no_vise              = '在{0}未找到 VISE（vise_core.dll），手机应用无法显示（所有购买均在手机应用中完成）。请安装 VISE 0.6 或更高版本后重新运行本安装程序。'
        loc_bin                   = ' bin\ 中'
        loc_this_folder           = '当前目录'
        apps_installed            = '  手机应用：房产、车辆、家具、商业、室内布置、精品店、宠物、生涯、地下世界（共 {0} 张图片）'
        todo_vise_old             = '当前 VISE 版本为 {0}，手机应用需要 0.6 或更高版本。请更新 VISE 后重新运行本安装程序。'
        todo_no_luau              = '缺少 VISE 脚本插件（plugins\vise-luau.asi），手机应用无法显示。请重新安装完整的 VISE plugins 文件夹。'
        todo_no_lib               = '缺少 VISE 脚本库（scripts\lib），手机应用无法显示。请将 VISE 压缩包中的整个 scripts 文件夹复制到游戏目录，再重新运行本安装程序。'
        todo_too_many_scripts     = 'scripts 文件夹中共有 {0} 个脚本，已超过 VISE 的最大上限 64（超出后所有脚本都不会运行）。请移除部分脚本后重新运行本安装程序。'
        raised_max_scripts        = '  已在 vise.ini 中将 VISE 脚本数量上限从 {0} 提高至 64（当前有 {1} 个脚本，超出上限会导致全部失效）'
        todo_no_webview2          = '本机未安装 Microsoft WebView2 运行时，手机应用依赖它进行渲染。请前往 https://developer.microsoft.com/microsoft-edge/webview2/ 下载并运行 Evergreen Bootstrapper。'
        phone_kit_cleaned         = '  已从 phone-kit 清理旧版 Vice Living 应用（{0} 个目录）并还原 {1} 个 phone-kit 文件'
        bank_no_la                = '  银行联动：已安装插件；未检测到 Leonida Account（装入该模组后即可联动）'
        bank_already              = '  银行联动：Leonida Account 中已存在联动代码'
        bank_updated              = '  银行联动：已更新 Leonida Account 联动代码'
        bank_custom               = '  银行联动：Leonida Account 已有自定义联动代码，保持原样'
        bank_native               = '  银行联动：Leonida Account 已内置对 Vice Living 的支持，保持原样'
        bank_added                = '  银行联动：已添加到 Leonida Account，原文件已备份在同目录'
        bank_mismatch             = '  银行联动：当前 Leonida Account 版本不匹配，保持原样（不影响 Vice Living 正常运行）'
        copy_failed               = "以下文件复制校验失败（磁盘已满，或游戏仍在运行？）：`n  {0}"
        todo_av_lost              = '以下文件可能被杀毒软件误删：{0}。请在安全软件保护历史记录中恢复并允许（Windows 安全中心 > 保护历史记录），然后重新运行本安装程序。'
        note_vodka_native_mods    = '请在 VODKA 启动器中确保已开启「Native mods」选项以加载 mods 文件夹。'
        wont_work_yet             = '文件已复制，但 Vice Living 尚无法运行：'
        still_stuck               = '仍无法解决？请附上 {0} 提交反馈：https://github.com/pictoe/vice-living/issues'
        done_ok                   = '安装完成！启动游戏后打开手机（手柄十字键上或键盘上方向键）。应用位于手机主屏幕最后一页：在最后一行继续按「下」键即可看到（旧版 VISE 请打开「下一页」图标）。'
        good_to_know              = '提示：{0}'
        wrong_in_game             = '游戏内如遇问题，请附上 {0} 提交反馈：https://github.com/pictoe/vice-living/issues'
        like_it                   = '喜欢这款模组吗？欢迎前往 https://github.com/pictoe/vice-living 点个 Star，帮助更多玩家发现它。'
    }
}

function T([string]$Key, [object[]]$Fmt = @()) {
    $s = $L[$uiLang][$Key]
    if ($null -eq $s) { $s = $L['en'][$Key] }
    if ($Fmt.Count) { return ($s -f $Fmt) }
    return $s
}
function TEn([string]$Key, [object[]]$Fmt = @()) {
    $s = $L['en'][$Key]
    if ($Fmt.Count) { return ($s -f $Fmt) }
    return $s
}

function Say($t, $c = 'Gray') { Write-Host $t -ForegroundColor $c }
function Wait-Close { if ($Host.Name -eq 'ConsoleHost' -and -not $env:VL_NO_PAUSE) { Read-Host (T 'press_enter_close') | Out-Null } }
function Stop-With($t) { Say $t 'Red'; Wait-Close; exit 1 }

# Install.cmd opened inside the zip: Windows takes out that one file, and there is nothing beside it to install.
if (-not (Test-Path -LiteralPath (Join-Path $here 'mods\ViceLiving.asi')) -or -not (Test-Path -LiteralPath (Join-Path $here 'mods\ViceLiving\homes.txt'))) {
    Stop-With (T 'missing_files')
}
Get-ChildItem -LiteralPath $here -Recurse -File -EA SilentlyContinue | Where-Object { $_.Extension -notin '.jpg', '.png' } | Unblock-File -EA SilentlyContinue   # "this file came from another computer"

function Get-Sha($path) {  # not Get-FileHash: started from a PowerShell 7 window, Windows PowerShell can't always find it
    $sha = [Security.Cryptography.SHA256]::Create(); $in = [IO.File]::OpenRead($path)
    try { [BitConverter]::ToString($sha.ComputeHash($in)).Replace('-', '').ToLower() } finally { $in.Dispose(); $sha.Dispose() }
}

# ---- a newer version? Asked of GitHub's public release page; nothing about you is sent, and without internet it just goes on ----
if ($asks -and -not $Uninstall -and -not $NoUpdateCheck -and $version -ne 'dev') {
    try {
        [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
        $new = Invoke-RestMethod 'https://api.github.com/repos/pictoe/vice-living/releases/latest' -TimeoutSec 6 -UserAgent 'ViceLiving-installer'
        $newer = [version]($new.tag_name.TrimStart('v')) -gt [version]($version.TrimStart('v'))
    } catch { $newer = $false }
    if ($newer) {
        Say (T 'update_available' @($new.tag_name, $version)) 'Cyan'
        if ((Read-Host (T 'update_prompt' @($new.tag_name, $version))) -match '^\s*y') {
            $zip = $new.assets | Where-Object name -eq 'ViceLiving.zip' | Select-Object -First 1
            $sums = $new.assets | Where-Object name -eq 'SHA256SUMS.txt' | Select-Object -First 1
            if (-not $zip -or -not $sums) { Stop-With (T 'update_no_sums' @($repo)) }
            $dir = Join-Path $env:TEMP ('ViceLiving-' + $new.tag_name + '-' + (Get-Date -Format 'yyyyMMddHHmmss'))
            New-Item -ItemType Directory $dir | Out-Null
            Say (T 'downloading')
            try {
                $ProgressPreference = 'SilentlyContinue'   # its progress bar makes Windows PowerShell download ten times slower
                Invoke-WebRequest $zip.browser_download_url -OutFile (Join-Path $dir 'ViceLiving.zip') -UseBasicParsing
                Invoke-WebRequest $sums.browser_download_url -OutFile (Join-Path $dir 'SHA256SUMS.txt') -UseBasicParsing
            } catch { $why = $_.Exception.Message; Remove-Item -LiteralPath $dir -Recurse -Force -EA SilentlyContinue; Stop-With (T 'download_failed' @($why, $repo, $version)) }
            $want = Get-Content (Join-Path $dir 'SHA256SUMS.txt') | Where-Object { $_ -match '^([0-9a-fA-F]{64})\s+\*?ViceLiving\.zip\s*$' } | ForEach-Object { $Matches[1].ToLower() } | Select-Object -First 1
            if (-not $want -or (Get-Sha (Join-Path $dir 'ViceLiving.zip')) -ne $want) { Remove-Item -LiteralPath $dir -Recurse -Force -EA SilentlyContinue; Stop-With (T 'checksum_mismatch' @($repo)) }
            Add-Type -AssemblyName System.IO.Compression.FileSystem
            [IO.Compression.ZipFile]::ExtractToDirectory((Join-Path $dir 'ViceLiving.zip'), (Join-Path $dir 'ViceLiving'))
            Say (T 'download_ok' @($new.tag_name)) 'Green'
            $pass = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-STA', '-File', (Join-Path $dir 'ViceLiving\install.ps1'), '-NoUpdateCheck')
            if ($Runner) { $pass += '-Runner', $Runner.TrimEnd('\') }
            if ($Lang) { $pass += '-Lang', $Lang }
            & powershell.exe @pass
            $code = $LASTEXITCODE
            Remove-Item -LiteralPath $dir -Recurse -Force -EA SilentlyContinue   # 400 MB nobody needs any more
            exit $code
        }
    }
}

# ---- the game folder: the one with the game program in it (or VISE, or a mods folder with ViceHook) ----
$programs = 'vodka.exe', 'larp.exe', 'tequila.exe', 'clancy.exe', 'yotikz.exe', 'victory-suspect.exe', 'darner.exe', 'victory-amd.exe', 'vodka-continued.exe'
function Test-Runner($d) {
    if (-not $d -or -not (Test-Path -LiteralPath $d -PathType Container) -or $d.TrimEnd('\') -eq $here.TrimEnd('\')) { return $false }
    foreach ($f in $programs + 'vise_core.dll') { if (Test-Path -LiteralPath (Join-Path $d $f)) { return $true } }
    return [bool](Get-ChildItem -LiteralPath (Join-Path $d 'mods') -Filter 'ViceHook*.dll' -EA SilentlyContinue)
}
if (-not $Runner) {  # the zip was extracted into the game folder, or next to it
    $Runner = @((Split-Path $here -Parent), (Split-Path (Split-Path $here -Parent) -Parent)) | Where-Object { $_ -and (Test-Runner $_) } | Select-Object -First 1
    if ($Runner) { Say (T 'found_game' @($Runner)) 'Cyan' }
}
# Otherwise it's looked for: where the VODKA launcher starts the game, installed programs, and the places people unpack things.
function Find-Runners {
    $found = New-Object System.Collections.Generic.List[string]
    function Look($d) {
        if (-not $d) { return }
        $d = $d.TrimEnd('\')
        if ($found -contains $d -or $d.StartsWith($here.TrimEnd('\'), [StringComparison]::OrdinalIgnoreCase)) { return }
        foreach ($f in $programs) { if (Test-Path -LiteralPath (Join-Path $d $f) -PathType Leaf) { $found.Add($d); return } }
    }
    try { $cfg = Get-Content -LiteralPath (Join-Path $env:APPDATA 'app.skuza.vodka\launcher-config.json') -Raw -EA Stop | ConvertFrom-Json; if ($cfg.paths.larpExe) { Look (Split-Path $cfg.paths.larpExe) } } catch { }
    foreach ($k in 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\*', 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\*') {
        Get-ItemProperty $k -EA SilentlyContinue | Where-Object { $_.DisplayName -match 'vodka|larp|tequila|clancy|yotikz|suspect|darner|bogdy' -and $_.InstallLocation } | ForEach-Object { Look $_.InstallLocation.Trim('"') }
    }
    $like = 'vodka|larp|tequila|clancy|yotikz|suspect|darner|bogdy|gta|vice|game|leonida|runner|^bin$|mods?$'   # only folders with such names are opened further
    $roots = @($env:LOCALAPPDATA, "$env:LOCALAPPDATA\Programs", [Environment]::GetFolderPath('Desktop'), "$env:USERPROFILE\Downloads", [Environment]::GetFolderPath('MyDocuments'), $env:USERPROFILE)
    $roots += [IO.DriveInfo]::GetDrives() | Where-Object { $_.DriveType -eq 'Fixed' -and $_.IsReady } | ForEach-Object { $_.RootDirectory.FullName }
    foreach ($r in $roots) {
        if (-not $r -or -not (Test-Path -LiteralPath $r)) { continue }
        Look $r
        foreach ($a in Get-ChildItem -LiteralPath $r -Directory -EA SilentlyContinue) {
            if ($a.Name -notmatch $like) { continue }
            Look $a.FullName
            foreach ($b in Get-ChildItem -LiteralPath $a.FullName -Directory -EA SilentlyContinue) {
                Look $b.FullName
                if ($b.Name -match $like) { foreach ($c in Get-ChildItem -LiteralPath $b.FullName -Directory -EA SilentlyContinue) { Look $c.FullName } }
            }
        }
    }
    # with Vice Living in it already first, then the one played last
    , @($found | Sort-Object @{ Expression = { (Test-Path -LiteralPath (Join-Path $_ 'mods\ViceLiving.asi')) -or (Test-Path -LiteralPath (Join-Path $_ 'plugins\ViceLiving.asi')) }; Descending = $true },
        @{ Expression = { $t = [datetime]::MinValue; foreach ($f in 'vise.log', 'mods\ViceHook.log', 'logs') { $i = Get-Item -LiteralPath (Join-Path $_ $f) -EA SilentlyContinue; if ($i -and $i.LastWriteTime -gt $t) { $t = $i.LastWriteTime } }; $t }; Descending = $true })
}
if (-not $Runner -and $asks) {
    Say (T 'looking_game')
    $list = Find-Runners
    if ($list.Count) {
        for ($k = 0; $k -lt [Math]::Min(9, $list.Count); $k++) { Say "  $($k + 1). $($list[$k])" 'Cyan' }
        $say = if ($list.Count -eq 1) { T 'pick_one_prompt' } else { T 'pick_many_prompt' }
        $a = (Read-Host $say).Trim()
        if ($a -eq '') { $Runner = $list[0] } elseif ($a -match '^[1-9]$' -and [int]$a -le $list.Count) { $Runner = $list[[int]$a - 1] }
    }
}
if (-not $Runner -and $asks) {
    try {
        Add-Type -AssemblyName System.Windows.Forms
        $pick = New-Object System.Windows.Forms.FolderBrowserDialog
        $pick.Description = T 'dialog_desc'
        $pick.ShowNewFolderButton = $false
        Say (T 'dialog_hint') 'Cyan'
        $owner = New-Object System.Windows.Forms.Form -Property @{ TopMost = $true }
        if ($pick.ShowDialog($owner) -eq 'OK') { $Runner = $pick.SelectedPath }
    } catch { }
}
if (-not $Runner) { $Runner = Read-Host (T 'runner_prompt') }
$Runner = $Runner.Trim('"', ' ').TrimEnd('\')
if ($Runner -match '^[A-Za-z]:$') { $Runner += '\' }   # a whole drive was dropped
if (Test-Path -LiteralPath $Runner -PathType Leaf) { $Runner = Split-Path $Runner -Parent }                # vodka.exe itself was dropped
if ((Split-Path $Runner -Leaf) -in @('mods', 'plugins', 'scripts')) { $Runner = Split-Path $Runner -Parent }   # one of its folders was dropped
if (-not (Test-Path -LiteralPath $Runner)) { Stop-With (T 'no_folder' @($Runner)) }
# Tequila since 0.7.2 reads the main folder's mods with both engines (issue #42): its native engine names "tequila root" as the place.
function Test-MainMods($native) {
    $dll = Join-Path $native 'tequila_native.dll'
    try { (Test-Path -LiteralPath $dll) -and [Text.Encoding]::GetEncoding(28591).GetString([IO.File]::ReadAllBytes($dll)).Contains('from tequila root') } catch { $false }
}
if ((Split-Path $Runner -Leaf) -eq 'native' -and -not (Test-Path -LiteralPath (Join-Path $Runner 'vise_core.dll')) -and (Test-MainMods $Runner)) {   # native\ itself was dropped, as 1.25 said to
    $Runner = Split-Path $Runner -Parent; Say (T 'native_to_main' @($Runner)) 'Cyan'
}
# Coroq and VIctory-Bogdy for NVIDIA cards load VISE from a folder of VISE's own (their Mods tab, VISE's README): nothing in the program's folder would run us
$hookRunner = if (Test-Path -LiteralPath (Join-Path $Runner 'Coroq.exe')) { 'Coroq' } elseif ((Test-Path -LiteralPath (Join-Path $Runner 'Bogdy.exe')) -or (Test-Path -LiteralPath (Join-Path $Runner 'bogdy-engine.exe'))) { 'VIctory-Bogdy' } else { '' }
if ($hookRunner -and -not (Test-Path -LiteralPath (Join-Path $Runner 'vise_core.dll'))) { Stop-With (T 'kelvaroq_folder' @($hookRunner)) }
if (-not (Test-Runner $Runner)) {  # one folder too high: the only folder in it that looks like the game
    $in = @(Get-ChildItem -LiteralPath $Runner -Directory -EA SilentlyContinue | Where-Object { Test-Runner $_.FullName })
    if ($in.Count -eq 1) { $Runner = $in[0].FullName; Say (T 'one_folder_down' @($Runner)) 'Cyan' }
    elseif ($in.Count -gt 1) { Stop-With (T 'multi_game_folders' @($Runner, (($in | ForEach-Object { $_.FullName }) -join "`n  "))) }
}
# larp-more-better and larp keep the game program and VISE in bin\, with mods\ beside bin\ (issue #21): bin\ is the game folder
# there, and $top the folder that has mods\.
function Test-Hook($d) { [bool](Get-ChildItem -LiteralPath (Join-Path $d 'mods') -Filter 'ViceHook*.dll' -EA SilentlyContinue) }
function Test-Program($d) { [bool]($programs + 'vise_core.dll' | Where-Object { Test-Path -LiteralPath (Join-Path $d $_) }) }
if (-not (Test-Program $Runner) -and (Test-Program (Join-Path $Runner 'bin'))) { $Runner = Join-Path $Runner.TrimEnd('\') 'bin' }
# Tequila and Darner have two engines (issue #33): with the native one the game runs from native\, and only the mods in there are loaded.
# Tequila since 0.7.2 reads the main folder's with both, unless VISE is in native\ as well (tried on 0.8.1): then those in there.
$nativeOf = ''; $nativeDir = Join-Path $Runner 'native'
foreach ($n in @('Tequila', 'tequila'), @('Darner', 'darner')) {
    if ((Test-Path -LiteralPath (Join-Path $Runner "$($n[1]).exe")) -and (Test-Path -LiteralPath (Join-Path $nativeDir "$($n[1])_native.dll"))) { $nativeOf = $n[0] }
}
$viseInNative = $nativeOf -and (Test-Path -LiteralPath (Join-Path $nativeDir 'vise_core.dll'))
$mainForBoth = $nativeOf -eq 'Tequila' -and -not $viseInNative -and (Test-MainMods $nativeDir)
if ($mainForBoth) { $nativeOf = '' }
if ($viseInNative -and -not (Test-Path -LiteralPath (Join-Path $Runner 'vise_core.dll'))) { $Runner = $nativeDir; $nativeOf = ''; Say (T 'vise_in_native' @($Runner)) 'Cyan' }
$top = $Runner
if ((Split-Path $Runner -Leaf) -eq 'bin' -and -not (Test-Path -LiteralPath (Join-Path $Runner 'mods')) -and (Test-Path -LiteralPath (Join-Path (Split-Path $Runner -Parent) 'mods'))) { $top = Split-Path $Runner -Parent }
# Where the mod goes (2026-12-18): ViceHook in mods\ loads the .asi files beside it (VODKA's native mods). With no ViceHook
# there, only VISE's own ViceHook bridge (ViceHook.dll beside vise_core.dll) can run it, and that one loads plugins\.
$hookInMods = Test-Hook $top
$viseBridge = (Test-Path -LiteralPath (Join-Path $Runner 'vise_core.dll')) -and (Test-Path -LiteralPath (Join-Path $Runner 'ViceHook.dll'))
if (-not $Into) { $Into = if (($hookInMods -and $top -eq $Runner) -or -not $viseBridge) { 'mods' } else { 'plugins' } }
$mods = Join-Path $(if ($Into -eq 'mods') { $top } else { $Runner }) $Into
if ($Into -eq 'mods' -and -not (Test-Path -LiteralPath $mods)) {
    if (Test-Runner $Runner) { New-Item -ItemType Directory -Force $mods | Out-Null }
    else { Stop-With (T 'not_game_folder' @($Runner)) }
}
if ($Into -eq 'plugins' -and $viseBridge) {
    Say $(if ($hookInMods) { T 'into_bin_plugins' } else { T 'into_plugins' }) 'Yellow'
    Say (T 'everything_works') 'Yellow'
}
if ($Into -eq 'plugins' -and -not $viseBridge) { Stop-With (T 'no_vise_for_plugins' @($Runner)) }

# What would keep it from running, said again at the end: these used to be a line that scrolled by above a green "Done".
$todo = @(); $notes = @()
function Add-Todo([string]$Key, [object[]]$Fmt = @(), [object[]]$EnFmt = $null) {
    $ef = if ($null -ne $EnFmt) { $EnFmt } else { $Fmt }
    $script:todo += [pscustomobject]@{ Key = $Key; Text = (T $Key $Fmt); En = (TEn $Key $ef) }
}
function Add-Note([string]$Key, [object[]]$Fmt = @()) {
    $script:notes += [pscustomobject]@{ Key = $Key; Text = (T $Key $Fmt) }
}

if ($Into -eq 'mods' -and -not $hookInMods) {
    if ($viseBridge) { Add-Todo 'todo_no_mods_loader' }
    else { Add-Todo 'todo_no_loader' }
}
# ---- which runner and VISE this is, and whether we have played with them ----
# Tested by us with the whole in-game test: add a version here when it has passed.
$testedVodka = @{ '185f9c0a669d08fd' = '0.7.7'; 'f48d913f99a127c7' = '0.8.1' }   # vodka.exe carries no version, so its fingerprint
$testedLmb = '0.8.1', '0.9.1'   # larp-more-better: homes, phone apps, money and menus tried in the game, not the whole test
# The runners that came after VODKA (its last version is from 24 Dec 2026): played with by us, fingerprint = version.
$runnerNames = @{ 'tequila.exe' = 'Tequila'; 'clancy.exe' = 'Clancy'; 'yotikz.exe' = 'Yotikz'; 'victory-suspect.exe' = 'Suspect'; 'darner.exe' = 'Darner'; 'victory-amd.exe' = 'VIctory-Bogdy'; 'vodka-continued.exe' = 'VODKA Continued' }
$testedOther = @{ '14bb0a596745887d' = '0.7.1'; '0869b910a8b6d71d' = '0.8.1'; 'ac3d36b67a419881' = '1.1.3' }
$testedVise = '0.6.0', '0.8.0', '0.9.5', '0.9.8', '0.9.9', '0.9.10', '1.0.1', '1.1.0', '1.2.0', '1.2.1', '1.2.2'
$runnerIs = ''; $runnerIsDisplay = ''; $viseIs = ''
$exe = $programs | ForEach-Object { Join-Path $Runner $_ } | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
if ($exe) {
    $build = [string](Get-Content -LiteralPath (Join-Path $Runner 'BUILD.txt') -TotalCount 1 -EA SilentlyContinue)   # "LarpMoreBetter 0.8.1 for Windows x64"
    $lmb = if ($build -match '^LarpMoreBetter ([0-9.]+)') { $Matches[1] } else { '' }
    $launch = [string](Get-Item -LiteralPath (Join-Path $Runner 'vodka-launcher.exe') -EA SilentlyContinue).VersionInfo.ProductVersion
    $core = $testedVodka[(Get-Sha $exe).Substring(0, 16)]
    $other = $runnerNames[(Split-Path $exe -Leaf)]   # one of the newer runners: its name, and its version when we know this build
    $otherVer = if ($other) { $testedOther[(Get-Sha $exe).Substring(0, 16)] } else { '' }
    $runnerIs = if ($lmb) { "larp-more-better $lmb" } elseif ($other) { ("$other " + $(if ($otherVer) { $otherVer } else { TEn 'ver_unknown' })) } else { (Split-Path $exe -Leaf).Replace('.exe', '') + ' ' + $(if ($core) { $core } elseif ($launch) { TEn 'ver_launcher' @($launch) } else { TEn 'ver_unknown' }) }
    $runnerIsDisplay = if ($lmb) { "larp-more-better $lmb" } elseif ($other) { ("$other " + $(if ($otherVer) { $otherVer } else { T 'ver_unknown' })) } else { (Split-Path $exe -Leaf).Replace('.exe', '') + ' ' + $(if ($core) { $core } elseif ($launch) { T 'ver_launcher' @($launch) } else { T 'ver_unknown' }) }
    if ($core -and $launch -and $launch -ne $core) { Add-Note 'note_mixed_vodka' @($core, $launch) }
    elseif (-not $core -and -not $otherVer -and $lmb -notin @($testedLmb)) { Add-Note 'note_untested_runner' @($runnerIsDisplay, (($testedVodka.Values | Sort-Object) -join ', '), (@($testedLmb) -join ', '), (T 'tested_tequila')) }
}
# larp-more-better 0.9 (26 Dec 2026) is built differently: larp.exe stands in the main folder with larp_runtime.dll beside it, and only a VISE
# beside them is loaded, not one in bin\ (their issue 1051). VISE 1.0.1 can't put apps on the phone there (VISE's issue 535); with 1.1.0 we played on 0.9.1.
$lmb09 = Test-Path -LiteralPath (Join-Path $Runner 'larp_runtime.dll')
if ($lmb09) {
    $lmbIs = try { [string](Get-Content -LiteralPath (Join-Path $Runner 'release-manifest.json') -Raw -EA Stop | ConvertFrom-Json).version } catch { '' }
    $runnerIs = "larp-more-better $(if ($lmbIs) { $lmbIs } else { TEn 'lmb_09_or_newer' })"
    $runnerIsDisplay = "larp-more-better $(if ($lmbIs) { $lmbIs } else { T 'lmb_09_or_newer' })"
    $notes = @($notes | Where-Object { $_.Key -ne 'note_untested_runner' })
    if (-not $viseBridge -and (Test-Path -LiteralPath (Join-Path $Runner 'bin\vise_core.dll'))) {
        $todo = @($todo | Where-Object { $_.Key -ne 'todo_no_loader' })
        Add-Todo 'todo_lmb09_vise_bin' @($runnerIsDisplay) @($runnerIs)
    }
    $vNow = try { [version](([string](Get-Content -LiteralPath (Join-Path $Runner 'vise-bundle.json') -Raw -EA Stop | ConvertFrom-Json).version) -replace '[^0-9.].*$', '') } catch { $null }
    if (-not $vNow -or $vNow -lt [version]'1.1.0') { Add-Note 'note_lmb09_vise_old' }
}
if ($nativeOf) {
    Add-Note $(if ($viseInNative) { 'note_native_engine_vise' } else { 'note_native_engine_novise' }) @($nativeOf)
}
$cfgFile = @((Join-Path $Runner 'launcher-config.json'), $(if ($env:APPDATA) { Join-Path $env:APPDATA 'app.skuza.vodka\launcher-config.json' })) | Where-Object { $_ -and (Test-Path -LiteralPath $_) } | Select-Object -First 1
if ($cfgFile -and (Test-Path -LiteralPath (Join-Path $Runner 'vodka-launcher.exe'))) {
    try { $starts = Split-Path ([string](Get-Content -LiteralPath $cfgFile -Raw | ConvertFrom-Json).paths.larpExe) } catch { $starts = '' }
    if ($starts -and $starts.TrimEnd('\') -ne $Runner.TrimEnd('\') -and (Test-Path -LiteralPath $starts)) { Add-Note 'note_launcher_other' @($starts) }
}
try { $viseIs = [string](Get-Content -LiteralPath (Join-Path $Runner 'vise-bundle.json') -Raw -EA Stop | ConvertFrom-Json).version } catch { $viseIs = '' }
if ($viseIs -like '0.9.0*') { Add-Note 'note_vise_090' }
elseif ($viseIs -and $viseIs -notin $testedVise) { Add-Note 'note_untested_vise' @($viseIs, ($testedVise -join ', ')) }
if ($hookInMods -and $viseBridge -and $viseIs -match '^0\.9\.[0-8]') { Add-Note 'note_two_vicehooks' @($viseIs) }

# VISE's own menu leaves F4 to Kerosene only when Kerosene.asi is beside it in plugins\ (seen 25 Dec 2026, VISE 0.9.10): else F4
# opens both, one on top of the other, and every key goes to both. Nothing of ours, but adding VISE for Vice Living is how it starts.
if ((Test-Path -LiteralPath (Join-Path $Runner 'plugins\vise-menu.asi')) -and (Test-Path -LiteralPath (Join-Path $top 'mods\Kerosene.asi')) -and -not (Test-Path -LiteralPath (Join-Path $Runner 'plugins\Kerosene.asi'))) {
    Add-Note 'note_f4_conflict'
}

# The game, its launcher or our phone still running from this folder keeps the files in use
$busy = @(Get-Process -EA SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($Runner.TrimEnd('\') + '\', [StringComparison]::OrdinalIgnoreCase) -and $_.ProcessName -notmatch 'launcher' })
$phoneLeft = @($busy | Where-Object { $_.ProcessName -eq 'ViceLivingPhone' })
if ($busy.Count -and $busy.Count -eq $phoneLeft.Count) { $phoneLeft | Stop-Process -Force -EA SilentlyContinue; Start-Sleep -Milliseconds 500; $busy = @() }   # our own phone, left over
if ($busy.Count) { Stop-With (T 'close_game' @(($busy.ProcessName | Sort-Object -Unique) -join ', ')) }

# ---- what's yours: homes, cars, businesses, furniture, outfits, pets, savings, your own prices and clothes packs ----
# Everything in the ViceLiving folder that the release doesn't bring. It's copied to Documents\Vice Living\backup before every
# install and uninstall (the mod does the same once a day when you play), and a new game folder can get it back from there.
$data = Join-Path $here 'mods\ViceLiving'
if (-not $Backups) { $Backups = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Vice Living\backup' }
function Get-Own($folder) {
    $own = @()
    foreach ($f in Get-ChildItem -LiteralPath $folder -File -EA SilentlyContinue) {
        if ($f.Extension -notin '.ini', '.txt' -or $f.Name -in 'install-report.txt', 'setscan.txt', 'command.txt', 'no-backup.txt', 'backup.ini') { continue }
        if ($f.Name -eq 'models-own.txt' -or -not (Test-Path -LiteralPath (Join-Path $data $f.Name))) { $own += $f.Name }
    }
    foreach ($f in Get-ChildItem -LiteralPath (Join-Path $folder 'designs') -Filter '*.txt' -File -EA SilentlyContinue) { $own += "designs\$($f.Name)" }   # home designs (1.23)
    foreach ($f in Get-ChildItem -LiteralPath (Join-Path $folder 'phone\app\lang') -Filter '*.txt' -File -EA SilentlyContinue) {   # a language file of your own (1.23)
        if (-not (Test-Path -LiteralPath (Join-Path $data "phone\app\lang\$($f.Name)"))) { $own += "phone\app\lang\$($f.Name)" }
    }
    foreach ($d in Get-ChildItem -LiteralPath (Join-Path $folder 'clothes') -Directory -EA SilentlyContinue) {
        if (Test-Path -LiteralPath (Join-Path $data "clothes\$($d.Name)")) { continue }
        $own += Get-ChildItem -LiteralPath $d.FullName -Recurse -File | ForEach-Object { $_.FullName.Substring($folder.TrimEnd('\').Length + 1) }
    }
    $own += @(Get-ChildItem -LiteralPath (Join-Path $folder 'worlds') -Recurse -File -EA SilentlyContinue | ForEach-Object { $_.FullName.Substring($folder.TrimEnd('\').Length + 1) })   # what single saves have of their own (1.27)
    foreach ($d in Get-ChildItem -LiteralPath (Join-Path $folder 'addons') -Directory -EA SilentlyContinue) {   # add-ons (1.26); one over 50 MB isn't copied; uninstalling leaves them all where they are
        $all = @(Get-ChildItem -LiteralPath $d.FullName -Recurse -File)
        if (($all | Measure-Object Length -Sum).Sum -gt 50MB) { continue }
        $own += $all | ForEach-Object { $_.FullName.Substring($folder.TrimEnd('\').Length + 1) }
    }
    , $own
}
function Get-BackupName {  # the game folder's name and four digits made from its whole path: two folders called vodka stay apart
    [uint64]$h = 2166136261
    foreach ($c in $Runner.TrimEnd('\').ToLowerInvariant().ToCharArray()) { $h = (($h -bxor [uint64][int]$c) * 16777619) -band 0xFFFFFFFFL }
    (Split-Path $Runner -Leaf).Trim(':', '\') + '-' + ($h -band 0xFFFF).ToString('x4')
}
function Backup-Own($folder) {
    $own = Get-Own $folder
    if (-not (@($own) | Where-Object { $_ -ne 'models-own.txt' })) { return '' }
    # a language file the release brings too, with other texts in it: maybe your corrections, so it's copied before it's replaced
    foreach ($f in Get-ChildItem -LiteralPath (Join-Path $folder 'phone\app\lang') -Filter '*.txt' -File -EA SilentlyContinue) {
        $ours = Join-Path $data "phone\app\lang\$($f.Name)"
        if ((Test-Path -LiteralPath $ours) -and (Get-Sha $ours) -ne (Get-Sha $f.FullName)) { $own += "phone\app\lang\$($f.Name)" }
    }
    $to = Join-Path (Join-Path $Backups (Get-BackupName)) (Get-Date -Format 'yyyy-MM-dd HHmmss')
    for ($k = 2; Test-Path -LiteralPath $to; $k++) { $to = ($to -replace ' \(\d+\)$', '') + " ($k)" }   # two folders in the same second
    try {
        foreach ($f in $own) {
            $t = Join-Path $to $f
            New-Item -ItemType Directory -Force (Split-Path $t) | Out-Null
            Copy-Item -LiteralPath (Join-Path $folder $f) -Destination $t
            if ((Get-Sha (Join-Path $folder $f)) -ne (Get-Sha $t)) { throw "$f" }
        }
    } catch { Say (T 'backup_failed' @($to, $_.Exception.Message)) 'Yellow'; return '' }
    $to
}

if ($Uninstall) {
    $where = @((Join-Path $top 'mods'), (Join-Path $Runner 'plugins')) + @(if ($mainForBoth) { (Join-Path $nativeDir 'mods'), (Join-Path $nativeDir 'plugins') })
    $where = @($where | Where-Object { (Test-Path -LiteralPath (Join-Path $_ 'ViceLiving')) -or (Test-Path -LiteralPath (Join-Path $_ 'ViceLiving.asi')) })
    if (-not $where.Count) { Stop-With (T 'not_installed' @($Runner)) }
    if ($asks -and (Read-Host (T 'uninstall_confirm' @($Runner))) -notmatch '^\s*y') { Say (T 'nothing_changed'); Wait-Close; exit 0 }
    foreach ($m in $where) {
        $folder = Join-Path $m 'ViceLiving'
        $own = Get-Own $folder
        $saved = Backup-Own $folder
        if ((@($own) | Where-Object { $_ -ne 'models-own.txt' }) -and -not $saved) { Stop-With (T 'uninstall_backup_failed' @($Backups)) }
        foreach ($f in 'ViceLiving.asi', 'ViceLiving.asi.off') { $x = Join-Path $m $f; if (Test-Path -LiteralPath $x) { Remove-Item -LiteralPath $x -Force } }
        $keep = @{}; foreach ($f in $own) { $keep[$f] = 1 }
        if (Test-Path -LiteralPath $folder) {
            foreach ($f in Get-ChildItem -LiteralPath $folder -Recurse -File) { $rel = $f.FullName.Substring($folder.Length + 1); if (-not $keep[$rel] -and $rel -notlike 'addons\*') { Remove-Item -LiteralPath $f.FullName -Force } }
            Get-ChildItem -LiteralPath $folder -Recurse -Directory | Sort-Object { $_.FullName.Length } -Descending | Where-Object { -not (Get-ChildItem -LiteralPath $_.FullName -Force) } | ForEach-Object { Remove-Item -LiteralPath $_.FullName -Force }
            if (-not (Get-ChildItem -LiteralPath $folder -Force)) { Remove-Item -LiteralPath $folder -Force }
        }
        if ($saved) { Say (T 'yours_stays' @($folder)) 'Green'; Say (T 'backup_copy_in' @($saved)) 'Green' }
    }
    foreach ($f in 'plugins\ViceLivingLink.asi', 'scripts\vice_living_phone.luau', 'scripts\vl_map_homes.png') { $x = Join-Path $Runner $f; if (Test-Path -LiteralPath $x) { Remove-Item -LiteralPath $x -Force } }
    # the pages it drew last and the icons it made for the phone (v1.22)
    $drawn = Join-Path $Runner 'scripts\vice_living'
    if (Test-Path -LiteralPath $drawn) { Remove-Item -LiteralPath $drawn -Recurse -Force }
    $laFile = Join-Path $Runner 'scripts\leonida_account.luau'
    if (Test-Path -LiteralPath $laFile) {  # our lines go; anything Leonida Account changed since stays
        $la = [IO.File]::ReadAllText($laFile)
        $clean = [regex]::Replace($la, '(?s)-- \[vice-living-link[^\r\n]*.*?-- \[/vice-living-link\][^\r\n]*\r?\n', '')
        if ($clean -ne $la) {
            $clean = [regex]::Replace($clean, '(?m)^    linkTick\(\)\r?\n', '')
            $clean = [regex]::Replace($clean, '(?m)^                elseif kind == "[PI]" then "Vice Living [-+]" \.\. a\r?\n', '')
            [IO.File]::WriteAllText($laFile, $clean)
            Say (T 'bank_link_removed')
        }
    }
    Say (T 'uninstalled_ok') 'Green'
    if ($where | Where-Object { Test-Path -LiteralPath (Join-Path $_ 'CharacterCreator.asi') }) {
        Say (T 'cc_warn_1') 'Yellow'
        Say (T 'cc_warn_2') 'Yellow'
    }
    Wait-Close; exit 0
}
$saved = ''
foreach ($m in (Join-Path $top 'mods'), (Join-Path $Runner 'plugins')) { $b = Backup-Own (Join-Path $m 'ViceLiving'); if ($b) { $saved = $b } }
if ($saved) { Say (T 'backup_saved' @($saved)) }

# ---- the mod and its data ----
$copied = 0; $bad = @(); $placed = New-Object System.Collections.Generic.List[string]
function Copy-Checked($src, $dst) {
    New-Item -ItemType Directory -Force (Split-Path $dst -Parent) | Out-Null
    Copy-Item -LiteralPath $src -Destination $dst -Force
    if ((Get-Sha $src) -ne (Get-Sha $dst)) { $script:bad += $dst } else { $script:copied++ }
    $script:placed.Add($dst)
}
Say (T 'installing_into' @($mods)) 'Cyan'
Copy-Checked (Join-Path $here 'mods\ViceLiving.asi') (Join-Path $mods 'ViceLiving.asi')
$dataTo = Join-Path $mods 'ViceLiving'
$all = @(Get-ChildItem -LiteralPath $data -Recurse -File)
$photos = @($all | Where-Object { $_.Extension -in '.jpg', '.png' })
foreach ($f in $all) {
    if ($f.Name -eq 'models-own.txt' -and (Test-Path -LiteralPath (Join-Path $dataTo 'models-own.txt'))) { continue }   # yours to fill in
    if ($f.Extension -notin '.jpg', '.png') { Copy-Checked $f.FullName (Join-Path $dataTo $f.FullName.Substring($data.Length + 1)) }
}
# The phone's thousands of photos go over in one go and their sizes are compared (a checksum each took three minutes)
Say (T 'copying_photos' @($photos.Count))
try { & robocopy.exe $data $dataTo *.jpg *.png /S /MT:16 /R:2 /W:1 /NFL /NDL /NJH /NJS /NP | Out-Null } catch { }
$there = @{}
foreach ($f in Get-ChildItem -LiteralPath $dataTo -Recurse -File) { $there[$f.FullName.Substring($dataTo.Length + 1)] = $f.Length }
foreach ($f in $photos) {
    $rel = $f.FullName.Substring($data.Length + 1)
    if ($there[$rel] -eq $f.Length) { $copied++; $placed.Add((Join-Path $dataTo $rel)) } else { Copy-Checked $f.FullName (Join-Path $dataTo $rel) }
}
$global:LASTEXITCODE = 0   # robocopy's own numbers aren't errors
Say (T 'files_copied' @($copied))
# A copy in the other folder would load twice (VISE's bridge loads plugins\ beside a ViceHook in mods\): it's turned off,
# and your homes, cars and outfits there come along when this folder doesn't have them yet.
$other = if ($Into -eq 'mods') { Join-Path $Runner 'plugins' } else { Join-Path $top 'mods' }
if (Test-Path -LiteralPath (Join-Path $other 'ViceLiving.asi')) {
    Move-Item -Force -LiteralPath (Join-Path $other 'ViceLiving.asi') -Destination (Join-Path $other 'ViceLiving.asi.off')
    $kept = 0
    $oldData = Join-Path $other 'ViceLiving'
    foreach ($f in Get-ChildItem -LiteralPath $oldData -Recurse -File -EA SilentlyContinue) {  # (your own clothes packs are in folders of their own)
        $rel = $f.FullName.Substring($oldData.Length).TrimStart('\')
        if ($rel -like 'phone\*') { continue }  # the phone's own pages came with the new copy
        $to = Join-Path (Join-Path $mods 'ViceLiving') $rel
        if ((Test-Path -LiteralPath (Join-Path $data $rel)) -or (Test-Path -LiteralPath $to)) { continue }
        New-Item -ItemType Directory -Force (Split-Path $to) | Out-Null
        Copy-Item -LiteralPath $f.FullName -Destination $to; $kept++
    }
    Say (T 'old_copy_off' @($other, $kept)) 'Yellow'
}

# 1.25 told Tequila's players to put a copy in native\ too. Since 0.7.2 native\mods is loaded beside the main folder's, so everything came
# twice, and each copy kept homes of its own. One stays, here; what's yours comes from the one that has more.
if ($mainForBoth) {
    function Get-Weight($folder) { [long](Get-ChildItem -LiteralPath $folder -Filter '*.ini' -File -EA SilentlyContinue | Measure-Object Length -Sum).Sum }
    foreach ($o in 'mods', 'plugins') {
        $second = Join-Path $nativeDir $o
        if (-not (Test-Path -LiteralPath (Join-Path $second 'ViceLiving.asi'))) { continue }
        $theirs = Join-Path $second 'ViceLiving'
        if ((Get-Weight $theirs) -gt (Get-Weight $dataTo) -and ($saved -or -not (Get-Weight $dataTo))) {
            $yours = Get-Own $theirs   # (one array: not to be walked straight from the call)
            foreach ($f in $yours) { Copy-Checked (Join-Path $theirs $f) (Join-Path $dataTo $f) }
            Say (T 'native_copy_yours') 'Yellow'
        }
        Move-Item -Force -LiteralPath (Join-Path $second 'ViceLiving.asi') -Destination (Join-Path $second 'ViceLiving.asi.off')
        Say (T 'native_copy_off' @($second)) 'Yellow'
    }
}

if (-not (@(Get-Own $dataTo) | Where-Object { $_ -ne 'models-own.txt' })) {  # nothing of yours here: another game folder's copy?
    $last = Get-ChildItem -LiteralPath $Backups -Directory -EA SilentlyContinue | ForEach-Object { Get-ChildItem -LiteralPath $_.FullName -Directory -EA SilentlyContinue } |
        Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'homes.ini') } | Sort-Object { (Get-Item -LiteralPath (Join-Path $_.FullName 'homes.ini')).LastWriteTime } | Select-Object -Last 1
    if ($last -and ($asks -or $Restore)) {
        $dt = (Get-Item -LiteralPath (Join-Path $last.FullName 'homes.ini')).LastWriteTime
        $day = if ($uiLang -eq 'zh-CN') { $dt.ToString('yyyy-MM-dd') } else { $dt.ToString('d MMMM', [Globalization.CultureInfo]::InvariantCulture) }
        $from = $last.Parent.Name -replace '-[0-9a-f]{4}$', ''
        Say (T 'restore_found' @($day, $from)) 'Cyan'
        Say (T 'restore_hint')
        if ($Restore -or (Read-Host (T 'restore_prompt')) -match '^\s*y') {
            foreach ($f in Get-ChildItem -LiteralPath $last.FullName -Recurse -File) { Copy-Checked $f.FullName (Join-Path $dataTo $f.FullName.Substring($last.FullName.Length + 1)) }
            Say (T 'restore_done') 'Green'
        }
    }
}

# ---- the phone apps (v1.16: Vice Living's own phone, on VISE) ----
# The pages, photos and the phone host (ViceLivingPhone.exe) came with the ViceLiving folder above. VISE runs the rest:
# plugins\ViceLivingLink.asi starts the host, scripts\vice_living_phone.luau puts the apps on the phone.
$vise = Test-Path -LiteralPath (Join-Path $Runner 'vise_core.dll')
if ($NoApps) { Say (T 'apps_skipped') 'Yellow' }
elseif (-not $vise) {
    $locKey = if ($top -ne $Runner) { 'loc_bin' } else { 'loc_this_folder' }
    Add-Todo 'todo_no_vise' @((T $locKey)) @((TEn $locKey))
} else {
    Copy-Checked (Join-Path $here 'plugins\ViceLivingLink.asi') (Join-Path $Runner 'plugins\ViceLivingLink.asi')
    Copy-Checked (Join-Path $here 'scripts\vl_map_homes.png') (Join-Path $Runner 'scripts\vl_map_homes.png')
    Copy-Checked (Join-Path $here 'scripts\vice_living_phone.luau') (Join-Path $Runner 'scripts\vice_living_phone.luau')
    $n = (Get-ChildItem -LiteralPath (Join-Path $mods 'ViceLiving\phone') -Recurse -File -Include *.jpg -EA SilentlyContinue).Count
    Say (T 'apps_installed' @($n)) 'Green'
    # What the apps need: VISE 0.6, its script plugin, and Microsoft's WebView2 (part of Windows 11; some Windows 10 PCs lack it)
    try { $viseVersion = [string](Get-Content -LiteralPath (Join-Path $Runner 'vise-bundle.json') -Raw -EA Stop | ConvertFrom-Json).version } catch { $viseVersion = '' }
    $v = $null
    if ([version]::TryParse(($viseVersion -replace '[^0-9.].*$', ''), [ref]$v) -and $v -lt [version]'0.6') { Add-Todo 'todo_vise_old' @($viseVersion) }
    if (-not (Test-Path -LiteralPath (Join-Path $Runner 'plugins\vise-luau.asi'))) { Add-Todo 'todo_no_luau' }
    if (-not (Test-Path -LiteralPath (Join-Path $Runner 'scripts\lib\ui_kit_draw.luau'))) { Add-Todo 'todo_no_lib' }
    $guid = '{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}'
    $webview = @("HKLM:\SOFTWARE\WOW6432Node\Microsoft\EdgeUpdate\Clients\$guid", "HKLM:\SOFTWARE\Microsoft\EdgeUpdate\Clients\$guid", "HKCU:\Software\Microsoft\EdgeUpdate\Clients\$guid") |
        ForEach-Object { (Get-ItemProperty $_ -EA SilentlyContinue).pv } | Where-Object { $_ -and $_ -ne '0.0.0.0' } | Select-Object -First 1
    # VISE runs at most max_scripts scripts (32 unless vise.ini says otherwise, 64 at the most) and none of them when the
    # folder holds more: the apps then never show. Room for them is made in vise.ini, the old file kept beside it.
    $luau = @(Get-ChildItem -LiteralPath (Join-Path $Runner 'scripts') -File -Filter '*.luau' -EA SilentlyContinue).Count
    $iniFile = Join-Path $Runner 'vise.ini'
    $ini = if (Test-Path -LiteralPath $iniFile) { [IO.File]::ReadAllText($iniFile) } else { '' }
    $row = [regex]::Match($ini, '(?m)^[ \t]*max_scripts[ \t]*=[ \t]*(\d+)')
    $most = if ($row.Success) { [int]$row.Groups[1].Value } else { 32 }
    if ($luau -gt 64) { Add-Todo 'todo_too_many_scripts' @($luau) }
    elseif ($luau -gt $most) {
        if ($ini) { Copy-Item -LiteralPath $iniFile -Destination "$iniFile.before-vice-living" -Force }
        $ini = if ($row.Success) { $ini.Remove($row.Groups[1].Index, $row.Groups[1].Length).Insert($row.Groups[1].Index, '64') }
               elseif ($ini -match '(?m)^[ \t]*\[luau\]') { [regex]::Replace($ini, '(?m)^[ \t]*\[luau\][^\r\n]*', { param($m) $m.Value + "`r`nmax_scripts = 64" }) }
               else { $(if ($ini) { $ini.TrimEnd() + "`r`n`r`n" } else { '' }) + "[luau]`r`nmax_scripts = 64`r`n" }
        [IO.File]::WriteAllText($iniFile, $ini)
        Say (T 'raised_max_scripts' @($most, $luau)) 'Green'
    }
    if (-not $webview) { Add-Todo 'todo_no_webview2' }
}

# ---- what older versions (v1.8 to v1.15.1) left in phone-kit ----
# They copied the apps into scripts\phone_kit\apps\living-* and changed two of phone-kit's files, keeping the old ones as
# *.before-vice-living. The apps go (they'd show twice), and phone-kit's files are put back as their author made them when
# they still hold our changes. Nothing else of phone-kit's is touched: phone-kit and its own apps keep working.
$kit = Join-Path $Runner 'scripts\phone_kit'
if (Test-Path -LiteralPath $kit) {
    $gone = 0
    foreach ($d in Get-ChildItem -LiteralPath (Join-Path $kit 'apps') -Directory -Filter 'living-*' -EA SilentlyContinue) { Remove-Item -LiteralPath $d.FullName -Recurse -Force; $gone++ }
    foreach ($d in @((Join-Path $kit 'vice-living'), (Join-Path $kit 'old-vice-living'))) { if (Test-Path -LiteralPath $d) { Remove-Item -LiteralPath $d -Recurse -Force; $gone++ } }
    $back = 0
    foreach ($f in @(@((Join-Path $Runner 'scripts\phone_kit_runtime.luau'), @('opened_at < 8.0', 'close("another app"); drop_frames()', 'okR, downR', 'local vlK =')),
                     @((Join-Path $kit 'sdk\phone-kit.js'), @('Vice Living: one key')))) {
        $file = $f[0]; $old = "$file.before-vice-living"
        if (-not (Test-Path -LiteralPath $old) -or -not (Test-Path -LiteralPath $file)) { continue }
        $text = [IO.File]::ReadAllText($file)
        if (@($f[1] | Where-Object { $text.Contains($_) }).Count) { Copy-Item -LiteralPath $old -Destination $file -Force; Remove-Item -LiteralPath $old; $back++ }
    }
    if ($gone -or $back) { Say (T 'phone_kit_cleaned' @($gone, $back)) 'Green' }
}

# ---- the Leonida Account link (v1.13): pay from that bank mod's account, and income BuckMe can't hold goes into it ----
# ViceLivingLink.asi is a small VISE plugin (VISE 0.5.0+) carrying Vice Living's messages over VISE's event bus. The bank's
# side is a block added to Leonida Account's script (MIT, wnonymoux-rgb/leonida-account), its old file kept as
# leonida_account.luau.before-vice-living. -NoBankLink leaves both out.
if (-not $NoBankLink -and (Test-Path -LiteralPath (Join-Path $Runner 'vise_core.dll'))) {
    Copy-Checked (Join-Path $here 'plugins\ViceLivingLink.asi') (Join-Path $Runner 'plugins\ViceLivingLink.asi')
    $laFile = Join-Path $Runner 'scripts\leonida_account.luau'
    if (-not (Test-Path -LiteralPath $laFile)) { Say (T 'bank_no_la') }
    else {
        $la = [IO.File]::ReadAllText($laFile)
        $eol = if ($la.Contains("`r`n")) { "`r`n" } else { "`n" }
        $block = ([IO.File]::ReadAllText((Join-Path $here 'link\leonida_account_link.luau')) -replace "`r?`n", $eol).TrimEnd() + $eol
        $old = [regex]::Match($la, '(?s)-- \[vice-living-link[^\r\n]*.*?-- \[/vice-living-link\][^\r\n]*\r?\n')
        $tickAt = [regex]::Matches($la, [regex]::Escape('vise.on_tick(function(_dt: number)'))
        $menuAt = [regex]::Matches($la, '(?m)^    menuTick\(\)\r?$')
        $histAt = [regex]::Matches($la, '(?m)^                else a\r?$')
        # A block already there is replaced only when it is one Vice Living shipped, word for word: one Leonida Account's author
        # took into their own script and changed since stays as they made it. Likewise a script that answers the requests
        # without our block (their own version of it) is left alone. $shipped: SHA-256 of every earlier block, line ends
        # and trailing spaces ignored; add the old one's here when link\leonida_account_link.luau changes.
        $shipped = @()
        function Get-BlockHash($t) {
            $n = (($t -replace "`r", '') -split "`n" | ForEach-Object { $_.TrimEnd() }) -join "`n"
            $sha = [Security.Cryptography.SHA256]::Create()
            -join ($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($n.Trim())) | ForEach-Object { $_.ToString('x2') })
        }
        if ($old.Success) {
            $oldHash = Get-BlockHash $old.Value
            if ($oldHash -eq (Get-BlockHash $block)) { Say (T 'bank_already') }
            elseif ($shipped -contains $oldHash) { $la = $la.Remove($old.Index, $old.Length).Insert($old.Index, $block); [IO.File]::WriteAllText($laFile, $la); Say (T 'bank_updated') 'Green' }
            else { Say (T 'bank_custom') }
        } elseif ($la.Contains('leonida_account.request')) {
            Say (T 'bank_native')
        } elseif ($tickAt.Count -eq 1 -and $menuAt.Count -eq 1 -and $histAt.Count -eq 1) {
            $bak = "$laFile.before-vice-living"
            if (-not (Test-Path -LiteralPath $bak)) { Copy-Item -LiteralPath $laFile -Destination $bak }
            # from the end back (menuTick, the tick, the history), so the earlier places don't move
            $la = $la.Insert($menuAt[0].Index + $menuAt[0].Value.TrimEnd("`r").Length, $eol + '    linkTick()')
            $la = $la.Insert($tickAt[0].Index, $block)
            $la = $la.Insert($histAt[0].Index, '                elseif kind == "P" then "Vice Living -" .. a' + $eol + '                elseif kind == "I" then "Vice Living +" .. a' + $eol)
            [IO.File]::WriteAllText($laFile, $la)
            Say (T 'bank_added') 'Green'
        } else { Say (T 'bank_mismatch') 'Yellow' }
    }
}

if ($bad.Count) { Stop-With (T 'copy_failed' @($bad -join "`n  ")) }

# ---- the last look: is everything still there? (an antivirus takes a file away a moment after it's copied) ----
if (-not $env:VL_NO_PAUSE) { Start-Sleep -Seconds 2 }
$lost = @($placed | Sort-Object -Unique | Where-Object { -not (Test-Path -LiteralPath $_) })
if ($lost.Count) { Add-Todo 'todo_av_lost' @(($lost | ForEach-Object { Split-Path $_ -Leaf }) -join ', ') }
$launcher = Join-Path $Runner 'launcher-config.json'
$note = if ($Into -eq 'mods' -and $hookInMods -and (Test-Path -LiteralPath $launcher)) { T 'note_vodka_native_mods' } else { '' }

# install-report.txt: what a bug report needs, with no names of folders above the game's own
$modsOut = if ($Into -eq 'mods') { 'mods\' } else { 'plugins\' }
$report = @("Vice Living install report, $(Get-Date -Format 'yyyy-MM-dd HH:mm')",
    "game folder: $(if ((Split-Path $Runner -Leaf) -eq 'bin') { (Split-Path (Split-Path $Runner -Parent) -Leaf) + '\bin' } else { Split-Path $Runner -Leaf }); installed into: $modsOut",
    "ViceLiving.asi: $((Get-Sha (Join-Path $here 'mods\ViceLiving.asi')).Substring(0, 16))",
    "ViceHook in mods: $hookInMods; VISE's own ViceHook: $viseBridge; VISE: $(if ($vise) { if ($viseVersion) { $viseVersion } else { 'yes' } } else { 'no' }); WebView2: $(if ($webview) { $webview } elseif ($vise) { 'missing' } else { 'not checked' })",
    "Vice Living: $version; runner: $runnerIs; notes: $(if ($notes.Count) { $notes.Count } else { 'none' })",
    "Windows: $([Environment]::OSVersion.Version)",
    "mods: $((Get-ChildItem -LiteralPath (Join-Path $top 'mods') -File -EA SilentlyContinue | Where-Object Extension -in '.asi', '.dll' | ForEach-Object Name) -join ', ')",
    "plugins: $((Get-ChildItem -LiteralPath (Join-Path $Runner 'plugins') -File -EA SilentlyContinue | Where-Object Extension -in '.asi', '.dll' | ForEach-Object Name) -join ', ')",
    "scripts: $((Get-ChildItem -LiteralPath (Join-Path $Runner 'scripts') -File -EA SilentlyContinue | Where-Object Extension -in '.luau', '.lua' | ForEach-Object Name) -join ', ')",
    "to do: $(if ($todo.Count) { ($todo | ForEach-Object { $_.En }) -join ' | ' } else { 'nothing' })")
$reportFile = Join-Path $mods 'ViceLiving\install-report.txt'
[IO.File]::WriteAllLines($reportFile, [string[]]$report)

if ($todo.Count) {
    Say ''
    Say (T 'wont_work_yet') 'Red'
    $k = 0
    foreach ($t in $todo) { $k++; Say "  $k. $($t.Text)" 'Yellow' }
    Say (T 'still_stuck' @($reportFile))
    Wait-Close
    exit 2
}
Say (T 'done_ok') 'Green'
if ($note) { Say $note 'Green' }
foreach ($t in $notes) { Say (T 'good_to_know' @($t.Text)) 'Yellow' }
Say (T 'wrong_in_game' @($reportFile))
Say (T 'like_it') 'Cyan'
Wait-Close
