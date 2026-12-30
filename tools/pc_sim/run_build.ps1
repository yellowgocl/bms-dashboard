$env:LVGL_ROOT = "C:\Users\yellowgod\Workspace\cpp_base\third_party\lvgl"
Push-Location (Resolve-Path ".")
& "$PSScriptRoot\build_pc_sim.bat"
$code = $LASTEXITCODE
Pop-Location
exit $code
