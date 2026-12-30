// Country-Box: the PC settings inside Donkey Kong Country: Tropical Freeze's own Options screen (1.0.0). The game's
// planks stay as they are; one more plank, "PC OPTIONS", is a hidden plank of the game's own page made visible, and it
// opens a settings page that is the game's Audio page with our texts. Every row reads and writes the settings model
// (settings.c), the same as the overlay menu and the launcher. Nothing of the game ships with us: the plank, the page,
// the font and the sounds are the player's own, driven at run time through the game's Scaleform API.
//
// How the game builds its Options (measured: JOOptions.swf in romfs UI/UIPak.pak, its AS3 classes read offline, and
// main's code; offsets main+, version 1.0.0). One Scaleform movie, root class shell.Options, serves the pause menu, the
// world map and the title. Its pages are root members: options_main (planks btn0..btn4, Button_square_anim; in a level
// and at the title Audio, Controls and Mode Details are shown and btn3/btn4 are hidden, its private maxSelection is 2),
// options_audio (two rows: txt_fx/toggle_fxVolume and txt_music/toggle_musicVolume, BaseToggle: label above a
// "< value >" plank). Pages change through the menu state in the game's data model: root.setAudio() and root.setMain()
// set it. Input reaches the movie as key events from CScaleformFlashMovieInstance::UserInput (main+0x659e00), which
// asks an IFlashInputProvider per button (vtable slot 0: pressed this frame) through the table at main+0x1588774
// (0 up, 1 down, 2 left, 3 right, 4 A, 6 B).
//
// While our plank is focused or one of our pages is open, UserInput does not run (the movie gets no keys) and the host
// handles the buttons; otherwise the movie runs as always. PC OPTIONS opens the categories (settings.c pages) on the
// planks of the same page, renamed while they show; a category opens on the Audio page, stopped as the game stops it
// (clearScreen: its frame handler would set the arrows from the volumes) and with two more rows of the game's own
// BaseToggle. On the map all five planks are used: ours is a sixth Button_square_anim and the six stand closer.
//
//   CB_NATIVE_OPTIONS=0   leaves the game's Options screen as it is
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dktf_offsets.h"
#include "host.h"
#include "options_pages.h"
#include "options_tour.h"
#include "settings.h"

#define PC_OPTIONS_LABEL "PC OPTIONS"

#define OFF_USER_INPUT (dktf_off()->user_input)     // CScaleformFlashMovieInstance::UserInput(IFlashInputProvider const&)
#define OFF_GET_VARIABLE (dktf_off()->get_variable)   // Scaleform::GFx::Movie::GetVariable(Value*, char const*) const
#define OFF_SET_VARIABLE (dktf_off()->set_variable)   // Scaleform::GFx::Movie::SetVariable(char const*, Value const&, SetVarType)
#define OFF_INVOKE_FMT (dktf_off()->invoke_fmt)     // Scaleform::GFx::Movie::Invoke(char const*, Value*, char const*, ...)
#define INST_MOVIE(i) LD64(LD64((i) + 8) + 0x18)   // CScaleformFlashMovieInstance -> its GFx::Movie (GetMovie)

// Scaleform::GFx::Value as this build lays it out (CScaleformFlashMovieInstance::RegisterDirectAccessCallback builds
// them on its stack): a list node (two words, -1 when unlinked), the object interface (managed values), the type, the
// payload. Type & 0x40: managed (released through the interface); & 0x8f: the kind.
typedef struct {
    uint64_t prev, next, iface;
    uint32_t type, pad;
    uint64_t v;
} GfxValue;
enum { VT_BOOL = 2, VT_INT = 3, VT_NUMBER = 5, VT_STRING = 6, VT_OBJECT = 0xa, VT_MANAGED = 0x40 };
enum { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_A, K_B = 6 };

static uint64_t g_main;
static int g_trace;   // CB_NATIVE_OPTIONS_TRACE=1: each UserInput call of the Options movie logged

static uint64_t g_movie;   // the Options movie last seen (its GFx::Movie)
static enum { S_NONE, S_PLANK, S_CATEGORIES, S_OPENING, S_PAGE, S_CLOSING } g_state;
static int g_slot = -1, g_last = -1;   // our plank (5: the added one); the game's last shown plank
static int g_first;                    // the game's own selection stands on its first plank (else on its last)
static int g_cat, g_cursor, g_wait;    // the category and the row in focus; frames waited for the Audio page
// What was added to a movie, kept while another one is followed.
typedef struct {
    uint64_t movie;
    char plank6[64], extra[2][64];   // the names the movie gave the clips, "" before
    double main_at[2];               // where the game has its Options page
} Added;
static Added g_added[4], *g_add = g_added;
static uint64_t g_create_object, g_invoke_args;   // Movie::CreateObject, Movie::Invoke(path, result, values, count)

static void value_release(Cpu *c, GfxValue *v) {
    if ((v->type & VT_MANAGED) && v->iface) rt_call(c, LD64(LD64(v->iface) + 0x18), 3, v->iface, (uint64_t)(uintptr_t)v, v->v);
    v->iface = 0, v->type = 0;
}

