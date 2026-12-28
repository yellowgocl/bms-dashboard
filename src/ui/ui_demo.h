#ifndef SRC_UI_UI_DEMO_H
#define SRC_UI_UI_DEMO_H

/* LVGL 9 main ride-gauge demo public API (task 08, [重型]).
 *
 * Pure UI layer: src/ui/ does NOT include any ESP32 / BLE headers
 * (docs/00-BRIED.md §3.1, docs/01-PRD.md §1.4). Data enters through
 * BmsData (src/model/bms_data.h) via ui_demo_update().
 */
#include <stdbool.h>
#include <stdint.h>
#include <lvgl.h>
#include "src/model/bms_data.h"

/* Pages (docs/01-PRD.md §2.1). PAGE_HOME is the default/boot page. */
typedef enum {
    PAGE_HOME = 0,
    PAGE_CELLS,
    PAGE_TEMP_ALERT,
    PAGE_COUNT,
} ui_page_t;

/* Build the ride-gauge UI on `disp` (expected 320x240). */
void ui_demo_init(lv_display_t * disp);

/* Push a fresh BmsData snapshot. Numeric widgets animate toward the new
 * targets via lv_anim_t (smooth chase, no value jumps). Call once per frame
 * from the simulator main loop. */
void ui_demo_update(const BmsData * data);

/* Page navigation (docs/01-PRD.md §2.2: BTN_1 next page, BTN_2 prev page). */
void ui_demo_page_next(void);
void ui_demo_page_prev(void);

/* Tear down the UI. */
void ui_demo_quit(void);

#endif /* SRC_UI_UI_DEMO_H */
