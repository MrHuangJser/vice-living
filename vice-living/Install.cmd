@echo off
chcp 65001 >nul
setlocal
rem 将游戏目录（包含 vodka.exe 或 larp.exe 的文件夹）拖放到此文件上，或直接双击后选择文件夹。
if not exist "%~dp0install.ps1" (
  echo 你正在压缩包内直接运行此文件，旁边缺少 Vice Living 的其余文件。
  echo 请右键点击 ViceLiving 压缩包，选择“全部解压缩”，然后从解压后的文件夹运行 Install.cmd。
  if not defined VL_NO_PAUSE pause
  exit /b 1
)
rem 从 PowerShell 7 窗口启动时，防止 Windows PowerShell 找不到内置模块。
set "PSModulePath="
powershell -NoProfile -ExecutionPolicy Bypass -STA -File "%~dp0install.ps1" -Runner "%~1"
exit /b %errorlevel%
