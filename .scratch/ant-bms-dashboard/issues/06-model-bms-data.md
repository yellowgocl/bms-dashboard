# 06 - Implement src/model/bms_data.h

Type: task
Status: resolved

Blocked by: 01

Implement `src/model/bms_data.h`: `BmsData` struct + JSON schema documentation. Plan decisions: fixed `cell[24]` + `cellCount` (16S/20S/24S fill actual count, no heap).

## Comments

## Answer
Created `src/model/bms_data.h` only: `BmsData` struct (fixed `float cell[24]` + `uint8_t cellCount`, `float temps[24]` + `uint8_t tempCount`, plus `voltage`, `current`, `power`, `soc`, `tempSpread`, `voltageSpread`, `mosCharge`, `mosDischarge`, `uint32_t alerts`, `int64_t ts`; no heap) with the JSON schema documented per docs/01-PRD.md §3.1/§3.3, and header-only `static inline bms_data_compute_derived(BmsData*)` which sets `power = voltage * current`, clamps `soc` to [0, 100], computes `voltageSpread = max(cell[0..cellCount-1]) - min(...)` and `tempSpread = max(temps[0..tempCount-1]) - min(...)` over active entries only, and preserves `cellCount`, `tempCount`, `mosCharge`/`mosDischarge`, `alerts`, `ts` while leaving entries beyond `cellCount`/`tempCount` untouched.
