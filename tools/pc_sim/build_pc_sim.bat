@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem ================================================================
rem ant-bms-dashboard PC simulator build script (task 08, [重型])
rem Builds pc_sim.exe (320x240) with MinGW-w64 g++ + SDL2 + LVGL 9.
rem Run from repo root:  tools\pc_sim\build_pc_sim.bat
rem ================================================================

set "SCRIPT_DIR=%~dp0"
rem tools\pc_sim\  ->  repo root (two levels up)
set "REPO_ROOT=%SCRIPT_DIR%..\.."

rem ---- External dependency locations --------------------------------
rem LVGL 9 source root: %LVGL_ROOT% env, else third_party/lvgl under repo root.
if not defined LVGL_ROOT set "LVGL_ROOT=%REPO_ROOT%\third_party\lvgl"
rem SDL2 (MinGW-w64 dev pack): %SDL2_ROOT% env, else MSYS2 mingw64 default.
if not defined SDL2_ROOT set "SDL2_ROOT=C:\msys64\mingw64"

set "OUT_EXE=%REPO_ROOT%\pc_sim.exe"

echo [pc_sim] ant-bms-dashboard PC simulator build (task 08)
echo [pc_sim] REPO_ROOT   = %REPO_ROOT%
echo [pc_sim] LVGL_ROOT   = %LVGL_ROOT%   (env LVGL_ROOT, default third_party/lvgl)
echo [pc_sim] SDL2_ROOT   = %SDL2_ROOT%   (env SDL2_ROOT, default C:\msys64\mingw64)
echo [pc_sim] OUT_EXE     = %OUT_EXE%

rem ---- Toolchain ------------------------------------------------------
g++ --version >nul 2>&1
if errorlevel 1 (
    echo.
    echo [pc_sim] ERROR: MinGW-w64 g++ not found on PATH.
    echo [pc_sim]        Install MSYS2 mingw-w64-x86_64-gcc and add mingw64\bin to PATH.
    exit /b 1
)

rem ---- LVGL 9 ----------------------------------------------------------
if not exist "%LVGL_ROOT%\lvgl.h" (
    echo.
    echo [pc_sim] ERROR: LVGL 9 not found at %LVGL_ROOT%
    echo [pc_sim]        (missing %LVGL_ROOT%\lvgl.h)
    echo [pc_sim]        Fix: set LVGL_ROOT to the LVGL 9 source root, or clone LVGL 9
    echo [pc_sim]        into third_party/lvgl, e.g.:
    echo [pc_sim]          git clone https://github.com/lvgl/lvgl.git third_party/lvgl
    exit /b 1
)
if not exist "%LVGL_ROOT%\lv_conf.h" (
    echo.
    echo [pc_sim] WARN:  %LVGL_ROOT%\lv_conf.h is missing.
    echo [pc_sim]        Copy lv_conf_template.h to lv_conf.h and enable (LVGL 9):
    echo [pc_sim]          LV_USE_DRAW_SW        1   (software renderer)
    echo [pc_sim]          LV_COLOR_FORMAT       LV_COLOR_FORMAT_RGB565
    echo [pc_sim]          LV_FONT_MONTSERRAT_14 / _28 / _48   1   (demo fonts)
    echo [pc_sim]        Build cannot succeed without a usable lv_conf.h.
)

rem ---- SDL2 -------------------------------------------------------------
if not exist "%SDL2_ROOT%\include\SDL.h" (
    echo.
    echo [pc_sim] ERROR: SDL2 headers not found at %SDL2_ROOT%\include\SDL.h
    echo [pc_sim]        Fix: set SDL2_ROOT to the MinGW-w64 SDL2-devel root.
    exit /b 1
)
if not exist "%SDL2_ROOT%\lib\libSDL2.a" (
    echo.
    echo [pc_sim] ERROR: SDL2 import library missing: %SDL2_ROOT%\lib\libSDL2.a
    exit /b 1
)
if not exist "%SDL2_ROOT%\lib\libSDL2main.a" (
    echo.
    echo [pc_sim] ERROR: SDL2main import library missing: %SDL2_ROOT%\lib\libSDL2main.a
    exit /b 1
)

rem ---- Collect LVGL 9 source files --------------------------------------
set "LVGL_SRC="
for /r "%LVGL_ROOT%\src" %%f in (*.c) do set "LVGL_SRC=!LVGL_SRC! "%%f"
if "!LVGL_SRC!"=="" (
    echo.
    echo [pc_sim] ERROR: no LVGL 9 source files under %LVGL_ROOT%\src
    exit /b 1
)

rem ---- Compile + link -----------------------------------------------------
echo [pc_sim] compiling ...
g++ -O2 -std=c++17 -fpermissive -DLV_CONF_INCLUDE_SIMPLE -Wall -Wextra -o "%OUT_EXE%" ^
    "%REPO_ROOT%\src\ui\pc_sim_main.cpp" ^
    "%REPO_ROOT%\src\ui\ui_demo.cpp" ^
    "%REPO_ROOT%\src\hal\hal_pc_sdl.cpp" ^
    "%REPO_ROOT%\src\provider\provider_mock_ws.cpp" ^
    %LVGL_SRC% ^
    -I "%REPO_ROOT%\include" ^
    -I "%REPO_ROOT%\src" ^
    -I "%LVGL_ROOT%" ^
    -I "%LVGL_ROOT%\src" ^
    -I "%SDL2_ROOT%\include\SDL2" ^
    -L "%SDL2_ROOT%\lib" ^
    -lmingw32 -lSDL2main -lSDL2 -mwindows
if errorlevel 1 (
    echo.
    echo [pc_sim] BUILD FAILED.
    exit /b 1
)

echo.
echo [pc_sim] BUILD OK: %OUT_EXE%
echo [pc_sim] run:      cd /d "%REPO_ROOT%" && pc_sim.exe
echo [pc_sim] run mock: set DATA_SOURCE_URL=ws://127.0.0.1:8765 && pc_sim.exe
echo [pc_sim] note:     provider_mock_ws is a stub (ticket 09); WebSocket client
echo [pc_sim]           wiring is TODO, so the demo shows a simulated waveform.
exit /b 0
