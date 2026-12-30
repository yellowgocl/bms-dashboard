// src/ui/pc_sim_main.cpp
//
// ant-bms-dashboard PC simulator entry point (task 08).
// SDL2 320x240 window + LVGL 9 render loop.
// Build: tools/pc_sim/build_pc_sim.bat  (run from repo root)
//
// Wiring (docs/00-BRIED.md §3.1, §3.2):
//   * hal_pc_sdl_init/process_events/quit are ticket-09 stubs; this file owns
//     the real SDL2 window / render loop until the SDL HAL is implemented.
//   * provider_mock_ws (ticket 09) is a stub: it exposes DATA_SOURCE_URL only;
//     WebSocket connect/recv is NOT implemented. The URL is logged below to
//     document the wiring hook; until a WS client exists, the UI is driven by a
//     simulated sweeping BmsData waveform so animated values are visible
//     without the mock server. (provider stub wiring: TODO)
//
// LVGL 9 + SDL2 integration: the lv_draw_buf_* / flush_cb usage below assumes
// LVGL 9.x and is marked TODO(LVGL) where exact header signatures could not be
// confirmed (LVGL 9 sources are absent in this env - see build script).

#include <SDL.h>

#define SCREEN_W 320
#define SCREEN_H 240

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ui_demo.h"
#include "src/model/bms_data.h"

/* hal_pc_sdl.cpp (ticket 09 stub) - linked, currently no-op. */
extern void hal_pc_sdl_init(void);
extern void hal_pc_sdl_process_events(void);
extern void hal_pc_sdl_quit(void);

/* provider_mock_ws.cpp (ticket 09 stub) - linked, exposes DATA_SOURCE_URL. */
extern const char * provider_mock_ws_data_source_url(void);

static SDL_Window * s_window = NULL;
static SDL_Renderer * s_renderer = NULL;
static SDL_Texture * s_texture = NULL;
static bool s_running = false;

/* LVGL 9 flush callback: copy the rendered draw buffer (RGB565) to the SDL
 * texture. TODO(LVGL): confirm flush signature vs %LVGL_ROOT%/lvgl headers. */
static void sdl_flush_cb(lv_display_t * disp, const lv_area_t * area,
                         uint8_t * px_map) {
    (void)disp;
    (void)area;
    SDL_UpdateTexture(s_texture, NULL, px_map, SCREEN_W * 2); /* RGB565 stride */
    lv_display_flush_ready(disp);
}

