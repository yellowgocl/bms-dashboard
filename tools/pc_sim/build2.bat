@echo off
setlocal EnableExtensions EnableDelayedExpansion

set "LVGL_ROOT=C:\Users\yellowgod\Workspace\cpp_base\third_party\lvgl"
set "SDL2_ROOT=C:\msys64\mingw64"
set "OUT_EXE=%CD%\pc_sim.exe"

if not exist "%LVGL_ROOT%\lvgl.h" (
    echo LVGL 缺失: %LVGL_ROOT%\lvgl.h
    exit /b 1
)
if not exist "%SDL2_ROOT%\include\SDL2\SDL.h" (
    echo SDL2 头缺失
    exit /b 1
)

set "LVGL_SRC="
for /r "%LVGL_ROOT%\src" %%f in (*.c) do set "LVGL_SRC=!LVGL_SRC! "%%f"

echo LVGL_ROOT = %LVGL_ROOT%
echo SDL2_ROOT = %SDL2_ROOT%
echo OUT_EXE   = %OUT_EXE%

g++ -O2 -std=c++17 -fpermissive -DLV_CONF_INCLUDE_SIMPLE -Wall -Wextra -o "%OUT_EXE%" ^
    src\ui\pc_sim_main.cpp ^
    src\ui\ui_demo.cpp ^
    src\hal\hal_pc_sdl.cpp ^
    src\provider\provider_mock_ws.cpp ^
    %LVGL_SRC% ^
    -I "%CD%\include" ^
    -I "%CD%\src" ^
    -I "%LVGL_ROOT%" ^
    -I "%LVGL_ROOT%\src" ^
    -I "%SDL2_ROOT%\include\SDL2" ^
    -L "%SDL2_ROOT%\lib" ^
    -lmingw32 -lSDL2main -lSDL2 -mwindows
if errorlevel 1 (
    echo BUILD FAILED
    exit /b 1
)
echo BUILD OK: %OUT_EXE%