// Where the Options root (shell.Options) sits in the movie: the pause menu loads JOOptions.swf into
// root.levelMenu.Hscroll.container_options (measured: its child instance1), the map into its own container. Found by
// search (find_base) and kept while it answers. Paths not starting with "root" are relative to it.
static char g_base[256];
static const char *full(const char *path) {
    static char buf[2][512];
    static int k;
    if (!strncmp(path, "root", 4)) return path;
    k ^= 1;
    snprintf(buf[k], sizeof buf[k], "%s.%s", g_base, path);
    return buf[k];
}

// The value at path ("a.b.c"), to be released (value_release); 0 when there is none.
static int get_var(Cpu *c, uint64_t movie, const char *path, GfxValue *out) {
    *out = (GfxValue){.prev = ~0ull, .next = ~0ull};
    path = full(path);
    return (int)(rt_call(c, g_main + OFF_GET_VARIABLE, 3, movie, (uint64_t)(uintptr_t)out, (uint64_t)(uintptr_t)path) & 1);
}

static int get_bool(Cpu *c, uint64_t movie, const char *path, int *b) {
    GfxValue v;
    int ok = get_var(c, movie, path, &v) && (v.type & 0x8f) == VT_BOOL;
    if (ok) *b = (int)(v.v & 0xff);
    value_release(c, &v);
    return ok;
}

static int get_str(Cpu *c, uint64_t movie, const char *path, char *out, size_t cap) {
    GfxValue v;
    int ok = get_var(c, movie, path, &v) && (v.type & 0x8f) == VT_STRING;
    out[0] = 0;
    if (ok) {
        const char *s = (const char *)(uintptr_t)((v.type & VT_MANAGED) ? LD64(v.v) : v.v);
        snprintf(out, cap, "%s", s ? s : "");
    }
    value_release(c, &v);
    return ok;
}

static void set_bool(Cpu *c, uint64_t movie, const char *path, int b) {
    GfxValue v = {.prev = ~0ull, .next = ~0ull, .type = VT_BOOL, .v = (uint64_t)!!b};
    path = full(path);
    rt_call(c, g_main + OFF_SET_VARIABLE, 4, movie, (uint64_t)(uintptr_t)path, (uint64_t)(uintptr_t)&v, 0ull);
}

static void set_num(Cpu *c, uint64_t movie, const char *path, double d) {
    GfxValue v = {.prev = ~0ull, .next = ~0ull, .type = VT_NUMBER};
    memcpy(&v.v, &d, 8);
    path = full(path);
    rt_call(c, g_main + OFF_SET_VARIABLE, 4, movie, (uint64_t)(uintptr_t)path, (uint64_t)(uintptr_t)&v, 0ull);
}

static void set_text(Cpu *c, uint64_t movie, const char *path, const char *text) {
    GfxValue v = {.prev = ~0ull, .next = ~0ull, .type = VT_STRING, .v = (uint64_t)(uintptr_t)text};
    path = full(path);
    rt_call(c, g_main + OFF_SET_VARIABLE, 4, movie, (uint64_t)(uintptr_t)path, (uint64_t)(uintptr_t)&v, 0ull);
}

// path(fmt args...): an AS3 method of the movie; fmt "" (none), "%s" or "%d".
static void invoke0(Cpu *c, uint64_t movie, const char *path) {
    path = full(path);
    rt_call(c, g_main + OFF_INVOKE_FMT, 4, movie, (uint64_t)(uintptr_t)path, 0ull, (uint64_t)(uintptr_t)"");
}
static void invoke_s(Cpu *c, uint64_t movie, const char *path, const char *s) {
    path = full(path);
    rt_call(c, g_main + OFF_INVOKE_FMT, 5, movie, (uint64_t)(uintptr_t)path, 0ull, (uint64_t)(uintptr_t)"%s",
            (uint64_t)(uintptr_t)s);
}
static void invoke_d(Cpu *c, uint64_t movie, const char *path, int d) {
    path = full(path);
    rt_call(c, g_main + OFF_INVOKE_FMT, 5, movie, (uint64_t)(uintptr_t)path, 0ull, (uint64_t)(uintptr_t)"%d", (uint64_t)d);
}

// "options_main.<plank i>.<member>"
static const char *plank(int i, const char *member) {
    static char p[128];
    if (i < 5) snprintf(p, sizeof p, "options_main.btn%d.%s", i, member);
    else snprintf(p, sizeof p, "options_main.%s.%s", g_add->plank6, member);
    return p;
}

static void plank_state(Cpu *c, uint64_t movie, int i, const char *state) { invoke_s(c, movie, plank(i, "setState"), state); }

static int plank_visible(Cpu *c, uint64_t movie, int i) {
    int b = 0;
    return get_bool(c, movie, plank(i, "visible"), &b) && b;
}

static int plank_highlighted(Cpu *c, uint64_t movie, int i) {
    char l[64];
    if (!get_str(c, movie, plank(i, "currentLabel"), l, sizeof l)) return 0;
    return !strcmp(l, "highlighted") || !strcmp(l, "startHighlighted");
}

