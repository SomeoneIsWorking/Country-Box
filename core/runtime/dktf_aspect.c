// Country-Box: native 16:10 for Donkey Kong Country: Tropical Freeze (1.0.0), MP4_ASPECT=native: the
// game renders the panel's shape instead of a 16:9 picture shown with bars.
//
// How the game sizes its picture (measured, offsets main+): IGraphicsContext::BuildContext (+0x771a8) sizes the NVN
// graphics context from COsContext::GetScreenWidth/Height (+0x1f62c/+0x1f634: 1920x1080, the docked picture) and
// GetHandheldFullWidth/Height, GetHandheldContentWidth/Height (+0x1f63c..+0x1f654: 1152x648, handheld); each is a
// constant in a two-instruction getter. CGameArchitecture and CScaleformFlashPlayer::CreateTextManager read the same
// getters. The main view's projection is built in CDisplayManager::UpdateCameraNodes and GetCameraFrustumForVisibility
// with SProjectionState::BuildPerspective (+0x85788: vertical FOV, aspect, near, far), the aspect from the display
// manager (16:9); gameplay code (camera pull-back and framing rules, screen-edge teleports) reads it through
// CDisplayManager::GetAspectRatio (+0x2c9bdc).
//
// Here, live: the getters answer render_size.h's size, docked and handheld alike. A change is made on the
// render thread before a frame (BeginTargetFrame) with what CGraphicsServerDevice::CreateContext does: SetupWindow makes
// the window's textures anew (its smoothing pass samples them whole, so a crop is not enough) and hands the old ones to
// the game's delayed killer, NRenderTargets::initialize makes the other targets anew.
//
// With 16:10 the two main-view projections get that aspect and a vertical FOV widened so the horizontal FOV stays the
// game's (more of the scene above and below, the same left to right); GetAspectRatio keeps answering 16:9, so the game's
// camera logic frames the level as on the console.
//
// The HUD needs no hook of ours (measured, 2026-11-12, A/B at 1920x1200, runs hud-04/05/06): Scaleform already
// letterboxes its 16:9-authored stage centred in the taller buffer, so the HUD (CHUDIOWin: hearts, banana counter)
// renders at 16:9 size shifted +60 px; rewriting CScaleformFlashMovieInstance::SetViewport (main+0x6598f4, the one
// choke point, called with the whole (0,0,1920,1200) box from CFlashMovieInstanceManager::Draw main+0x650574 ~40
// times in play) to a centred 1920x1080 viewport changes not one visible pixel (shot diff ~1.0 vs no rewrite; the
// counter matches the 16:9 reference at scale 1.0/+60 px with diff 0.2/255). An earlier note claimed the HUD was
// stretched 11 % at 16:10 — false; that band hook was removed as dead code. Gaps that do exist and are being audited:
// full-screen backdrop movies that are not Scaleform overlays (the loading screen draws only a small corner element,
// rows ~1013-1082, everything else black). CB_ASPECT_TRACE=1 logs projections and viewports.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cfg.h"
#include "dktf_offsets.h"
#include "host.h"
#include "platform/platform.h"
#include "render_size.h"

#define OFF_SCREEN_H (dktf_off()->screen_h)          // COsContext::GetScreenHeight()
#define OFF_HH_FULL_H (dktf_off()->hh_full_h)
#define OFF_HH_CONTENT_H (dktf_off()->hh_content_h)
#define OFF_BUILD_PERSPECTIVE (dktf_off()->build_perspective) // SProjectionState::BuildPerspective(CAbsAngle const&, float, float, float)
#define OFF_GET_ASPECT (dktf_off()->get_aspect)       // CDisplayManager::GetAspectRatio() const
#define RET_UPDATE_CAMERA (dktf_off()->ret_update_camera)    // return addresses of the main view's two BuildPerspective calls
#define RET_VISIBILITY (dktf_off()->ret_visibility)

#define GAME_ASPECT (16.0f / 9.0f)
#define NATIVE_ASPECT (16.0f / 10.0f)

static uint64_t g_main;
static int g_trace;
static uint64_t g_context;            // CGraphicsContext_NVN: its sizes for docked (+8, +16) and handheld (+24, +32)
static uint64_t g_device, g_window;   // SetupWindow's other arguments
static volatile int32_t g_native;     // the shape drawn now

static RenderSize g_size;              // the picture drawn now

static RenderSize wanted(int native) { return render_size(native ? RENDER_SHAPE_16_10 : RENDER_SHAPE_16_9); }

static int hook_width(Cpu *c, void *arg) {
    (void)arg;
    ret_x(c, (uint64_t)g_size.w);
    return 1;
}

