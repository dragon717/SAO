@echo off
setlocal
chcp 65001 >nul
set "PYTHONUTF8=1"
cd /d "%~dp0..\..\.."
where py >nul 2>nul
if errorlevel 1 (
  python tools\asset_gm\launch.py
) else (
  py -3 tools\asset_gm\launch.py
)
if errorlevel 1 pause