static void plank_show(Cpu *c, uint64_t movie, int i, const char *text) {
    set_bool(c, movie, plank(i, "visible"), 1);
    set_text(c, movie, plank(i, "text"), text);
}

// CB_NATIVE_OPTIONS_TRACE: the display list under path, names and child counts, depth levels deep.
static int get_num(Cpu *c, uint64_t movie, const char *path, double *d) {
    GfxValue v;
    int ok = get_var(c, movie, path, &v), t = v.type & 0x8f;
    if (ok && t == VT_INT) *d = (double)(int32_t)v.v;
    else if (ok && t == 4) *d = (double)(uint32_t)v.v;
    else if (ok && t == 5) memcpy(d, &v.v, 8);
    else ok = 0;
    value_release(c, &v);
    return ok;
}
// The name of a display object ("" when none): its interface's GetMember.
static void object_name(Cpu *c, const GfxValue *o, char *name, size_t cap) {
    name[0] = 0;
    if ((o->type & 0x8f) < 8 || !o->iface) return;
    GfxValue nm = {.prev = ~0ull, .next = ~0ull};
    int ok = (int)(rt_call(c, LD64(LD64(o->iface) + 0x28), 5, o->iface, o->v, (uint64_t)(uintptr_t)"name", (uint64_t)(uintptr_t)&nm,
                           (uint64_t)((o->type & 0x8f) == VT_OBJECT)) & 1);
    if (ok && (nm.type & 0x8f) == VT_STRING)
        snprintf(name, cap, "%s", (const char *)(uintptr_t)((nm.type & VT_MANAGED) ? LD64(nm.v) : nm.v));
    value_release(c, &nm);
}

// A new clip of the movie's own class cls on parent; its name (the movie's "instanceN") into name, "" when it has none.
static int add_clip(Cpu *c, uint64_t movie, const char *cls, const char *parent, char *name, size_t cap) {
    GfxValue obj = {.prev = ~0ull, .next = ~0ull}, res = {.prev = ~0ull, .next = ~0ull};
    char p[512];
    snprintf(p, sizeof p, "%s.addChild", parent);
    name[0] = 0;
    rt_call(c, g_create_object, 5, movie, (uint64_t)(uintptr_t)&obj, (uint64_t)(uintptr_t)cls, 0ull, 0ull);
    if ((obj.type & 0x8f) == VT_OBJECT) {
        rt_call(c, g_invoke_args, 5, movie, (uint64_t)(uintptr_t)full(p), (uint64_t)(uintptr_t)&res, (uint64_t)(uintptr_t)&obj, 1ull);
        object_name(c, &obj, name, cap);
    }
    rt_log("options: new %s on %s: type %#x, name '%s'", cls, parent, obj.type, name);
    value_release(c, &res);
    value_release(c, &obj);
    return name[0] != 0;
}

static void dump_tree(Cpu *c, uint64_t movie, const char *path, int depth) {
    double n = 0;
    char p[256];
    snprintf(p, sizeof p, "%s.numChildren", path);
    if (!get_num(c, movie, p, &n)) { rt_log("options: tree %s (no numChildren)", path); return; }
    rt_log("options: tree %s: %d children", path, (int)n);
    for (int i = 0; i < (int)n && i < 24; i++) {
        GfxValue res = {.prev = ~0ull, .next = ~0ull};
        snprintf(p, sizeof p, "%s.getChildAt", path);
        rt_call(c, g_main + OFF_INVOKE_FMT, 5, movie, (uint64_t)(uintptr_t)p, (uint64_t)(uintptr_t)&res,
                (uint64_t)(uintptr_t)"%d", (uint64_t)i);
        char name[96];
        object_name(c, &res, name, sizeof name);
        rt_log("options: tree %s[%d] = %s (type %#x)", path, i, name, res.type);
        value_release(c, &res);
        if (depth > 1 && name[0]) {
            char q[256];
            snprintf(q, sizeof q, "%s.%s", path, name);
            dump_tree(c, movie, q, depth - 1);
        }
    }
}

// The name of child i of the display object at path ("" when none).
static void child_name(Cpu *c, uint64_t movie, const char *path, int i, char *name, size_t cap) {
    GfxValue res = {.prev = ~0ull, .next = ~0ull};
    char p[512];
    snprintf(p, sizeof p, "%s.getChildAt", path);
    rt_call(c, g_main + OFF_INVOKE_FMT, 5, movie, (uint64_t)(uintptr_t)p, (uint64_t)(uintptr_t)&res, (uint64_t)(uintptr_t)"%d",
            (uint64_t)i);
    object_name(c, &res, name, cap);
    value_release(c, &res);
}

// Depth-first search under path for the clip holding options_main (at most depth levels); 1 and g_base set when found.
static int find_base(Cpu *c, uint64_t movie, const char *path, int depth) {
    char p[512];
    GfxValue v;
    snprintf(p, sizeof p, "%s.options_main", path);
    int ok = get_var(c, movie, p, &v) && (v.type & 0x8f) == 0xa;   // a display object (a TextField answered too)
    value_release(c, &v);
    if (ok) {
        snprintf(g_base, sizeof g_base, "%s", path);
        return 1;
    }
    double n = 0;
    snprintf(p, sizeof p, "%s.numChildren", path);
    if (depth <= 0 || !get_num(c, movie, p, &n)) return 0;
    for (int i = 0; i < (int)n && i < 32; i++) {
        char name[96];
        child_name(c, movie, path, i, name, sizeof name);
        if (!name[0]) continue;
        snprintf(p, sizeof p, "%s.%s", path, name);
        if (find_base(c, movie, p, depth - 1)) return 1;
    }
    return 0;
}

