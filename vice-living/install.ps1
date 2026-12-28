# Vice Living 安装脚本：将模组安装到游戏目录（VODKA、Larp、LarpCity 等）：把 ViceLiving.asi 及其数据文件夹放入
# ViceHook 加载目录，并将 plugins\ViceLivingLink.asi 与 scripts\vice_living_phone.luau 安装以启用手机应用。
#   powershell -ExecutionPolicy Bypass -File install.ps1 -Runner "C:\Games\vodka-win64"
# 或直接将游戏目录（包含 vodka.exe 或 larp.exe 的文件夹）拖放到 Install.cmd 上。不会覆盖你的任何个人存档：
# 你的房产、车辆、家具、车库与服装保存在发布包不包含的独立文件中（homes.ini、garage.txt、garages.ini、wardrobe.ini 等）。
# 自 v1.16 起手机应用由 Vice Living 独立运行（不再依赖 phone-kit），本脚本也会清理旧版在 phone-kit 中留下的改动。
#   -Uninstall 卸载模组并保留全部个人存档（Uninstall.cmd）。-NoUpdateCheck 跳过向 GitHub 检查新版本。
param([string]$Runner, [switch]$NoApps, [switch]$NoBankLink, [ValidateSet('', 'mods', 'plugins')][string]$Into = '',
      [switch]$Uninstall, [switch]$NoUpdateCheck, [string]$Backups = '', [switch]$Restore)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$version = 'dev'   # the release's own number is written here when it's packed
$asks = -not $env:VL_NO_PAUSE   # someone is there to answer
$repo = 'https://github.com/pictoe/vice-living'

function Say($t, $c = 'Gray') { Write-Host $t -ForegroundColor $c }
function Wait-Close { if ($Host.Name -eq 'ConsoleHost' -and -not $env:VL_NO_PAUSE) { Read-Host '按回车键关闭窗口' | Out-Null } }
function Stop-With($t) { Say $t 'Red'; Wait-Close; exit 1 }

