$env:LVGL_ROOT = "C:\Users\yellowgod\Workspace\cpp_base\third_party\lvgl"
if (Test-Path "$env:LVGL_ROOT\lvgl.h") { "LVGL OK" } else { "LVGL MISSING at $env:LVGL_ROOT" }
cmd /c "tools\pc_sim\build_pc_sim.bat"
exit $LASTEXITCODE
