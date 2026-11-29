@echo off
setlocal
rem Builds Dynamic Island as a standalone .exe (no Windhawk needed).
rem Run this from "x64 Native Tools Command Prompt for VS 2022".

cd /d "%~dp0"

where cl >nul 2>nul || (echo cl.exe not found. Open "x64 Native Tools Command Prompt for VS 2022" and run this again. & exit /b 1)
if not exist dynamic_island.cpp (echo Save the mod source as dynamic_island.cpp in this folder first. & exit /b 1)

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0port.ps1" -Source dynamic_island.cpp -Output dynamic_island_standalone.cpp || exit /b 1

cl /nologo /std:c++20 /EHsc /O2 /MT /utf-8 /bigobj /W3 /DUNICODE /D_UNICODE /D_CRT_SECURE_NO_WARNINGS ^
   dynamic_island_standalone.cpp main.cpp /Fe:DynamicIsland.exe ^
   /link /SUBSYSTEM:WINDOWS ^
   ole32.lib oleaut32.lib shcore.lib d2d1.lib dwrite.lib dwmapi.lib gdi32.lib user32.lib ^
   shell32.lib windowsapp.lib windowscodecs.lib setupapi.lib winhttp.lib pdh.lib winmm.lib advapi32.lib || exit /b 1

echo.
echo Built DynamicIsland.exe. Keep settings.ini in the same folder, then run it.