# Install.cmd opened inside the zip: Windows takes out that one file, and there is nothing beside it to install.
if (-not (Test-Path -LiteralPath (Join-Path $here 'mods\ViceLiving.asi')) -or -not (Test-Path -LiteralPath (Join-Path $here 'mods\ViceLiving\homes.txt'))) {
    Stop-With ("安装脚本旁边缺少 Vice Living 模组文件。请右键点击 ViceLiving 压缩包，选择「全部解压缩」，然后从解压后的文件夹运行 Install.cmd。`n" +
               "如果已经完整解压，请检查杀毒软件是否误删了 ViceLiving.asi：在隔离/保护历史记录中允许并恢复该文件。")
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
        Say "发现新版本 Vice Living $($new.tag_name)，当前安装包为 $version。" 'Cyan'
        if ((Read-Host "输入 Y 下载并安装 $($new.tag_name)，或直接按回车继续安装 $version") -match '^\s*y') {
            $zip = $new.assets | Where-Object name -eq 'ViceLiving.zip' | Select-Object -First 1
            $sums = $new.assets | Where-Object name -eq 'SHA256SUMS.txt' | Select-Object -First 1
            if (-not $zip -or -not $sums) { Stop-With "该版本缺少用于校验下载完整性的校验清单，请自行前往 $repo/releases 下载。" }
            $dir = Join-Path $env:TEMP ('ViceLiving-' + $new.tag_name + '-' + (Get-Date -Format 'yyyyMMddHHmmss'))
            New-Item -ItemType Directory $dir | Out-Null
            Say '正在下载（约 200 MB）...'
            try {
                $ProgressPreference = 'SilentlyContinue'   # its progress bar makes Windows PowerShell download ten times slower
                Invoke-WebRequest $zip.browser_download_url -OutFile (Join-Path $dir 'ViceLiving.zip') -UseBasicParsing
                Invoke-WebRequest $sums.browser_download_url -OutFile (Join-Path $dir 'SHA256SUMS.txt') -UseBasicParsing
            } catch { $why = $_.Exception.Message; Remove-Item -LiteralPath $dir -Recurse -Force -EA SilentlyContinue; Stop-With "下载失败（$why）。请前往 $repo/releases 手动下载，或重新运行安装程序并直接按回车继续安装 $version。" }
            $want = Get-Content (Join-Path $dir 'SHA256SUMS.txt') | Where-Object { $_ -match '^([0-9a-fA-F]{64})\s+\*?ViceLiving\.zip\s*$' } | ForEach-Object { $Matches[1].ToLower() } | Select-Object -First 1
            if (-not $want -or (Get-Sha (Join-Path $dir 'ViceLiving.zip')) -ne $want) { Remove-Item -LiteralPath $dir -Recurse -Force -EA SilentlyContinue; Stop-With "下载文件的校验和不匹配，已中止安装。请稍后重试或前往 $repo/releases 手动下载。" }
            Add-Type -AssemblyName System.IO.Compression.FileSystem
            [IO.Compression.ZipFile]::ExtractToDirectory((Join-Path $dir 'ViceLiving.zip'), (Join-Path $dir 'ViceLiving'))
            Say "下载并校验完成，正在安装 $($new.tag_name)。" 'Green'
            $pass = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-STA', '-File', (Join-Path $dir 'ViceLiving\install.ps1'), '-NoUpdateCheck')
            if ($Runner) { $pass += '-Runner', $Runner.TrimEnd('\') }
            & powershell.exe @pass
            $code = $LASTEXITCODE
            Remove-Item -LiteralPath $dir -Recurse -Force -EA SilentlyContinue   # 400 MB nobody needs any more
            exit $code
        }
    }
}

# ---- the game folder: the one with the game program in it (or VISE, or a mods folder with ViceHook) ----
$programs = 'vodka.exe', 'larp.exe', 'tequila.exe', 'clancy.exe', 'yotikz.exe', 'victory-suspect.exe', 'darner.exe', 'victory-amd.exe'
function Test-Runner($d) {
    if (-not $d -or -not (Test-Path -LiteralPath $d -PathType Container) -or $d.TrimEnd('\') -eq $here.TrimEnd('\')) { return $false }
    foreach ($f in $programs + 'vise_core.dll') { if (Test-Path -LiteralPath (Join-Path $d $f)) { return $true } }
    return [bool](Get-ChildItem -LiteralPath (Join-Path $d 'mods') -Filter 'ViceHook*.dll' -EA SilentlyContinue)
}
if (-not $Runner) {  # the zip was extracted into the game folder, or next to it
    $Runner = @((Split-Path $here -Parent), (Split-Path (Split-Path $here -Parent) -Parent)) | Where-Object { $_ -and (Test-Runner $_) } | Select-Object -First 1
    if ($Runner) { Say "已自动定位游戏目录：$Runner" 'Cyan' }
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
    Say '正在搜索游戏目录...'
    $list = Find-Runners
    if ($list.Count) {
        for ($k = 0; $k -lt [Math]::Min(9, $list.Count); $k++) { Say "  $($k + 1). $($list[$k])" 'Cyan' }
        $say = if ($list.Count -eq 1) { '按回车键使用该目录，或输入 N 手动选择其他文件夹' } else { '输入要安装的游戏目录编号（直接回车选 1），或输入 N 手动选择其他文件夹' }
        $a = (Read-Host $say).Trim()
        if ($a -eq '') { $Runner = $list[0] } elseif ($a -match '^[1-9]$' -and [int]$a -le $list.Count) { $Runner = $list[[int]$a - 1] }
    }
}
if (-not $Runner -and $asks) {
    try {
        Add-Type -AssemblyName System.Windows.Forms
        $pick = New-Object System.Windows.Forms.FolderBrowserDialog
        $pick.Description = 'Vice Living：请选择包含游戏启动程序（vodka.exe、larp.exe、tequila.exe 等）的游戏目录'
        $pick.ShowNewFolderButton = $false
        Say '请在弹出的文件夹选择窗口中选取游戏目录（窗口可能位于本窗口后方）。' 'Cyan'
        $owner = New-Object System.Windows.Forms.Form -Property @{ TopMost = $true }
        if ($pick.ShowDialog($owner) -eq 'OK') { $Runner = $pick.SelectedPath }
    } catch { }
}
if (-not $Runner) { $Runner = Read-Host '请输入游戏目录路径（包含 vodka.exe、larp.exe 或 tequila.exe 的文件夹，例如 C:\Games\vodka-win64）' }
$Runner = $Runner.Trim('"', ' ').TrimEnd('\')
if ($Runner -match '^[A-Za-z]:$') { $Runner += '\' }   # a whole drive was dropped
if (Test-Path -LiteralPath $Runner -PathType Leaf) { $Runner = Split-Path $Runner -Parent }                # vodka.exe itself was dropped
if ((Split-Path $Runner -Leaf) -in @('mods', 'plugins', 'scripts')) { $Runner = Split-Path $Runner -Parent }   # one of its folders was dropped
if (-not (Test-Path -LiteralPath $Runner)) { Stop-With "找不到文件夹：$Runner。" }
# Coroq and VIctory-Bogdy for NVIDIA cards load VISE from a folder of VISE's own (their Mods tab, VISE's README): nothing in the program's folder would run us
$hookRunner = if (Test-Path -LiteralPath (Join-Path $Runner 'Coroq.exe')) { 'Coroq' } elseif ((Test-Path -LiteralPath (Join-Path $Runner 'Bogdy.exe')) -or (Test-Path -LiteralPath (Join-Path $Runner 'bogdy-engine.exe'))) { 'VIctory-Bogdy' } else { '' }
if ($hookRunner -and -not (Test-Path -LiteralPath (Join-Path $Runner 'vise_core.dll'))) { Stop-With "$hookRunner 从独立的 VISE 目录加载模组（包含 vise_kelvaroq_hook.dll 和 vise_core.dll 的 VISE Kelvaroq 包目录，需在 $hookRunner 的 Mods 选项卡中添加）。请将该目录拖放到 Install.cmd 上。" }
if (-not (Test-Runner $Runner)) {  # one folder too high: the only folder in it that looks like the game
    $in = @(Get-ChildItem -LiteralPath $Runner -Directory -EA SilentlyContinue | Where-Object { Test-Runner $_.FullName })
    if ($in.Count -eq 1) { $Runner = $in[0].FullName; Say "已在下一级目录中找到游戏目录：$Runner" 'Cyan' }
    elseif ($in.Count -gt 1) { Stop-With ("$Runner 中存在多个游戏目录，请将正确的目录拖放到 Install.cmd 上：`n  " + (($in | ForEach-Object { $_.FullName }) -join "`n  ")) }
}
# larp-more-better and larp keep the game program and VISE in bin\, with mods\ beside bin\ (issue #21): bin\ is the game folder
# there, and $top the folder that has mods\.
function Test-Hook($d) { [bool](Get-ChildItem -LiteralPath (Join-Path $d 'mods') -Filter 'ViceHook*.dll' -EA SilentlyContinue) }
function Test-Program($d) { [bool]($programs + 'vise_core.dll' | Where-Object { Test-Path -LiteralPath (Join-Path $d $_) }) }
if (-not (Test-Program $Runner) -and (Test-Program (Join-Path $Runner 'bin'))) { $Runner = Join-Path $Runner.TrimEnd('\') 'bin' }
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
    else { Stop-With "$Runner 不像是有效的游戏目录：未找到游戏启动程序（vodka.exe、larp.exe、tequila.exe 等）、VISE 或 mods 文件夹。请将包含这些文件的目录拖放到 Install.cmd 上。" }
}
if ($Into -eq 'plugins' -and $viseBridge) {
    Say $(if ($hookInMods) { "VISE 位于 bin\ 目录中，将把 Vice Living 安装到其旁的 bin\plugins\ 中。" } else { "mods\ 中未检测到 ViceHook.dll，将安装到 plugins\ 以通过 VISE 内置的 ViceHook 桥接加载。" }) 'Yellow'
    Say "  所有功能均可正常运行。" 'Yellow'
}
if ($Into -eq 'plugins' -and -not $viseBridge) { Stop-With "$Runner 中未找到 VISE（vise_core.dll 及其 ViceHook.dll），因此无法从 plugins\ 加载 Vice Living。" }
# What would keep it from running, said again at the end: these used to be a line that scrolled by above a green "Done".
$todo = @()
if ($Into -eq 'mods' -and -not $hookInMods) {
    if ($viseBridge) { $todo += "当前没有加载器会读取 mods\：该目录中没有 ViceHook.dll，且 VISE 自带桥接只加载 plugins\。请不要附加 -Into mods 参数重新运行安装程序。" }
    else { $todo += "当前目录缺少模组加载器，游戏将无法加载 Vice Living。请安装 VISE 0.8 或更高版本（自带 ViceHook），或将 ViceHook.dll 放入 mods\ 后重新运行安装程序。" }
}
# ---- which runner and VISE this is, and whether we have played with them ----
# Tested by us with the whole in-game test: add a version here when it has passed.
$testedVodka = @{ '185f9c0a669d08fd' = '0.7.7'; 'f48d913f99a127c7' = '0.8.1' }   # vodka.exe carries no version, so its fingerprint
$testedLmb = '0.8.1', '0.9.1'   # larp-more-better: homes, phone apps, money and menus tried in the game, not the whole test
# The runners that came after VODKA (its last version is from 24 Dec 2026): played with by us, fingerprint = version.
$runnerNames = @{ 'tequila.exe' = 'Tequila'; 'clancy.exe' = 'Clancy'; 'yotikz.exe' = 'Yotikz'; 'victory-suspect.exe' = 'Suspect'; 'darner.exe' = 'Darner'; 'victory-amd.exe' = 'VIctory-Bogdy' }
$testedOther = @{ '14bb0a596745887d' = '0.7.1' }
$testedList = 'Tequila 0.7.1'
$testedVise = '0.6.0', '0.8.0', '0.9.5', '0.9.8', '0.9.9', '0.9.10', '1.0.1', '1.1.0'
$notes = @(); $runnerIs = ''; $viseIs = ''
$exe = $programs | ForEach-Object { Join-Path $Runner $_ } | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
if ($exe) {
    $build = [string](Get-Content -LiteralPath (Join-Path $Runner 'BUILD.txt') -TotalCount 1 -EA SilentlyContinue)   # "LarpMoreBetter 0.8.1 for Windows x64"
    $lmb = if ($build -match '^LarpMoreBetter ([0-9.]+)') { $Matches[1] } else { '' }
    $launch = [string](Get-Item -LiteralPath (Join-Path $Runner 'vodka-launcher.exe') -EA SilentlyContinue).VersionInfo.ProductVersion
    $core = $testedVodka[(Get-Sha $exe).Substring(0, 16)]
    $other = $runnerNames[(Split-Path $exe -Leaf)]   # one of the newer runners: its name, and its version when we know this build
    $otherVer = if ($other) { $testedOther[(Get-Sha $exe).Substring(0, 16)] } else { '' }
    $runnerIs = if ($lmb) { "larp-more-better $lmb" } elseif ($other) { ("$other " + $(if ($otherVer) { $otherVer } else { '（版本未知）' })) } else { (Split-Path $exe -Leaf).Replace('.exe', '') + ' ' + $(if ($core) { $core } elseif ($launch) { "$launch（启动器版本）" } else { '（版本未知）' }) }
    if ($core -and $launch -and $launch -ne $core) { $notes += "该目录混用了两个 VODKA 版本：vodka.exe 为 $core，启动器为 $launch，这常导致游戏崩溃。建议将单一版本解压到新的空目录，或让启动器自行更新。" }
    elseif (-not $core -and -not $otherVer -and $lmb -notin @($testedLmb)) { $notes += "尚未在该启动器版本上进行完整实测（$runnerIs），但通常可以正常运行。若遇到问题请提交安装报告。已实测版本：VODKA $(($testedVodka.Values | Sort-Object) -join ', ')、larp-more-better $(@($testedLmb) -join ', ')$(-join ($testedList | ForEach-Object { "、$_" }))。" }
}
# larp-more-better 0.9 (26 Dec 2026) is built differently: larp.exe stands in the main folder with larp_runtime.dll beside it, and only a VISE
# beside them is loaded, not one in bin\ (their issue 1051). VISE 1.0.1 can't put apps on the phone there (VISE's issue 535); with 1.1.0 we played on 0.9.1.
$lmb09 = Test-Path -LiteralPath (Join-Path $Runner 'larp_runtime.dll')
if ($lmb09) {
    $lmbIs = try { [string](Get-Content -LiteralPath (Join-Path $Runner 'release-manifest.json') -Raw -EA Stop | ConvertFrom-Json).version } catch { '' }
    $runnerIs = "larp-more-better $(if ($lmbIs) { $lmbIs } else { '0.9 或更高版本' })"
    $notes = @($notes | Where-Object { $_ -notlike '尚未在该启动器版本上进行完整实测*' })
    if (-not $viseBridge -and (Test-Path -LiteralPath (Join-Path $Runner 'bin\vise_core.dll'))) {
        $todo = @($todo | Where-Object { $_ -notlike '当前目录缺少模组加载器*' })
        $todo += "VISE 位于 bin\ 中，但 $runnerIs 只从 larp.exe 所在目录加载 VISE。请前往 VISE 页面下载后，将当前目录拖放到其 Install-VISE.cmd，再重新运行本安装程序。"
    }
    $vNow = try { [version](([string](Get-Content -LiteralPath (Join-Path $Runner 'vise-bundle.json') -Raw -EA Stop | ConvertFrom-Json).version) -replace '[^0-9.].*$', '') } catch { $null }
    if (-not $vNow -or $vNow -lt [version]'1.1.0') { $notes += "在 larp-more-better 0.9 上，VISE 1.0.1 及更早版本无法显示任何模组的手机应用，请升级至 VISE 1.1.0 或更高版本。" }
}
$cfgFile = @((Join-Path $Runner 'launcher-config.json'), $(if ($env:APPDATA) { Join-Path $env:APPDATA 'app.skuza.vodka\launcher-config.json' })) | Where-Object { $_ -and (Test-Path -LiteralPath $_) } | Select-Object -First 1
if ($cfgFile -and (Test-Path -LiteralPath (Join-Path $Runner 'vodka-launcher.exe'))) {
    try { $starts = Split-Path ([string](Get-Content -LiteralPath $cfgFile -Raw | ConvertFrom-Json).paths.larpExe) } catch { $starts = '' }
    if ($starts -and $starts.TrimEnd('\') -ne $Runner.TrimEnd('\') -and (Test-Path -LiteralPath $starts)) { $notes += "VODKA 启动器当前配置的游戏目录是另一个位置：$starts。Vice Living 仅在其安装目录中生效，请针对该目录运行 Install.cmd，或在启动器中修改路径（Settings > Launcher > Folders）。" }
}
try { $viseIs = [string](Get-Content -LiteralPath (Join-Path $Runner 'vise-bundle.json') -Raw -EA Stop | ConvertFrom-Json).version } catch { $viseIs = '' }
if ($viseIs -like '0.9.0*') { $notes += "建议跳过 VISE 0.9.0（已知与部分模组存在兼容问题），请升级至 0.9.1 或更高版本。" }
elseif ($viseIs -and $viseIs -notin $testedVise) { $notes += "尚未在 VISE $viseIs 上进行完整实测，但通常可以正常运行。已实测版本：$($testedVise -join ', ')。" }
if ($hookInMods -and $viseBridge -and $viseIs -match '^0\.9\.[0-8]') { $notes += "mods\ 中存在 ViceHook.dll，而 VISE $viseIs 也自带了 ViceHook，两者并存可能导致游戏启动崩溃；如遇崩溃请移除 mods\ 中的 ViceHook.dll 并重新运行安装程序。" }

# VISE's own menu leaves F4 to Kerosene only when Kerosene.asi is beside it in plugins\ (seen 25 Dec 2026, VISE 0.9.10): else F4
# opens both, one on top of the other, and every key goes to both. Nothing of ours, but adding VISE for Vice Living is how it starts.
if ((Test-Path -LiteralPath (Join-Path $Runner 'plugins\vise-menu.asi')) -and (Test-Path -LiteralPath (Join-Path $top 'mods\Kerosene.asi')) -and -not (Test-Path -LiteralPath (Join-Path $Runner 'plugins\Kerosene.asi'))) {
    $notes += "此处按 F4 会同时打开 Kerosene 与 VISE 两个重叠的菜单。如需为 VISE 更改快捷键：按 Insert 单独打开 VISE 菜单，然后前往 Settings > Toggle Key > F9。"
}

# The game, its launcher or our phone still running from this folder keeps the files in use
$busy = @(Get-Process -EA SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($Runner.TrimEnd('\') + '\', [StringComparison]::OrdinalIgnoreCase) -and $_.ProcessName -notmatch 'launcher' })
$phoneLeft = @($busy | Where-Object { $_.ProcessName -eq 'ViceLivingPhone' })
if ($busy.Count -and $busy.Count -eq $phoneLeft.Count) { $phoneLeft | Stop-Process -Force -EA SilentlyContinue; Start-Sleep -Milliseconds 500; $busy = @() }   # our own phone, left over
if ($busy.Count) { Stop-With ("请先关闭游戏再重新运行安装程序（以下进程仍在运行：" + (($busy.ProcessName | Sort-Object -Unique) -join ', ') + '）。') }

# ---- what's yours: homes, cars, businesses, furniture, outfits, pets, savings, your own prices and clothes packs ----
# Everything in the ViceLiving folder that the release doesn't bring. It's copied to Documents\Vice Living\backup before every
# install and uninstall (the mod does the same once a day when you play), and a new game folder can get it back from there.
$data = Join-Path $here 'mods\ViceLiving'
if (-not $Backups) { $Backups = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Vice Living\backup' }
function Get-Own($folder) {
    $own = @()
    foreach ($f in Get-ChildItem -LiteralPath $folder -File -EA SilentlyContinue) {
        if ($f.Extension -notin '.ini', '.txt' -or $f.Name -in 'install-report.txt', 'setscan.txt', 'command.txt', 'no-backup.txt') { continue }
        if ($f.Name -eq 'models-own.txt' -or -not (Test-Path -LiteralPath (Join-Path $data $f.Name))) { $own += $f.Name }
    }
    foreach ($f in Get-ChildItem -LiteralPath (Join-Path $folder 'designs') -Filter '*.txt' -File -EA SilentlyContinue) { $own += "designs\$($f.Name)" }   # home designs (1.23)
    foreach ($d in Get-ChildItem -LiteralPath (Join-Path $folder 'clothes') -Directory -EA SilentlyContinue) {
        if (Test-Path -LiteralPath (Join-Path $data "clothes\$($d.Name)")) { continue }
        $own += Get-ChildItem -LiteralPath $d.FullName -Recurse -File | ForEach-Object { $_.FullName.Substring($folder.TrimEnd('\').Length + 1) }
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
    $to = Join-Path (Join-Path $Backups (Get-BackupName)) (Get-Date -Format 'yyyy-MM-dd HHmmss')
    try {
        foreach ($f in $own) {
            $t = Join-Path $to $f
            New-Item -ItemType Directory -Force (Split-Path $t) | Out-Null
            Copy-Item -LiteralPath (Join-Path $folder $f) -Destination $t
            if ((Get-Sha (Join-Path $folder $f)) -ne (Get-Sha $t)) { throw "$f" }
        }
    } catch { Say "  未能将你的房产、车辆与服装备份到 $to（$($_.Exception.Message)）" 'Yellow'; return '' }
    $to
}

if ($Uninstall) {
    $where = @((Join-Path $top 'mods'), (Join-Path $Runner 'plugins') | Where-Object { (Test-Path -LiteralPath (Join-Path $_ 'ViceLiving')) -or (Test-Path -LiteralPath (Join-Path $_ 'ViceLiving.asi')) })
    if (-not $where.Count) { Stop-With "$Runner 中未安装 Vice Living。" }
    if ($asks -and (Read-Host "确认从 $Runner 卸载 Vice Living？（你的房产、车辆与服装存档将被保留）输入 Y 继续") -notmatch '^\s*y') { Say '未做任何更改。'; Wait-Close; exit 0 }
    foreach ($m in $where) {
        $folder = Join-Path $m 'ViceLiving'
        $own = Get-Own $folder
        $saved = Backup-Own $folder
        if ((@($own) | Where-Object { $_ -ne 'models-own.txt' }) -and -not $saved) { Stop-With "未能将你的房产、车辆与服装备份到 $Backups，已取消卸载。" }
        foreach ($f in 'ViceLiving.asi', 'ViceLiving.asi.off') { $x = Join-Path $m $f; if (Test-Path -LiteralPath $x) { Remove-Item -LiteralPath $x -Force } }
        $keep = @{}; foreach ($f in $own) { $keep[$f] = 1 }
        if (Test-Path -LiteralPath $folder) {
            foreach ($f in Get-ChildItem -LiteralPath $folder -Recurse -File) { if (-not $keep[$f.FullName.Substring($folder.Length + 1)]) { Remove-Item -LiteralPath $f.FullName -Force } }
            Get-ChildItem -LiteralPath $folder -Recurse -Directory | Sort-Object { $_.FullName.Length } -Descending | Where-Object { -not (Get-ChildItem -LiteralPath $_.FullName -Force) } | ForEach-Object { Remove-Item -LiteralPath $_.FullName -Force }
            if (-not (Get-ChildItem -LiteralPath $folder -Force)) { Remove-Item -LiteralPath $folder -Force }
        }
        if ($saved) { Say "  你的个人存档已保留在 $folder" 'Green'; Say "  并已额外备份一份至 $saved" 'Green' }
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
            Say '  已从 Leonida Account 中移除银行联动代码'
        }
    }
    Say 'Vice Living 已卸载完成。今后随时重新安装，你的全部资产存档都会自动恢复。' 'Green'
    if ($where | Where-Object { Test-Path -LiteralPath (Join-Path $_ 'CharacterCreator.asi') }) {
        Say '  Character Creator 仍保留在目录中。在删除它之前，请先按 End 打开其菜单并选择「Before You Take The Mod Out（卸载前准备）」' 'Yellow'
        Say '  然后保存游戏。它套用的捏脸仅在模组存在时生效，直接删除会导致读档后失去面部模型。' 'Yellow'
    }
    Wait-Close; exit 0
}
$saved = ''
foreach ($m in (Join-Path $top 'mods'), (Join-Path $Runner 'plugins')) { $b = Backup-Own (Join-Path $m 'ViceLiving'); if ($b) { $saved = $b } }
if ($saved) { Say "  已将你的房产、车辆与服装存档备份至 $saved" }

# ---- the mod and its data ----
$copied = 0; $bad = @(); $placed = New-Object System.Collections.Generic.List[string]
function Copy-Checked($src, $dst) {
    New-Item -ItemType Directory -Force (Split-Path $dst -Parent) | Out-Null
    Copy-Item -LiteralPath $src -Destination $dst -Force
    if ((Get-Sha $src) -ne (Get-Sha $dst)) { $script:bad += $dst } else { $script:copied++ }
    $script:placed.Add($dst)
}
Say "正在将 Vice Living 安装到 $mods" 'Cyan'
Copy-Checked (Join-Path $here 'mods\ViceLiving.asi') (Join-Path $mods 'ViceLiving.asi')
$dataTo = Join-Path $mods 'ViceLiving'
$all = @(Get-ChildItem -LiteralPath $data -Recurse -File)
$photos = @($all | Where-Object { $_.Extension -in '.jpg', '.png' })
foreach ($f in $all) {
    if ($f.Name -eq 'models-own.txt' -and (Test-Path -LiteralPath (Join-Path $dataTo 'models-own.txt'))) { continue }   # yours to fill in
    if ($f.Extension -notin '.jpg', '.png') { Copy-Checked $f.FullName (Join-Path $dataTo $f.FullName.Substring($data.Length + 1)) }
}
# The phone's thousands of photos go over in one go and their sizes are compared (a checksum each took three minutes)
Say "  正在复制 $($photos.Count) 张手机应用图片，请稍候..."
try { & robocopy.exe $data $dataTo *.jpg *.png /S /MT:16 /R:2 /W:1 /NFL /NDL /NJH /NJS /NP | Out-Null } catch { }
$there = @{}
foreach ($f in Get-ChildItem -LiteralPath $dataTo -Recurse -File) { $there[$f.FullName.Substring($dataTo.Length + 1)] = $f.Length }
foreach ($f in $photos) {
    $rel = $f.FullName.Substring($data.Length + 1)
    if ($there[$rel] -eq $f.Length) { $copied++; $placed.Add((Join-Path $dataTo $rel)) } else { Copy-Checked $f.FullName (Join-Path $dataTo $rel) }
}
$global:LASTEXITCODE = 0   # robocopy's own numbers aren't errors
Say "  已复制并校验 $copied 个文件"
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
    Say "  已停用 $other 中的旧副本（重命名为 ViceLiving.asi.off），并迁移了 $kept 个个人存档文件" 'Yellow'
}

if (-not (@(Get-Own $dataTo) | Where-Object { $_ -ne 'models-own.txt' })) {  # nothing of yours here: another game folder's copy?
    $last = Get-ChildItem -LiteralPath $Backups -Directory -EA SilentlyContinue | ForEach-Object { Get-ChildItem -LiteralPath $_.FullName -Directory -EA SilentlyContinue } |
        Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'homes.ini') } | Sort-Object { (Get-Item -LiteralPath (Join-Path $_.FullName 'homes.ini')).LastWriteTime } | Select-Object -Last 1
    if ($last -and ($asks -or $Restore)) {
        $day = (Get-Item -LiteralPath (Join-Path $last.FullName 'homes.ini')).LastWriteTime.ToString('yyyy-MM-dd')
        $from = $last.Parent.Name -replace '-[0-9a-f]{4}$', ''
        Say "当前游戏目录尚无房产或车辆存档，但检测到一份 $day 的备份（来自目录 $from）。" 'Cyan'
        Say '如果继续使用当时的剧情存档，可将其一并恢复过来。'
        if ($Restore -or (Read-Host '输入 Y 恢复该备份，或直接按回车从零开始') -match '^\s*y') {
            foreach ($f in Get-ChildItem -LiteralPath $last.FullName -Recurse -File) { Copy-Checked $f.FullName (Join-Path $dataTo $f.FullName.Substring($last.FullName.Length + 1)) }
            Say '  已恢复你的房产、车辆与服装存档' 'Green'
        }
    }
}

# ---- the phone apps (v1.16: Vice Living's own phone, on VISE) ----
# The pages, photos and the phone host (ViceLivingPhone.exe) came with the ViceLiving folder above. VISE runs the rest:
# plugins\ViceLivingLink.asi starts the host, scripts\vice_living_phone.luau puts the apps on the phone.
$vise = Test-Path -LiteralPath (Join-Path $Runner 'vise_core.dll')
if ($NoApps) { Say '已跳过手机应用安装（-NoApps）。' 'Yellow' }
elseif (-not $vise) {
    $todo += "在$(if ($top -ne $Runner) { ' bin\ ' } else { '当前目录' })未找到 VISE（vise_core.dll），手机应用无法显示（所有购买均在手机应用中完成）。请安装 VISE 0.6 或更高版本后重新运行本安装程序。"
} else {
    Copy-Checked (Join-Path $here 'plugins\ViceLivingLink.asi') (Join-Path $Runner 'plugins\ViceLivingLink.asi')
    Copy-Checked (Join-Path $here 'scripts\vl_map_homes.png') (Join-Path $Runner 'scripts\vl_map_homes.png')
    Copy-Checked (Join-Path $here 'scripts\vice_living_phone.luau') (Join-Path $Runner 'scripts\vice_living_phone.luau')
    $n = (Get-ChildItem -LiteralPath (Join-Path $mods 'ViceLiving\phone') -Recurse -File -Include *.jpg -EA SilentlyContinue).Count
    Say "  手机应用：房产、车辆、家具、商业、室内布置、精品店、宠物、生涯、地下世界（共 $n 张图片）" 'Green'
    # What the apps need: VISE 0.6, its script plugin, and Microsoft's WebView2 (part of Windows 11; some Windows 10 PCs lack it)
    try { $viseVersion = [string](Get-Content -LiteralPath (Join-Path $Runner 'vise-bundle.json') -Raw -EA Stop | ConvertFrom-Json).version } catch { $viseVersion = '' }
    $v = $null
    if ([version]::TryParse(($viseVersion -replace '[^0-9.].*$', ''), [ref]$v) -and $v -lt [version]'0.6') { $todo += "当前 VISE 版本为 $viseVersion，手机应用需要 0.6 或更高版本。请更新 VISE 后重新运行本安装程序。" }
    if (-not (Test-Path -LiteralPath (Join-Path $Runner 'plugins\vise-luau.asi'))) { $todo += "缺少 VISE 脚本插件（plugins\vise-luau.asi），手机应用无法显示。请重新安装完整的 VISE plugins 文件夹。" }
    if (-not (Test-Path -LiteralPath (Join-Path $Runner 'scripts\lib\ui_kit_draw.luau'))) { $todo += "缺少 VISE 脚本库（scripts\lib），手机应用无法显示。请将 VISE 压缩包中的整个 scripts 文件夹复制到游戏目录，再重新运行本安装程序。" }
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
    if ($luau -gt 64) { $todo += "scripts 文件夹中共有 $luau 个脚本，已超过 VISE 的最大上限 64（超出后所有脚本都不会运行）。请移除部分脚本后重新运行本安装程序。" }
    elseif ($luau -gt $most) {
        if ($ini) { Copy-Item -LiteralPath $iniFile -Destination "$iniFile.before-vice-living" -Force }
        $ini = if ($row.Success) { $ini.Remove($row.Groups[1].Index, $row.Groups[1].Length).Insert($row.Groups[1].Index, '64') }
               elseif ($ini -match '(?m)^[ \t]*\[luau\]') { [regex]::Replace($ini, '(?m)^[ \t]*\[luau\][^\r\n]*', { param($m) $m.Value + "`r`nmax_scripts = 64" }) }
               else { $(if ($ini) { $ini.TrimEnd() + "`r`n`r`n" } else { '' }) + "[luau]`r`nmax_scripts = 64`r`n" }
        [IO.File]::WriteAllText($iniFile, $ini)
        Say "  已在 vise.ini 中将 VISE 脚本数量上限从 $most 提高至 64（当前有 $luau 个脚本，超出上限会导致全部失效）" 'Green'
    }
    if (-not $webview) { $todo += "本机未安装 Microsoft WebView2 运行时，手机应用依赖它进行渲染。请前往 https://developer.microsoft.com/microsoft-edge/webview2/ 下载并运行 Evergreen Bootstrapper。" }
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
    if ($gone -or $back) { Say "  已从 phone-kit 清理旧版 Vice Living 应用（$gone 个目录）并还原 $back 个 phone-kit 文件" 'Green' }
}

# ---- the Leonida Account link (v1.13): pay from that bank mod's account, and income BuckMe can't hold goes into it ----
# ViceLivingLink.asi is a small VISE plugin (VISE 0.5.0+) carrying Vice Living's messages over VISE's event bus. The bank's
# side is a block added to Leonida Account's script (MIT, wnonymoux-rgb/leonida-account), its old file kept as
# leonida_account.luau.before-vice-living. -NoBankLink leaves both out.
if (-not $NoBankLink -and (Test-Path -LiteralPath (Join-Path $Runner 'vise_core.dll'))) {
    Copy-Checked (Join-Path $here 'plugins\ViceLivingLink.asi') (Join-Path $Runner 'plugins\ViceLivingLink.asi')
    $laFile = Join-Path $Runner 'scripts\leonida_account.luau'
    if (-not (Test-Path -LiteralPath $laFile)) { Say '  银行联动：已安装插件；未检测到 Leonida Account（装入该模组后即可联动）' }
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
            if ($oldHash -eq (Get-BlockHash $block)) { Say '  银行联动：Leonida Account 中已存在联动代码' }
            elseif ($shipped -contains $oldHash) { $la = $la.Remove($old.Index, $old.Length).Insert($old.Index, $block); [IO.File]::WriteAllText($laFile, $la); Say '  银行联动：已更新 Leonida Account 联动代码' 'Green' }
            else { Say "  银行联动：Leonida Account 已有自定义联动代码，保持原样" }
        } elseif ($la.Contains('leonida_account.request')) {
            Say '  银行联动：Leonida Account 已内置对 Vice Living 的支持，保持原样'
        } elseif ($tickAt.Count -eq 1 -and $menuAt.Count -eq 1 -and $histAt.Count -eq 1) {
            $bak = "$laFile.before-vice-living"
            if (-not (Test-Path -LiteralPath $bak)) { Copy-Item -LiteralPath $laFile -Destination $bak }
            # from the end back (menuTick, the tick, the history), so the earlier places don't move
            $la = $la.Insert($menuAt[0].Index + $menuAt[0].Value.TrimEnd("`r").Length, $eol + '    linkTick()')
            $la = $la.Insert($tickAt[0].Index, $block)
            $la = $la.Insert($histAt[0].Index, '                elseif kind == "P" then "Vice Living -" .. a' + $eol + '                elseif kind == "I" then "Vice Living +" .. a' + $eol)
            [IO.File]::WriteAllText($laFile, $la)
            Say '  银行联动：已添加到 Leonida Account，原文件已备份在同目录' 'Green'
        } else { Say '  银行联动：当前 Leonida Account 版本不匹配，保持原样（不影响 Vice Living 正常运行）' 'Yellow' }
    }
}

if ($bad.Count) { Stop-With ("以下文件复制校验失败（磁盘已满，或游戏仍在运行？）：`n  " + ($bad -join "`n  ")) }

# ---- the last look: is everything still there? (an antivirus takes a file away a moment after it's copied) ----
if (-not $env:VL_NO_PAUSE) { Start-Sleep -Seconds 2 }
$lost = @($placed | Sort-Object -Unique | Where-Object { -not (Test-Path -LiteralPath $_) })
if ($lost.Count) { $todo += "以下文件可能被杀毒软件误删：" + (($lost | ForEach-Object { Split-Path $_ -Leaf }) -join ', ') + "。请在安全软件保护历史记录中恢复并允许（Windows 安全中心 > 保护历史记录），然后重新运行本安装程序。" }
$launcher = Join-Path $Runner 'launcher-config.json'
$note = if ($Into -eq 'mods' -and $hookInMods -and (Test-Path -LiteralPath $launcher)) { '请在 VODKA 启动器中确保已开启「Native mods」选项以加载 mods 文件夹。' } else { '' }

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
    "to do: $(if ($todo.Count) { $todo -join ' | ' } else { 'nothing' })")
$reportFile = Join-Path $mods 'ViceLiving\install-report.txt'
[IO.File]::WriteAllLines($reportFile, [string[]]$report)

if ($todo.Count) {
    Say ''
    Say "文件已复制，但 Vice Living 尚无法运行：" 'Red'
    $k = 0
    foreach ($t in $todo) { $k++; Say "  $k. $t" 'Yellow' }
    Say "仍无法解决？请附上 $reportFile 提交反馈：https://github.com/pictoe/vice-living/issues"
    Wait-Close
    exit 2
}
Say '安装完成！启动游戏后打开手机（手柄十字键上或键盘上方向键）。应用位于手机主屏幕最后一页：在最后一行继续按「下」键即可看到（旧版 VISE 请打开「下一页」图标）。' 'Green'
if ($note) { Say $note 'Green' }
foreach ($t in $notes) { Say "提示：$t" 'Yellow' }
Say "游戏内如遇问题，请附上 $reportFile 提交反馈：https://github.com/pictoe/vice-living/issues"
Say "喜欢这款模组吗？欢迎前往 https://github.com/pictoe/vice-living 点个 Star，帮助更多玩家发现它。" 'Cyan'
Wait-Close