// ---- our page: the game's Audio page with the rows of a category
#define ROW_Y (-56.0)      // the first plank of the page and the step between them (the Audio page: -29 and 122)
#define ROW_STEP 112.0
#define ROW_SCALE 0.92
enum { LABEL_LETTERS = 24, PLANK_LETTERS = 18 };   // what fits above a value plank and on it

// Where the game has the rows.
static const char *const g_moved[2] = {"options_audio.toggle_fxVolume.y", "options_audio.toggle_musicVolume.y"};
static double g_place[2];

static const char *row_path(int i, const char *member) {
    static char p[128];
    snprintf(p, sizeof p, "options_audio.%s.%s", i == 0 ? "toggle_fxVolume" : i == 1 ? "toggle_musicVolume" : g_add->extra[i - 2], member);
    return p;
}

static int rows_shown(void) { return g_add->extra[1][0] ? OPTIONS_ROWS : 2; }

static void fill_row(Cpu *c, uint64_t movie, int i) {
    char label[64], value[64];
    options_row_label(g_cat, i, LABEL_LETTERS, label, sizeof label);
    options_row_value(g_cat, i, PLANK_LETTERS, value, sizeof value);
    set_bool(c, movie, row_path(i, "visible"), i < options_page_rows(g_cat));
    set_text(c, movie, row_path(i, "toggle_Title.text"), label);
    invoke_s(c, movie, row_path(i, "setToggleText"), value);
    invoke_d(c, movie, row_path(i, "setArrowLeftEnabled"), options_row_can_step(g_cat, i, -1));
    invoke_d(c, movie, row_path(i, "setArrowRightEnabled"), options_row_can_step(g_cat, i, +1));
}

static void focus_row(Cpu *c, uint64_t movie) {
    for (int i = 0; i < rows_shown(); i++) invoke_d(c, movie, row_path(i, "setHighlight"), i == g_cursor);
}

// The game's highlight sound: the (stopped) Audio page's step plays it, and moves its own highlight.
static void step_sound(Cpu *c, uint64_t movie, int down) {
    invoke_d(c, movie, down ? "options_audio.nextItem" : "options_audio.prevItem", 0);
}

// A new BaseToggle is the pause menu's own symbol of that name (it loads the Options movie), which has the pictures in
// its arrows 32 units further out: they go where the page's own rows have them.
static void place_arrows(Cpu *c, uint64_t movie, int i) {
    static const char *const arrow[2] = {"arrowLeft.arrowLeft", "arrowRight.arrowRight"};
    for (int k = 0; k < 2; k++) {
        char name[96], member[160];
        double x = 0;
        child_name(c, movie, full(row_path(0, arrow[k])), 0, name, sizeof name);
        snprintf(member, sizeof member, "%s.%s.x", arrow[k], name);
        if (!name[0] || !get_num(c, movie, row_path(0, member), &x)) { rt_log("options: no picture in %s", arrow[k]); continue; }
        child_name(c, movie, full(row_path(i, arrow[k])), 0, name, sizeof name);
        snprintf(member, sizeof member, "%s.%s.x", arrow[k], name);
        set_num(c, movie, row_path(i, member), x);
    }
}

static unsigned g_shown;   // the version of the page (options_pages.h) that the rows show
static void fill_page(Cpu *c, uint64_t movie) {
    g_shown = options_page_version(g_cat);
    int n = options_page_rows(g_cat);
    if (g_cursor >= n) g_cursor = n - 1;
    for (int i = 0; i < rows_shown(); i++) fill_row(c, movie, i);
    focus_row(c, movie);
}

static void open_page(Cpu *c, uint64_t movie) {
    double x = 0;
    invoke0(c, movie, "options_audio.clearScreen");
    for (int i = 0; i < 2; i++) get_num(c, movie, g_moved[i], &g_place[i]);
    get_num(c, movie, "options_audio.toggle_fxVolume.x", &x);
    for (int i = 0; i < 2; i++)
        if (!g_add->extra[i][0] &&
            add_clip(c, movie, "utilities.BaseToggle", "options_audio", g_add->extra[i], sizeof g_add->extra[i]))
            place_arrows(c, movie, i + 2);
    g_cursor = 0;
    set_text(c, movie, "options_audio.txt_title.text", options_page_title(g_cat));
    for (int i = 0; i < rows_shown(); i++) {
        set_num(c, movie, row_path(i, "x"), x);
        set_num(c, movie, row_path(i, "y"), ROW_Y + i * ROW_STEP);
        set_num(c, movie, row_path(i, "scaleX"), ROW_SCALE);
        set_num(c, movie, row_path(i, "scaleY"), ROW_SCALE);
    }
    fill_page(c, movie);
    set_text(c, movie, "options_audio.txt_fx.text", "");
    set_text(c, movie, "options_audio.txt_music.text", "");
    set_bool(c, movie, "options_audio.visible", 1);
}

