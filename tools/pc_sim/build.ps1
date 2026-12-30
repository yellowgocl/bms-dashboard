$ErrorActionPreference = 'Stop'
# 把用户级环境变量里的 LVGL 注入当前进程（之前 shell 启动早于变量设置，取不到）
$env:LVGL_ROOT = "C:\Users\yellowgod\Workspace\cpp_base\third_party\lvgl"
$SDL2_ROOT = "C:\msys64\mingw64"
$RepoRoot = (Resolve-Path ".").Path
$OutExe = Join-Path $RepoRoot "pc_sim.exe"

if (-not (Test-Path "$env:LVGL_ROOT/lvgl.h")) { Write-Host "LVGL 缺失: $env:LVGL_ROOT/lvgl.h"; exit 1 }
if (-not (Test-Path "$SDL2_ROOT/include/SDL2/SDL.h")) { Write-Host "SDL2 头缺失"; exit 1 }

$lvglSrc = (Get-ChildItem -Path "$env:LVGL_ROOT/src" -Recurse -Filter "*.c" | ForEach-Object { $_.FullName }) -join " "

Write-Host "LVGL_ROOT = $env:LVGL_ROOT  (src files: $((Get-ChildItem -Path "$env:LVGL_ROOT/src" -Recurse -Filter "*.c").Count))"
Write-Host "SDL2_ROOT = $SDL2_ROOT"
Write-Host "OUT_EXE   = $OutExe"

$cmd = "g++ -O2 -std=c++17 -DLV_CONF_INCLUDE_SIMPLE -Wall -Wextra -o $OutExe $RepoRoot/src/ui/pc_sim_main.cpp $RepoRoot/src/ui/ui_demo.cpp $RepoRoot/src/hal/hal_pc_sdl.cpp $RepoRoot/src/provider/provider_mock_ws.cpp $lvglSrc -I $RepoRoot/include -I $RepoRoot/src -I $env:LVGL_ROOT -I $env:LVGL_ROOT/src -I $SDL2_ROOT/include/SDL2 -L $SDL2_ROOT/lib -lmingw32 -lSDL2main -lSDL2 -mwindows"
Write-Host $cmd
cmd /c $cmd
if ($LASTEXITCODE -ne 0) { Write-Host "BUILD FAILED"; exit 1 }
Write-Host "BUILD OK: $OutExe"
