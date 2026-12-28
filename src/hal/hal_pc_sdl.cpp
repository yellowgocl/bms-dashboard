// Stub: Windows PC SDL2 HAL (task 08 implements SDL2 init, window 320x240,
// and keyboard mapping). This stub only fixes the window size and the
// physical-button mapping contract (docs/00-BRIED.md §3.1).
// Keyboard mapping: left -> BTN_1, right -> BTN_2, confirm (Enter/Space) -> BTN_3.

// Fixed window size (320x240, docs/00-BRIED.md §3.1).
#define HAL_PC_SDL_WINDOW_WIDTH 320
#define HAL_PC_SDL_WINDOW_HEIGHT 240

// Stub entry points (SDL2 init is task 08's concern).
void hal_pc_sdl_init(void);
void hal_pc_sdl_process_events(void);
void hal_pc_sdl_quit(void);

// TODO(task 08): SDL2 init (SDL_Init, create window of 320x240).

void hal_pc_sdl_init(void) {
    // TODO(SDL2)
}

// TODO(task 08): poll SDL events; map keyboard left/right/confirm
// to physical buttons BTN_1/BTN_2/BTN_3.

void hal_pc_sdl_process_events(void) {
    // TODO(SDL2)
}

void hal_pc_sdl_quit(void) {
    // TODO(SDL2)
}