// The Audio page as the game laid it out (its initMenu writes the texts, not the places).
static void close_page(Cpu *c, uint64_t movie) {
    for (int i = 0; i < 2; i++) set_num(c, movie, g_moved[i], g_place[i]);
    for (int i = 0; i < 2; i++) {
        set_num(c, movie, row_path(i, "scaleX"), 1);
        set_num(c, movie, row_path(i, "scaleY"), 1);
        set_bool(c, movie, row_path(i, "visible"), 1);
    }
    for (int i = 2; i < rows_shown(); i++) set_bool(c, movie, row_path(i, "visible"), 0);
}

// ---- the planks
// The last plank the game shows, -1 when none.
static int last_plank(Cpu *c, uint64_t movie) {
    int last = -1;
    for (int i = 0; i < 5; i++)
        if (i != g_slot && plank_visible(c, movie, i)) last = i;
    return last;
}

// The page as the game has it, or made smaller as a whole for six planks at the game's step. (A plank scaled by itself
// keeps the size of its wood: its symbol has a nine-slice grid.)
static void place_planks(Cpu *c, uint64_t movie, int six) {
    static const double s = 0.80, middle = -28, down = -32;   // the planks' middle; what puts the last one above BACK
    if (!g_add->plank6[0]) return;
    set_num(c, movie, "options_main.scaleX", six ? s : 1);
    set_num(c, movie, "options_main.scaleY", six ? s : 1);
    set_num(c, movie, "options_main.x", g_add->main_at[0] + (six ? middle * (1 - s) : 0));
    set_num(c, movie, "options_main.y", g_add->main_at[1] + (six ? down : 0));
}

// Our plank under the game's last one; 0 when there is no place for it.
static int dress_main(Cpu *c, uint64_t movie) {
    int last = last_plank(c, movie);
    if (last < 0) return 0;
    g_last = last, g_slot = last + 1;
    if (g_slot == 5 && !g_add->plank6[0]) {   // the map: a sixth plank
        get_num(c, movie, "options_main.x", &g_add->main_at[0]);
        get_num(c, movie, "options_main.y", &g_add->main_at[1]);
        if (!add_clip(c, movie, "utilities.Button_square_anim", "options_main", g_add->plank6, sizeof g_add->plank6)) return 0;
        double x = 0, y3 = 0, y4 = 0;
        get_num(c, movie, plank(0, "x"), &x);
        get_num(c, movie, plank(3, "y"), &y3);
        get_num(c, movie, plank(4, "y"), &y4);
        set_num(c, movie, plank(5, "x"), x);
        set_num(c, movie, plank(5, "y"), y4 + (y4 - y3));
    }
    if (g_add->plank6[0]) set_bool(c, movie, plank(5, "visible"), g_slot == 5);
    place_planks(c, movie, g_slot == 5);
    plank_show(c, movie, g_slot, PC_OPTIONS_LABEL);
    plank_state(c, movie, g_slot, "Unpressed");
    return 1;
}

// Our plank is there: put again after the game's initMenu hid it, and when the menu went from a level's planks to the map's.
static int dressed(Cpu *c, uint64_t movie) {
    return (g_slot >= 0 && plank_visible(c, movie, g_slot) && last_plank(c, movie) == g_last) || dress_main(c, movie);
}

static int g_disabled3;   // the map greys its fourth plank for one player
static void dress_categories(Cpu *c, uint64_t movie) {
    set_text(c, movie, "options_main.txt_title.text", PC_OPTIONS_LABEL);
    g_disabled3 = 0;
    get_bool(c, movie, plank(3, "btn_disabled.visible"), &g_disabled3);
    set_bool(c, movie, plank(3, "btn_disabled.visible"), 0);
    place_planks(c, movie, 0);
    for (int i = 0; i < OPTIONS_PAGES; i++) {
        plank_show(c, movie, i, options_page_title(i));
        plank_state(c, movie, i, i == g_cat ? "Highlighted" : "Unpressed");
    }
    for (int i = OPTIONS_PAGES; i < (g_add->plank6[0] ? 6 : 5); i++) set_bool(c, movie, plank(i, "visible"), 0);
}

// The planks as the game's Options_main.initMenu names them: in a level and at the title, or on the map.
static void undress_categories(Cpu *c, uint64_t movie) {
    static const char *const level[5] = {"$_Options_Audio", "$_Options_Controls", "$_Options_PlayModeDetails"};
    static const char *const map[5] = {"$_Options_Audio", "$_Options_Controls", "$_Options_AddDrop", "$_Options_CharSelect",
                                       "$_Options_PlayModeDetails"};
    set_text(c, movie, "options_main.txt_title.text", "$_MenuTitle_Options");
    place_planks(c, movie, g_slot == 5);
    for (int i = 0; i < 5; i++) {
        if (i <= g_last) plank_show(c, movie, i, (g_last == 4 ? map : level)[i]);
        else set_bool(c, movie, plank(i, "visible"), 0);
        plank_state(c, movie, i, "Unpressed");
    }
    set_bool(c, movie, plank(3, "btn_disabled.visible"), g_disabled3);
    plank_show(c, movie, g_slot, PC_OPTIONS_LABEL);
    plank_state(c, movie, g_slot, "Highlighted");
}

