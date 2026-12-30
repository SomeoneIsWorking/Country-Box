#include "options_tour.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cfg.h"
#include "host.h"
#include "platform/platform.h"

#define IN_FLIGHT 4   // presents until a frame the game has begun is on the screen

static char g_name[64];               // the page asked for
static volatile int32_t g_left = -1;   // presents to its picture; -1: none asked for
static volatile int32_t g_saved, g_end, g_change = -1;

static const char *folder(void) {
    const char *e = getenv("CB_OPTIONS_TOUR");
    return e && *e ? e : NULL;
}

int options_tour(void) {
    static int on = -1;
    if (on < 0) on = folder() != NULL;
    return on;
}

int options_tour_shot(const char *name) {
    if (strcmp(name, g_name)) {
        snprintf(g_name, sizeof g_name, "%s", name);
        plat_atomic_xchg(&g_saved, 0);
        plat_atomic_xchg(&g_left, IN_FLIGHT);
        return 0;
    }
    return g_saved;
}

void options_tour_end(void) {
    rt_log("options tour: every page seen");
    plat_atomic_xchg(&g_change, 0);
}

// After the pages, each picture option is changed while the game runs, with a picture of what it then draws.
static const struct { const char *name, *key, *value; } k_changes[] = {
    {"live-1-720", "MP4_RENDER_RESOLUTION", "1280x720"}, {"live-2-1440", "MP4_RENDER_RESOLUTION", "2560x1440"},
    {"live-3-2160", "MP4_RENDER_RESOLUTION", "3840x2160"}, {"live-4-auto", "MP4_RENDER_RESOLUTION", "auto"},
    {"live-5-native", "MP4_ASPECT", "native"},           {"live-6-fit", "MP4_ASPECT", "fit"},
    {"live-7-performance", "MP4_UPSCALER", "fsr_performance"}, {"live-8-fsr", "MP4_UPSCALER", "fsr"},
    {"live-9-window", "MP4_WINDOW_SIZE", "1366x768"},    {"live-a-aniso", "MP4_ANISOTROPY", "16"},
    {"live-b-xbox", "MP4_BUTTON_PICTURES", "xbox"},       {"live-c-playstation", "MP4_BUTTON_PICTURES", "playstation"},
};
#define CHANGES (int)(sizeof k_changes / sizeof k_changes[0])
#define SETTLE 60   // presents a change gets to show itself

static void change(void) {
    static int done = -1, wait;
    int i = g_change;
    if (i < 0 || g_left >= 0) return;
    if (i == CHANGES) {
        g_end = 1;
    } else if (done != i) {
        rt_log("options tour: %s=%s", k_changes[i].key, k_changes[i].value);
        cfg_set(k_changes[i].key, k_changes[i].value);
        done = i, wait = SETTLE;
    } else if (wait > 0) {
        wait--;
    } else if (options_tour_shot(k_changes[i].name)) {
        g_change = i + 1;
    }
}

const char *options_tour_present(int *end) {
    static char path[1100];
    change();
    *end = g_end;
    if (g_left < 0) return NULL;
    if (g_left > 0) {
        plat_atomic_xchg(&g_left, g_left - 1);
        return NULL;
    }
    snprintf(path, sizeof path, "%s/%s.png", folder(), g_name);
    rt_log("options tour: %s", g_name);
    plat_atomic_xchg(&g_left, -1);
    plat_atomic_xchg(&g_saved, 1);
    return path;
}
