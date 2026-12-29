@echo off
setlocal
rem Takes Vice Living out of the game folder and keeps your homes, cars and outfits. Drag the game folder onto this file, or double-click it.
if not exist "%~dp0install.ps1" (
  call :is_zh_cn
  if not errorlevel 1 (
    chcp 65001 >nul
    echo 你正在压缩包内直接运行此文件，旁边缺少 Vice Living 的其余文件。
    echo 请右键点击 ViceLiving 压缩包，选择“全部解压缩”，然后从解压后的文件夹运行 Uninstall.cmd。
  ) else (
    echo This file was opened inside the zip, so the rest of Vice Living isn't beside it.
    echo Right-click the ViceLiving zip, choose Extract All, and run Uninstall.cmd from the extracted folder.
  )
  if not defined VL_NO_PAUSE pause
  exit /b 1
)
rem From a PowerShell 7 window, Windows PowerShell would look for its own commands in the wrong place.
set "PSModulePath="
powershell -NoProfile -ExecutionPolicy Bypass -STA -File "%~dp0install.ps1" -Uninstall -Runner "%~1"
exit /b %errorlevel%

:is_zh_cn
for /f "tokens=3" %%A in ('reg query "HKCU\Control Panel\Desktop" /v PreferredUILanguages 2^>nul ^| findstr /i "PreferredUILanguages"') do (
  echo %%A | findstr /i /r "^zh-CN ^zh-Hans ^zh-SG" >nul && exit /b 0
  exit /b 1
)
for /f "tokens=3" %%A in ('reg query "HKCU\Control Panel\International" /v LocaleName 2^>nul ^| findstr /i "LocaleName"') do (
  echo %%A | findstr /i /r "^zh-CN ^zh-Hans ^zh-SG" >nul && exit /b 0
)
exit /b 1
