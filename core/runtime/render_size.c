#include "render_size.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "cfg.h"
#include "gfx.h"
#include "host.h"
#include "platform/platform.h"

#define HOLD_NS 300000000ull   // a window being dragged gets a new picture size when it rests
#define LEAST_H 360
#define MOST_H 2160
#define INTEGRATED_H 1080.0

static uint64_t g_window;   // the settled window: width << 32 | height; 0 before the first question
static unsigned g_changes;

static uint64_t window_now(void) {
    int w, h;
    gfx_window_pixels(&w, &h);
    return w > 0 && h > 0 ? (uint64_t)w << 32 | (uint32_t)h : 0;
}

static uint64_t window_settled(void) {
    uint64_t v = __atomic_load_n(&g_window, __ATOMIC_ACQUIRE);
    if (v) return v;
    v = window_now();
    if (v) __atomic_store_n(&g_window, v, __ATOMIC_RELEASE);
    return v ? v : (uint64_t)1920 << 32 | 1080;
}

static double quality_factor(void) {
    const char *u = cfg_value("MP4_UPSCALER");
    if (!strcmp(u, "fsr_quality")) return 1.5;
    if (!strcmp(u, "fsr_balanced")) return 1.7;
    if (!strcmp(u, "fsr_performance")) return 2.0;
    return 1.0;
}

static int even(double v) { return (int)(v / 2 + 0.5) * 2; }

RenderSize render_size(int shape) {
    double ratio = shape == RENDER_SHAPE_16_10 ? 16.0 / 10.0 : 16.0 / 9.0, h;
    int fw, fh;
    if (sscanf(cfg_value("MP4_RENDER_RESOLUTION"), "%dx%d", &fw, &fh) == 2 && fw > 0 && fh > 0) {
        h = fw / ratio;
    } else {
        uint64_t win = window_settled();
        double w = (double)(win >> 32), wh = (double)(uint32_t)win;
        h = w / ratio < wh ? w / ratio : wh;
        if (h > INTEGRATED_H && vk_gpu_integrated() && !strcmp(cfg_value("MP4_UPSCALER"), "auto")) h = INTEGRATED_H;
    }
    h /= quality_factor();
    if (h < LEAST_H) h = LEAST_H;
    if (h > MOST_H) h = MOST_H;
    return (RenderSize){even(h * ratio), even(h)};
}

unsigned render_size_version(void) { return cfg_version() + __atomic_load_n(&g_changes, __ATOMIC_ACQUIRE); }

void render_size_follow(void) {
    static uint64_t seen, since;
    uint64_t now = window_now(), t = plat_now_ns();
    if (now != seen) seen = now, since = t;
    if (!now || now == window_settled() || t - since < HOLD_NS) return;
    __atomic_store_n(&g_window, now, __ATOMIC_RELEASE);
    __atomic_add_fetch(&g_changes, 1, __ATOMIC_RELEASE);
}
