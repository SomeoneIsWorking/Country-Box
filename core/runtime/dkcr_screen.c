// Country-Box: the size Returns HD (1.1.0) draws its picture at, from render_size.h.
//
// Unity's screen manager asks one function for the size (off_screen_size: 1920x1080 docked, 1280x720 handheld) at start and
// whenever the console says that its performance mode changed; that message is sent here when the size changes. The function
// that sets a size (off_set_resolution) cuts it to a stored maximum of 1920x1080, and takes one it does not know for a size
// the game chose, after which it ignores the message; both stored sizes are kept in step here. It draws into the corner of
// window images it makes once, for 1920x1080, so those are made as large as the picture may become.
#include "cfg.h"
#include "dkcr_offsets.h"
#include "gfx.h"
#include "host.h"
#include "render_size.h"

#define MOST_W 3840   // RENDER_SHAPE_16_9 at render_size.h's largest
#define MOST_H 2160

// Fields of the object off_set_resolution is called on.
enum { SCREEN_USUAL_W = 0xa4, SCREEN_USUAL_H = 0xa8, SCREEN_MOST_W = 0xac, SCREEN_MOST_H = 0xb0 };

static uint64_t g_main;
static RenderSize g_told;

static int hook_screen_size(Cpu *c, void *arg) {
    (void)arg;
    g_told = render_size(RENDER_SHAPE_16_9);
    ST32(arg_x(c, 1), g_told.w);
    ST32(arg_x(c, 2), g_told.h);
    return 1;
}

static int hook_set_resolution(Cpu *c, void *arg) {
    (void)arg;
    uint64_t screen = arg_x(c, 0);
    RenderSize s = render_size(RENDER_SHAPE_16_9);
    ST32(screen + SCREEN_MOST_W, MOST_W);
    ST32(screen + SCREEN_MOST_H, MOST_H);
    ST32(screen + SCREEN_USUAL_W, s.w);
    ST32(screen + SCREEN_USUAL_H, s.h);
    c->x[1] = (uint32_t)s.w;
    c->x[2] = (uint32_t)s.h;
    return 0;
}

// (this, format, int w, int h, ...): the game's own description of the window's images clips what is drawn to them.
static int hook_describe_surface(Cpu *c, void *arg) {
    (void)arg;
    if (c->x[30] - g_main == dkcr_off()->ret_window_surface) c->x[2] = MOST_W, c->x[3] = MOST_H;
    return 0;
}

void dkcr_window_image_size(Cpu *c, uint32_t *w, uint32_t *h) {
    if (!g_main) return;
    uint64_t ret = c->x[30] - g_main;
    for (int i = 0; i < 3; i++)
        if (ret == dkcr_off()->ret_window_image[i]) *w = MOST_W, *h = MOST_H;
}

void dkcr_screen_follow(void) {
    static unsigned seen;
    unsigned v = render_size_version();
    if (!g_main || v == seen) return;
    seen = v;
    RenderSize s = render_size(RENDER_SHAPE_16_9);
    if (s.w == g_told.w && s.h == g_told.h) return;
    rt_log("screen: the game draws %dx%d", s.w, s.h);
    oe_push_message(OE_MSG_PERFORMANCE_MODE_CHANGED);
}

void dkcr_screen_init(uint64_t main_base) {
    if (!dkcr_off()->off_screen_size) {
        rt_log("screen: Returns HD draws 1920x1080; other sizes need the game's 1.1.0 update");
        return;
    }
    g_main = main_base;
    rt_entry_hook_set(g_main + dkcr_off()->off_screen_size, hook_screen_size, NULL);
    rt_entry_hook_set(g_main + dkcr_off()->off_set_resolution, hook_set_resolution, NULL);
    rt_entry_hook_set(g_main + dkcr_off()->off_describe_surface, hook_describe_surface, NULL);
}
