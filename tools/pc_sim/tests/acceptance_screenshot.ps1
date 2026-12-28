# SDL2 simulator screenshot acceptance (TC-S-01..TC-S-04, docs/03-ACCEPTANCE.md §4).
# RED until task 08 implements the pc_sim sources and build script.
param([string]$RepoRoot = (Split-Path $PSScriptRoot -Parent -Parent -Parent))

$ErrorActionPreference = "Stop"

Write-Host "RED phase: pc_sim.exe not built (task 08 pending)."
Write-Host "Expected build (docs/02-TECH-Stack.md §2.2): MinGW-w64 + SDL2 + LVGL 9 sources, output pc_sim.exe."
exit 1