static int hook_height(Cpu *c, void *arg) {
    (void)arg;
    ret_x(c, (uint64_t)g_size.h);
    return 1;
}

static int hook_setup_window(Cpu *c, void *arg) {
    (void)arg;
    g_context = arg_x(c, 0), g_device = arg_x(c, 1), g_window = arg_x(c, 3);
    return 0;
}

static void set_picture(Cpu *c, int native, RenderSize s) {
    const DktfOff *o = dktf_off();
    for (int at = 8; at < 40; at += 8) ST32(g_context + at, s.w), ST32(g_context + at + 4, s.h);
    g_size = s;
    plat_atomic_xchg(&g_native, native);
    rt_call(c, g_main + o->setup_window, 4, g_context, g_device, g_context + 8, g_window);
    static uint8_t rates[16];
    uint64_t mode = rt_call(c, g_main + o->get_hardware_mode, 0) & 0xffffffff;
    memcpy(rates, (const void *)(uintptr_t)rt_call(c, g_main + o->get_clock_rates, 0), sizeof rates);
    rt_call(c, g_main + o->set_hardware_mode, 2, (uint64_t)!mode, (uint64_t)(uintptr_t)rates);   // it skips the mode in use
    rt_call(c, g_main + o->set_hardware_mode, 2, mode, (uint64_t)(uintptr_t)rates);
    rt_call(c, g_main + o->targets_init, 1, g_context);
    rt_call(c, g_main + o->targets_mode, 1, mode);
    rt_call(c, g_main + o->use_context, 1, g_context);
    rt_log("aspect: the game draws %dx%d", s.w, s.h);
}

static int wants_native(void) { return !strcmp(cfg_value("MP4_ASPECT"), "native"); }

static int hook_begin_frame(Cpu *c, void *arg) {
    (void)arg;
    static unsigned seen;
    unsigned v = render_size_version();
    if (!g_context || v == seen) return 0;
    seen = v;
    int native = wants_native();
    RenderSize s = wanted(native);
    if (native != g_native || s.w != g_size.w || s.h != g_size.h) set_picture(c, native, s);
    return 0;
}

static int hook_persp(Cpu *c, void *arg) {
    (void)arg;
    uint64_t ret = c->x[30] - g_main;
    if (ret != RET_UPDATE_CAMERA && ret != RET_VISIBILITY) return 0;
    float a = g_native ? NATIVE_ASPECT : GAME_ASPECT;   // the game passes the last frame's, which may be the other shape's
    memcpy(&c->v[0], &a, 4);
    if (!g_native) return 0;
    static __thread float fov;   // the widened angle, read through x0 by the body
    uint32_t w = LD32(arg_x(c, 0));
    float v;
    memcpy(&v, &w, 4);
    fov = 2.0f * atanf(tanf(v * 0.5f) * GAME_ASPECT / NATIVE_ASPECT);
    c->x[0] = (uint64_t)(uintptr_t)&fov;
    static int n;
    if (g_trace && n++ < 4)
        rt_log("aspect: main view from main+%#llx: vertical FOV %.4f -> %.4f, aspect %.4f", (unsigned long long)ret, v, fov, a);
    return 0;
}

static int hook_get_aspect(Cpu *c, void *arg) {
    (void)arg;
    float a = GAME_ASPECT;
    memset(&c->v[0], 0, sizeof c->v[0]);
    memcpy(&c->v[0], &a, 4);
    return 1;
}

// SetViewport is left alone: Scaleform letterboxes the movie's 16:9 stage by itself (see the file header).
void dktf_aspect_init(uint64_t main_base) {
    g_main = main_base;
    g_trace = getenv("CB_ASPECT_TRACE") != NULL;
    g_native = wants_native();
    g_size = wanted(g_native);
    const uint64_t heights[] = {OFF_SCREEN_H, OFF_HH_FULL_H, OFF_HH_CONTENT_H};
    for (int i = 0; i < 3; i++) {   // each width's getter, two instructions long, is right before its height's
        rt_entry_hook_set(g_main + heights[i] - 8, hook_width, NULL);
        rt_entry_hook_set(g_main + heights[i], hook_height, NULL);
    }
    rt_entry_hook_set(g_main + dktf_off()->setup_window, hook_setup_window, NULL);
    rt_entry_hook_set(g_main + dktf_off()->begin_frame, hook_begin_frame, NULL);
    rt_entry_hook_set(g_main + OFF_BUILD_PERSPECTIVE, hook_persp, NULL);
    rt_entry_hook_set(g_main + OFF_GET_ASPECT, hook_get_aspect, NULL);
}