// ---- the frame: UserInput of a Scaleform movie (this: CScaleformFlashMovieInstance, x1: IFlashInputProvider)
static int pressed(Cpu *c, uint64_t provider, int key) {
    return (int)(rt_call(c, LD64(LD64(provider)), 2, provider, (uint64_t)key) & 1);
}

// Whether this movie holds the Options screen; it is then the one followed. Several movies ask for input in turn (on the
// map: the map's and the pause menu's), so one without it leaves the followed one alone.
static int options_movie(Cpu *c, uint64_t movie, int everywhere) {
    static struct { uint64_t movie; int calls; } asked[8];
    static int next;
    int k = 0, b;
    while (k < 8 && asked[k].movie != movie) k++;
    if (k == 8) k = next++ % 8, asked[k].movie = movie, asked[k].calls = 0;
    if (asked[k].calls++ % 16 && !(movie == g_movie && g_state != S_NONE)) return 0;
    char was[sizeof g_base];
    memcpy(was, g_base, sizeof was);
    if (!find_base(c, movie, "root.levelMenu.Hscroll.container_options", 2) &&
        !(everywhere && (find_base(c, movie, "root.container_options", 2) || find_base(c, movie, "root", 2)))) {
        if (movie == g_movie) g_base[0] = 0, g_state = S_NONE;
        return 0;
    }
    if (g_trace) rt_log("options: movie %#llx has Options at %s", (unsigned long long)movie, g_base);
    if (movie != g_movie || strcmp(was, g_base)) g_state = S_NONE;
    if (movie != g_movie) {
        static int oldest;
        int a = 0;
        while (a < 4 && g_added[a].movie != movie) a++;
        if (a == 4) a = oldest++ % 4, g_added[a] = (Added){.movie = movie};
        g_add = &g_added[a];
    }
    g_movie = movie, g_slot = -1;
    // a clip loaded anew has none of the added ones
    if (g_add->plank6[0] && !get_bool(c, movie, plank(5, "visible"), &b)) g_add->plank6[0] = 0;
    for (int i = 0; i < 2; i++)
        if (g_add->extra[i][0] && !get_bool(c, movie, row_path(i + 2, "visible"), &b)) g_add->extra[i][0] = 0;
    return 1;
}

// Between the categories and a page the game changes pages by itself; update() goes on when it has. The page that shows
// first is the game's, so it stays unseen until it is ours.
static void open_category(Cpu *c, uint64_t movie) {
    set_num(c, movie, "options_audio.alpha", 0);
    invoke_d(c, movie, "options_main.inputSelect", 0);
    g_wait = 0;
    g_state = S_OPENING;
}

static void leave_category(Cpu *c, uint64_t movie) {
    set_num(c, movie, "options_main.alpha", 0);
    invoke_d(c, movie, "options_audio.inputExit", 0);   // the game's way back, with its sound
    g_state = S_CLOSING;
}

