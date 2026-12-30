// Country-Box: the picture's size while the window changes, through the shipping runtime/render_size.c and a real hidden
// SDL window. Run by tests/size_check.py.
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

#include "cfg.h"
#include "gfx.h"
#include "platform/platform.h"
#include "render_size.h"

static SDL_Window *g_window;
static const char *g_resolution = "auto", *g_upscaler = "native";
static int g_failed, g_checks, g_integrated;

void gfx_window_pixels(int *w, int *h) { SDL_GetWindowSizeInPixels(g_window, w, h); }
const char *cfg_value(const char *name) { return strstr(name, "UPSCALER") ? g_upscaler : g_resolution; }
unsigned cfg_version(void) { return 0; }
int vk_gpu_integrated(void) { return g_integrated; }
uint64_t plat_now_ns(void) { return SDL_GetTicksNS(); }

static void frames(int ms) {
    for (uint64_t end = SDL_GetTicks() + (uint64_t)ms; SDL_GetTicks() < end; SDL_Delay(8)) {
        SDL_PumpEvents();
        render_size_follow();
    }
}

static void resize(int w, int h) {
    SDL_SetWindowSize(g_window, w, h);
    SDL_SyncWindow(g_window);
}

static void check(int w, int h, const char *what) {
    RenderSize s = render_size(RENDER_SHAPE_16_9);
    g_checks++;
    if (s.w != w || s.h != h) g_failed++, printf("FAILED: %s: %dx%d, not %dx%d\n", what, s.w, s.h, w, h);
}

int main(void) {
    if (!SDL_Init(SDL_INIT_VIDEO) || !(g_window = SDL_CreateWindow("size check", 1280, 720, SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE))) {
        printf("no window: %s\n", SDL_GetError());
        return 2;
    }
    check(1280, 720, "at start");
    unsigned before = render_size_version();
    for (int w = 1290; w <= 1590; w += 10) resize(w, 900), frames(16);
    check(1280, 720, "while the window is dragged");
    resize(1600, 900), frames(500);
    check(1600, 900, "once it rests");
    g_checks++;
    if (render_size_version() == before) g_failed++, printf("FAILED: the game is not told of the new size\n");
    resize(1000, 900), frames(500);
    check(1000, 562, "a window taller than the picture");
    g_upscaler = "fsr_performance";
    resize(1600, 900), frames(500);
    check(800, 450, "with FSR Performance");
    g_upscaler = "auto";
    resize(3840, 2160), frames(500);
    check(3840, 2160, "a 4K window on a graphics card");
    g_integrated = 1;
    check(1920, 1080, "a 4K window on an integrated GPU");
    g_upscaler = "fsr";
    check(3840, 2160, "native chosen by hand on an integrated GPU");
    g_upscaler = "auto";
    resize(1280, 720), frames(500);
    check(1280, 720, "a small window on an integrated GPU");
    g_resolution = "3840x2160";
    check(3840, 2160, "4K chosen by hand on an integrated GPU");
    g_upscaler = "native", g_resolution = "1920x1080";
    resize(1280, 720), frames(500);
    check(1920, 1080, "a fixed size stays");
    printf("size: %d checks, %d failed\n", g_checks, g_failed);
    SDL_Quit();
    return g_failed != 0;
}
