// BmsData model + JSON contract (docs/01-PRD.md §1.3, §3.1–3.3).
// Contract: fixed cell[24] + cellCount (16S/20S/24S fill actual count, no heap).
// JSON schema fields (per docs/01-PRD.md §3.1/§3.3):
//   voltage (V), current (A; positive charge, negative discharge),
//   power (W; = voltage * current), soc (%; 0-100 clamped),
//   cells (V[]; cell[0..cellCount-1] only), cellCount (actual cell count),
//   temps (degC[]; temps[0..tempCount-1] only), tempSpread (degC; max - min),
//   voltageSpread (V; max cell - min cell over active entries),
//   mosCharge / mosDischarge (bool), alerts (uint bitmask),
//   ts (unix ms).
#ifndef SRC_MODEL_BMS_DATA_H
#define SRC_MODEL_BMS_DATA_H

#include <stdbool.h>
#include <stdint.h>

// BmsData: global thread-safe model struct, no heap allocation (fixed arrays).
typedef struct {
    // Total voltage (V) and current (A; positive = charge, negative = discharge).
    float voltage;
    float current;
    // Real-time power (W) = voltage * current.
    float power;
    // Remaining charge (%, 0-100).
    float soc;
    // Fixed per-cell voltage array (V); entries beyond cellCount are unused.
    float cell[24];
    // Actual number of cells (16S / 20S / 24S).
    uint8_t cellCount;
    // Multi-probe cell temperature array (degC); entries beyond tempCount are unused.
    float temps[24];
    // Actual number of temperature readings.
    uint8_t tempCount;
    // tempSpread = max(temps[0..tempCount-1]) - min(temps[0..tempCount-1]).
    float tempSpread;
    // voltageSpread = max(cell[0..cellCount-1]) - min(cell[0..cellCount-1]).
    float voltageSpread;
    // MOS charge/discharge switch states.
    bool mosCharge;
    bool mosDischarge;
    // Protection alert bits (overvoltage, undervoltage, overcurrent, overtemperature, ...).
    uint32_t alerts;
    // Data timestamp (unix ms).
    int64_t ts;
} BmsData;

// Recompute derived fields: power = voltage * current,
// soc clamped to [0, 100], voltageSpread = max(cell[0..cellCount-1]) - min(...),
// tempSpread = max(temps[0..tempCount-1]) - min(...).
// cellCount, tempCount, mosCharge, mosDischarge, alerts and ts are preserved.
// Entries beyond cellCount / tempCount are not read or modified.
static inline void bms_data_compute_derived(BmsData* d) {
    // Derived scalars.
    d->power = d->voltage * d->current;
    if (d->soc < 0.0f) {
        d->soc = 0.0f;
    } else if (d->soc > 100.0f) {
        d->soc = 100.0f;
    }
    // Spreads over active entries only (entries beyond cellCount / tempCount are
    // not read; entries beyond the counts are not modified).
    if (d->cellCount > 0) {
        float mn = d->cell[0];
        float mx = d->cell[0];
        for (int i = 1; i < d->cellCount; i++) {
            if (d->cell[i] < mn) mn = d->cell[i];
            if (d->cell[i] > mx) mx = d->cell[i];
        }
        d->voltageSpread = mx - mn;
    } else {
        d->voltageSpread = 0.0f;
    }
    if (d->tempCount > 0) {
        float mn = d->temps[0];
        float mx = d->temps[0];
        for (int i = 1; i < d->tempCount; i++) {
            if (d->temps[i] < mn) mn = d->temps[i];
            if (d->temps[i] > mx) mx = d->temps[i];
        }
        d->tempSpread = mx - mn;
    } else {
        d->tempSpread = 0.0f;
    }
}

#endif // SRC_MODEL_BMS_DATA_H