static int user_input(Cpu *c) {
    uint64_t inst = arg_x(c, 0), provider = arg_x(c, 1), movie = INST_MOVIE(inst);
    if (!movie) return 0;
    int main_vis = 0, audio_vis = 0;
    if (movie != g_movie || !g_base[0] || !get_bool(c, movie, "options_main.visible", &main_vis)) {
        if (!options_movie(c, movie, 1)) return 0;
    }
    if (g_trace && LD32(provider + 8) == K_A && LD32(provider + 12) == 0) {
        static int dumps;
        if (dumps++ < 3) {
            dump_tree(c, movie, "root.levelMenu.Hscroll.container_options", 4);
            static const char *const probe[] = {"root.levelMenu.Hscroll.container_options.content",
                                                "root.levelMenu.Hscroll.container_options.content.options_main",
                                                "root.levelMenu.Hscroll.container_options.content.options_main.visible"};
            for (size_t i = 0; i < sizeof probe / sizeof *probe; i++) {
                GfxValue v;
                int ok = get_var(c, movie, probe[i], &v);
                rt_log("options: GetVariable(%s) = %d type %#x", probe[i], ok, v.type);
                value_release(c, &v);
            }
        }
    }
    if (g_trace) {
        static uint64_t seen[16];
        static int nseen;
        int k = 0;
        while (k < nseen && seen[k] != movie) k++;
        if (k == nseen && nseen < 16) {
            seen[nseen++] = movie;
            static const char *const probe[] = {"options_main", "root.options_main", "_root.options_main", "root", "stage",
                                                "options_main.visible"};
            for (size_t i = 0; i < sizeof probe / sizeof *probe; i++) {
                GfxValue v;
                int ok = get_var(c, movie, probe[i], &v);
                rt_log("options: movie %#llx GetVariable(%s) = %d type %#x", (unsigned long long)movie, probe[i], ok, v.type);
                value_release(c, &v);
            }
            dump_tree(c, movie, "root", 1);
        }
    }
    if (!get_bool(c, movie, "options_main.visible", &main_vis)) { g_state = S_NONE; return 0; }
    get_bool(c, movie, "options_audio.visible", &audio_vis);
    if (g_trace) {
        char l[3][32];
        for (int i = 0; i < 3; i++) {
            char p[64];
            snprintf(p, sizeof p, "options_main.btn%d.currentLabel", i);
            if (!get_str(c, movie, p, l[i], sizeof l[i])) snprintf(l[i], sizeof l[i], "?");
        }
        rt_log("options: input cmd %u/%u state %d main %d audio %d planks %d%d%d%d%d labels %s %s %s", LD32(provider + 8),
               LD32(provider + 12), g_state, main_vis, audio_vis, plank_visible(c, movie, 0), plank_visible(c, movie, 1),
               plank_visible(c, movie, 2), plank_visible(c, movie, 3), plank_visible(c, movie, 4), l[0], l[1], l[2]);
    }
    switch (g_state) {
    case S_NONE: {
        if (!main_vis) return 0;
        if (!dressed(c, movie)) return 0;
        int down = pressed(c, provider, K_DOWN) && plank_highlighted(c, movie, g_last);
        int up = !down && pressed(c, provider, K_UP) && plank_highlighted(c, movie, 0);
        if (!down && !up) return 0;
        plank_state(c, movie, up ? 0 : g_last, "Unpressed");
        plank_state(c, movie, g_slot, "Highlighted");
        step_sound(c, movie, down);
        g_first = up;
        g_state = S_PLANK;
        return 1;
    }
    case S_PLANK:
        if (!main_vis) { g_state = S_NONE; return 0; }
        if (pressed(c, provider, K_UP) || pressed(c, provider, K_DOWN)) {
            int down = pressed(c, provider, K_DOWN);
            plank_state(c, movie, g_slot, "Unpressed");
            if (down == g_first) {   // the game's selection is where the focus goes
                plank_state(c, movie, down ? 0 : g_last, "Highlighted");
                step_sound(c, movie, down);
            } else   // it stands at the other end: its own step wraps round to it
                invoke_d(c, movie, down ? "options_main.nextItem" : "options_main.prevItem", 0);
            g_state = S_NONE;
        } else if (pressed(c, provider, K_A)) {
            plank_state(c, movie, g_slot, "Unpressed");
            if (!g_first) invoke_d(c, movie, "options_main.nextItem", 0);   // on its first plank, Audio: a category opens through it
            else step_sound(c, movie, 1);
            g_first = 1, g_cat = 0;
            dress_categories(c, movie);
            g_state = S_CATEGORIES;
        } else if (pressed(c, provider, K_B)) {   // the game's own way out
            g_state = S_NONE;
            return 0;
        }
        return 1;
    case S_CATEGORIES:
        if (!main_vis) { g_state = S_NONE; return 0; }
        if (pressed(c, provider, K_UP) || pressed(c, provider, K_DOWN)) {
            int down = pressed(c, provider, K_DOWN);
            plank_state(c, movie, g_cat, "Unpressed");
            g_cat = (g_cat + (down ? 1 : OPTIONS_PAGES - 1)) % OPTIONS_PAGES;
            plank_state(c, movie, g_cat, "Highlighted");
            step_sound(c, movie, down);
        } else if (pressed(c, provider, K_A)) {
            open_category(c, movie);
        } else if (pressed(c, provider, K_B)) {
            undress_categories(c, movie);
            step_sound(c, movie, 0);
            g_state = S_PLANK;
        }
        return 1;
    case S_OPENING:
    case S_CLOSING: return 1;   // update()
    case S_PAGE: {
        if (!audio_vis) {
            close_page(c, movie);
            g_state = S_NONE;
            return 0;
        }
        int left = pressed(c, provider, K_LEFT), n = options_page_rows(g_cat);
        if (n > rows_shown()) n = rows_shown();
        if (pressed(c, provider, K_UP) || pressed(c, provider, K_DOWN)) {
            int down = pressed(c, provider, K_DOWN);
            g_cursor = (g_cursor + (down ? 1 : n - 1)) % n;
            step_sound(c, movie, down);
            focus_row(c, movie);
        } else if (left || pressed(c, provider, K_RIGHT)) {
            if (options_row_step(g_cat, g_cursor, left ? -1 : 1)) {
                step_sound(c, movie, !left);
                fill_row(c, movie, g_cursor);
                focus_row(c, movie);
            }
        } else if (pressed(c, provider, K_B)) {
            leave_category(c, movie);
        }
        return 1;
    }
    }
    return 0;
}

