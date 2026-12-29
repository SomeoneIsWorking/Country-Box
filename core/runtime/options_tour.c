#include "options_tour.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "platform/platform.h"

#define IN_FLIGHT 4   // presents until a frame the game has begun is on the screen

static char g_name[64];               // the page asked for
static volatile int32_t g_left = -1;   // presents to its picture; -1: none asked for
static volatile int32_t g_saved, g_end;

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
    plat_atomic_xchg(&g_end, 1);
}

const char *options_tour_present(int *end) {
    static char path[1100];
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