int SDL_main(int argc, char * argv[]) {
    (void)argc;
    (void)argv;

    const char * url = provider_mock_ws_data_source_url();
    SDL_Log("pc_sim: DATA_SOURCE_URL = %s", url);
    SDL_Log("pc_sim: NOTE: provider_mock_ws is a stub (ticket 09) - no WebSocket "
            "connect/recv yet; running with simulated BmsData waveform.");

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_Init failed: %s",
                     SDL_GetError());
        return 1;
    }

    /* Fixed 320x240 window, no resize (docs/01-PRD.md §1.4, TC-S-01b). */
    s_window = SDL_CreateWindow("ANT BMS Dashboard - pc_sim (320x240)",
                                SDL_WINDOWPOS_CENTERED,
                                SDL_WINDOWPOS_CENTERED,
                                SCREEN_W, SCREEN_H, SDL_WINDOW_SHOWN);
    if (!s_window) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "SDL_CreateWindow failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    s_renderer = SDL_CreateRenderer(s_window, -1,
                                    SDL_RENDERER_ACCELERATED);
    if (!s_renderer) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "SDL_CreateRenderer failed: %s", SDL_GetError());
        SDL_DestroyWindow(s_window);
        SDL_Quit();
        return 1;
    }

    s_texture = SDL_CreateTexture(s_renderer, SDL_PIXELFORMAT_RGB565,
                                  SDL_TEXTUREACCESS_STREAMING,
                                  SCREEN_W, SCREEN_H);
    if (!s_texture) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "SDL_CreateTexture failed: %s", SDL_GetError());
        SDL_DestroyRenderer(s_renderer);
        SDL_DestroyWindow(s_window);
        SDL_Quit();
        return 1;
    }

    hal_pc_sdl_init(); /* stub contract: no-op until SDL HAL is implemented */

    lv_init();
    lv_display_t * disp = lv_display_create(SCREEN_W, SCREEN_H);
    if (!disp) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "lv_display_create failed");
        SDL_DestroyTexture(s_texture);
        SDL_DestroyRenderer(s_renderer);
        SDL_DestroyWindow(s_window);
        SDL_Quit();
        return 1;
    }
    lv_display_set_flush_cb(disp, sdl_flush_cb);
    /* TODO(LVGL): lv_draw_buf_create / set_draw_buffers signatures vs headers. */
    lv_draw_buf_t * draw_buf =
        lv_draw_buf_create(SCREEN_W, SCREEN_H, LV_COLOR_FORMAT_RGB565, 0);
    lv_display_set_draw_buffers(disp, draw_buf, NULL);
    lv_display_set_default(disp);

    ui_demo_init(disp);

    s_running = true;
    uint32_t last_tick = SDL_GetTicks();
    double t_start = SDL_GetTicks() / 1000.0;

    while (s_running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                s_running = false;
            } else if (ev.type == SDL_KEYDOWN) {
                /* docs/00-BRIED.md §3.1: left->BTN_1, right->BTN_2,
                 * confirm (Enter/Space)->BTN_3. */
                switch (ev.key.keysym.sym) {
                case SDLK_LEFT:
                    ui_demo_page_next(); /* BTN_1 */
                    break;
                case SDLK_RIGHT:
                    ui_demo_page_prev(); /* BTN_2 */
                    break;
                case SDLK_RETURN:
                case SDLK_SPACE:
                    /* BTN_3: acknowledge / silence alert banner. */
                    break;
                }
            }
        }
        hal_pc_sdl_process_events(); /* stub: no-op */

        /* ---- Simulated BmsData (replaced by provider data once WS wired) ----
         * Sweeping waveform: discharge with charge pulses, slow SOC drift,
         * low-SOC alert below 25 %. */
        double t = SDL_GetTicks() / 1000.0 - t_start;
        BmsData data;
        memset(&data, 0, sizeof(data));
        data.current = (float)(-8.0 + 6.0 * sin(t * 0.6));    /* A */
        data.voltage = (float)(67.2 - 1.5 * sin(t * 0.4));    /* V */
        data.soc = (float)(80.0 - 5.0 * fmod(t * 0.05, 100.0)); /* % */
        if (data.soc < 0.0f) data.soc += 100.0f;
        data.tempCount = 1;
        data.temps[0] = (float)(36.0 + 2.5 * sin(t * 0.7));   /* °C */
        data.cellCount = 16;
        for (int i = 0; i < data.cellCount; i++) {
            data.cell[i] = data.voltage / (float)data.cellCount
                         + 0.02f * (float)sin(t * 1.0 + (double)i);
        }
        data.mosCharge = data.current > 0.5f;
        data.mosDischarge = data.current < -0.5f;
        data.alerts = (data.soc < 25.0f) ? 0x00000002u : 0u; /* low-SOC bit */
        data.ts = (int64_t)(t * 1000.0);
        bms_data_compute_derived(&data);

        ui_demo_update(&data);

        lv_tick_inc(16);
        lv_timer_handler();

        SDL_RenderClear(s_renderer);
        SDL_RenderCopy(s_renderer, s_texture, NULL, NULL);
        SDL_RenderPresent(s_renderer);

        uint32_t now = SDL_GetTicks();
        if (now - last_tick < 16) {
            SDL_Delay(16 - (now - last_tick));
        }
        last_tick = now;
    }

    ui_demo_quit();
    hal_pc_sdl_quit(); /* stub: no-op */
    SDL_DestroyTexture(s_texture);
    SDL_DestroyRenderer(s_renderer);
    SDL_DestroyWindow(s_window);
    SDL_Quit();
    return 0;
}