// ---- CB_OPTIONS_TOUR (options_tour.h): the pause menu's movie, at the title or wherever it is up, shows its Options.
static void tour(Cpu *c, uint64_t movie) {
    static enum { T_SHOW, T_LEVEL, T_MAP, T_CATEGORIES, T_PAGE, T_END } step;
    static const char *const names[OPTIONS_PAGES] = {"page-1", "page-2", "page-3", "page-4", "page-5"};
    char label[64];
    switch (step) {
    case T_SHOW:   // what PauseMenu.EnterMapOptions does: the sheet slides in with the Options on it
        set_bool(c, movie, "root.visible", 1);
        set_bool(c, movie, "root.levelMenu.visible", 1);
        invoke_s(c, movie, "root.setMenu", "OPTIONS");
        invoke_s(c, movie, "root.levelMenu.gotoAndPlay", "enterScroll");
        step = T_LEVEL;
        return;
    case T_LEVEL:
        if (!get_str(c, movie, "root.levelMenu.currentLabel", label, sizeof label)) return;
        if (!strcmp(label, "default")) step = T_SHOW;   // the game's ResetPauseMenu put the sheet away
        if (strcmp(label, "scrollOn") || g_slot < 0) return;
        if (!options_tour_shot("options")) return;
        plank_show(c, movie, 2, "$_Options_AddDrop");   // the planks initMenu shows on the map
        plank_show(c, movie, 3, "$_Options_CharSelect");
        plank_show(c, movie, 4, "$_Options_PlayModeDetails");
        step = T_MAP;
        return;
    case T_MAP:
        if (g_slot != 5 || !options_tour_shot("options-map")) return;
        g_first = 1, g_cat = 0;
        dress_categories(c, movie);
        g_state = S_CATEGORIES;
        step = T_CATEGORIES;
        return;
    case T_CATEGORIES:
        if (g_state != S_CATEGORIES || (!g_cat && !options_tour_shot("categories"))) return;
        open_category(c, movie);
        step = T_PAGE;
        return;
    case T_PAGE:
        if (g_state != S_PAGE || !options_tour_shot(names[g_cat])) return;
        if (g_cat + 1 < OPTIONS_PAGES) {
            leave_category(c, movie);
            g_cat++;
            step = T_CATEGORIES;
        } else
            options_tour_end(), step = T_END;
        return;
    case T_END: return;
    }
}

// Update of a movie, each frame: the game asks for input only when a button is pressed, and what shows has to follow the
// game's pages without one.
static int update(Cpu *c) {
    uint64_t movie = INST_MOVIE(arg_x(c, 0));
    int main_vis = 0, audio_vis = 0;
    if (!movie || (movie != g_movie && g_state != S_NONE)) return 0;
    if ((movie != g_movie || !g_base[0]) && !options_movie(c, movie, 0)) return 0;
    get_bool(c, movie, "options_main.visible", &main_vis);
    switch (g_state) {
    case S_NONE:
        if (main_vis) dressed(c, movie);
        break;
    case S_OPENING:
        get_bool(c, movie, "options_audio.visible", &audio_vis);
        if (audio_vis) {
            open_page(c, movie);
            set_num(c, movie, "options_audio.alpha", 1);
            g_state = S_PAGE;
        } else if (++g_wait > 120) {
            rt_log("options: the Audio page did not open");
            set_num(c, movie, "options_audio.alpha", 1);
            undress_categories(c, movie);
            g_state = S_PLANK;
        }
        break;
    case S_PAGE:
        if (g_shown != options_page_version(g_cat)) fill_page(c, movie);
        break;
    case S_CLOSING:
        if (!main_vis) break;
        close_page(c, movie);
        dress_categories(c, movie);
        set_num(c, movie, "options_main.alpha", 1);
        g_state = S_CATEGORIES;
        break;
    default: break;
    }
    if (options_tour()) tour(c, movie);
    return 0;
}

// The calls into the movie above (rt_call) leave the argument and scratch registers changed: when the game's function
// runs after them it must find its own arguments and the rest as they were.
static int hook_movie(Cpu *c, void *each_frame) {
    uint64_t x[31], sp = c->sp;
    __uint128_t v[32];
    memcpy(x, c->x, sizeof x), memcpy(v, c->v, sizeof v);
    int skip = each_frame ? update(c) : user_input(c);
    memcpy(c->x, x, sizeof x), memcpy(c->v, v, sizeof v);
    c->sp = sp;
    return skip;   // skipped: neither function returns anything
}

void dktf_options_init(uint64_t main_base) {
    const char *e = getenv("CB_NATIVE_OPTIONS");
    g_trace = getenv("CB_NATIVE_OPTIONS_TRACE") != NULL;
    if ((e && !strcmp(e, "0")) || settings_game() != SETTINGS_GAME_DKCTF) return;
    g_main = main_base;
    g_create_object = ldr_symbol("_ZN9Scaleform3GFx5Movie12CreateObjectEPNS0_5ValueEPKcPKS2_j");
    g_invoke_args = ldr_symbol("_ZN9Scaleform3GFx5Movie6InvokeEPKcPNS0_5ValueEPKS4_j");
    uint64_t update_fn = ldr_symbol("_ZN28CScaleformFlashMovieInstance6UpdateEf");
    if (!g_create_object || !g_invoke_args || !update_fn) {
        rt_log("options: main has no Movie::CreateObject, Movie::Invoke or Update; the game's Options screen stays as it is");
        return;
    }
    rt_entry_hook_set(g_main + OFF_USER_INPUT, hook_movie, NULL);
    rt_entry_hook_set(update_fn, hook_movie, (void *)1);
    rt_log("options: PC OPTIONS in the game's Options screen");
}
