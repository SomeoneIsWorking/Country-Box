// Country-Box: the choice of Cranky (dkcr_cranky.h). The game's own menus were written for him: the character screen gets him as
// one more entry, the island map's switch goes Diddy, Dixie, Cranky, and the head icons have his cases. The save file keeps
// Dixie; the setting CRANKY tells which of the two she is.
#include <string.h>

#include "cfg.h"
#include "dkcr_cranky.h"
#include "dkcr_offsets.h"
#include "dkcr_unity.h"

#define SETTING "MP4_CRANKY"
// ChooseCharacterMenuController, ChooseCharacterWidgetController
#define MENU_WIDGET 0x28
#define WIDGET_ICON 0x30
#define WIDGET_NAME 0x38
#define WIDGET_OPTIONS 0x48   // List<ECharacterType>
#define WIDGET_CURRENT 0x68
// WorldMapCharacterSwapper: its button shows who comes next
#define SWAPPER_ICON 0x28
#define SWAPPER_SWITCH 0xb   // the event of its button
// CharacterTypeSetter
#define ICON_IMAGE 0x20
// SecondCharacterHealthPanelSetter
#define HEALTH_CRANKY 0x40
#define HEALTH_CRANKY_EMPTY 0x48

static uint64_t g_main;
static __thread int g_inside;
static uint64_t g_face;   // the game's picture of his head, a Sprite

static uint64_t second_kong(void) {   // where the game keeps the second Kong's type
    const DkcrOff *o = dkcr_off();
    uint64_t at = LD64(g_main + o->off_globals_class);
    const uint64_t path[] = {0xb8, o->globals_game_state, 0xb8};   // static fields, the game state, its character types
    for (size_t i = 0; unity_ok(at) && i < sizeof path / sizeof *path; i++) at = LD64(at + path[i]);
    return unity_ok(at) ? at + 0x24 : 0;
}

static int wanted(void) {
    const char *v = cfg_get(SETTING);
    return v && *v == '1';
}

int cranky_chosen(void) {
    uint64_t kong = wanted() ? second_kong() : 0;
    return kong && LD32(kong) == KONG_DIXIE;
}

static void choose(int on) {
    if (on == wanted()) return;
    cfg_set(SETTING, on ? "1" : "0");
    cfg_save();
}

// The game's function this hook stands in front of.
static void original(Cpu *c, uint64_t off, uint64_t self, uint64_t arg) {
    g_inside++;
    unity_call(c, off, 1, self, arg, 0);
    g_inside--;
}

// The title's menus have the picture loaded; from then on it is kept.
static uint64_t face(Cpu *c, uint64_t any_sprite) {
    if (unity_alive(g_face)) return g_face;
    uint64_t type = unity_type_named(c, any_sprite, "Sprite"), all = type ? unity_call(c, dkcr_off()->fn_find_all, 1, type, 0, 0) : 0;
    char name[64];
    for (uint32_t i = 0, n = unity_ok(all) ? LD32(all + ARRAY_LEN) : 0; i < n; i++) {
        uint64_t s = LD64(all + ARRAY_DATA + 8 * i);
        if (!unity_alive(s)) continue;
        unity_text(unity_call(c, dkcr_off()->fn_get_name, 0, s, 0, 0), name, sizeof name);
        if (strncmp(name, "cranky_head_", 12)) continue;
        unity_keep(c, s);
        unity_call(c, dkcr_off()->fn_set_hide_flags, 1, s, 32, 0);   // DontUnloadUnusedAsset
        return g_face = s;
    }
    return 0;
}

// The images that show his head, and the scale each had before.
static struct { uint64_t image; float scale[4]; } g_faced[8];
static unsigned g_faced_next;

static void show_face(Cpu *c, uint64_t image) {
    const DkcrOff *o = dkcr_off();
    uint64_t was = unity_ok(image) ? unity_call(c, o->fn_image_sprite, 0, image, 0, 0) : 0, s = face(c, was);
    if (!s || s == was) return;
    // the game's round icons lie in a wide empty border, his head has none
    float rect[4], border[4], scale[4], t = 1;
    unity_get(c, o->fn_sprite_rect, was, rect);
    unity_get(c, o->fn_sprite_padding, was, border);
    if (rect[2] > 0) t = (rect[2] - border[0] - border[2]) / rect[2];
    uint64_t at = unity_transform(c, image);
    unsigned slot = g_faced_next++ % (sizeof g_faced / sizeof *g_faced);
    unity_get(c, o->fn_local_scale, at, scale);
    g_faced[slot].image = image;
    memcpy(g_faced[slot].scale, scale, sizeof scale);
    unity_set(c, o->fn_set_local_scale, at, (const float[4]){scale[0] * t, scale[1] * t, scale[2], 0});
    unity_call(c, o->fn_set_image_sprite, 1, image, s, 0);
}

static void before_other_face(Cpu *c, uint64_t image) {
    for (size_t i = 0; image && i < sizeof g_faced / sizeof *g_faced; i++) {
        if (g_faced[i].image != image) continue;
        unity_set(c, dkcr_off()->fn_set_local_scale, unity_transform(c, image), g_faced[i].scale);
        g_faced[i].image = 0;
    }
}

// ---- the character screen
static int option_of(uint64_t list, uint32_t kong, int last) {
    int at = -1, n = (int)LD32(list + LIST_SIZE);
    for (int i = 0; i < n && (at < 0 || last); i++)
        if (LD32(LD64(list + LIST_ITEMS) + ARRAY_DATA + 4 * (uint64_t)i) == kong) at = i;
    return at;
}

// Cranky's place among the options: a second Dixie at their end, added when it is missing; -1 where Dixie cannot be chosen.
static int cranky_option(Cpu *c, uint64_t widget) {
    uint64_t list = LD64(widget + WIDGET_OPTIONS), items = unity_ok(list) ? LD64(list + LIST_ITEMS) : 0;
    if (!items) return -1;
    int dixie = option_of(list, KONG_DIXIE, 0), last = option_of(list, KONG_DIXIE, 1);
    if (dixie < 0 || last != dixie) return last;
    uint32_t n = LD32(list + LIST_SIZE);
    uint64_t more = unity_array(c, unity_type(c, LD64(LD64(items) + CLASS_ELEMENT)), n + 1);
    if (!more) return -1;
    unity_call(c, dkcr_off()->fn_array_copy, 3, items, more, n);
    ST32(more + ARRAY_DATA + 4 * (uint64_t)n, KONG_DIXIE);
    unity_store(list + LIST_ITEMS, more);
    ST32(list + LIST_SIZE, n + 1);
    return (int)n;
}

static int hook_widget(Cpu *c, void *arg) {   // SetCharacter(option)
    (void)arg;
    if (g_inside) return 0;
    Cpu entry = *c;
    uint64_t widget = c->x[0];
    int option = (int)c->x[1], cranky = cranky_option(c, widget);
    before_other_face(c, LD64(widget + WIDGET_ICON));
    if (cranky < 0 || option != cranky) return *c = entry, 0;
    original(c, dkcr_off()->widget_set_character, widget, (uint64_t)option_of(LD64(widget + WIDGET_OPTIONS), KONG_DIXIE, 0));
    show_face(c, LD64(widget + WIDGET_ICON));
    unity_set_label(c, LD64(widget + WIDGET_NAME), "CRANKY KONG");
    return 1;
}

static int hook_show_second(Cpu *c, void *arg) {
    (void)arg;
    if (g_inside) return 0;
    uint64_t menu = c->x[0], widget = LD64(menu + MENU_WIDGET);
    original(c, dkcr_off()->chooser_show_second, menu, 0);
    int cranky = cranky_option(c, widget);
    if (cranky < 0 || !cranky_chosen()) return 1;
    ST32(widget + WIDGET_CURRENT, (uint32_t)cranky);
    unity_call(c, dkcr_off()->widget_set_character, 1, widget, (uint64_t)cranky, 0);
    return 1;
}

static int hook_accept(Cpu *c, void *arg) {
    (void)arg;
    Cpu entry = *c;
    uint64_t widget = LD64(c->x[0] + MENU_WIDGET);
    int cranky = cranky_option(c, widget);
    choose(cranky >= 0 && (int)LD32(widget + WIDGET_CURRENT) == cranky);
    *c = entry;
    return 0;
}

// ---- the island map's switch
static void swapper_next(Cpu *c, uint64_t self) {
    uint64_t kong = second_kong();
    if (kong && LD32(kong) == KONG_DIXIE && !wanted()) show_face(c, LD64(self + SWAPPER_ICON));
}

static int hook_swapper_shown(Cpu *c, void *arg) {   // the function at main+arg, which sets the button's picture
    if (g_inside) return 0;
    uint64_t self = c->x[0];
    original(c, (uint64_t)(uintptr_t)arg, self, 0);
    before_other_face(c, LD64(self + SWAPPER_ICON));
    swapper_next(c, self);
    return 1;
}

static int hook_swapper_event(Cpu *c, void *arg) {
    (void)arg;
    uint64_t self = c->x[0], event = c->x[1], kong = second_kong();
    if (g_inside || !kong || (uint32_t)event != SWAPPER_SWITCH) return 0;
    uint32_t was = LD32(kong);
    int to_cranky = was == KONG_DIXIE && !wanted();
    if (to_cranky) ST32(kong, KONG_DIDDY);   // the game's step from Diddy to Dixie
    uint32_t from = LD32(kong);
    original(c, dkcr_off()->swapper_event, self, event);
    if (LD32(kong) == from) return ST32(kong, was), 1;   // the map was not ready for it
    before_other_face(c, LD64(self + SWAPPER_ICON));
    choose(to_cranky);
    swapper_next(c, self);
    return 1;
}

// ---- the head icons
static int hook_icon(Cpu *c, void *arg) {   // CharacterTypeSetter.SetForSecondaryCharacter(kong)
    (void)arg;
    if (g_inside) return 0;
    uint64_t self = c->x[0], kong = c->x[1], image = LD64(self + ICON_IMAGE);
    before_other_face(c, image);
    original(c, dkcr_off()->icon_set_second, self, kong);
    if ((uint32_t)kong == KONG_DIXIE && cranky_chosen()) show_face(c, image);
    return 1;
}

static int hook_health(Cpu *c, void *arg) {   // SecondCharacterHealthPanelSetter.SetForSecondaryCharacter(kong)
    (void)arg;
    if ((uint32_t)c->x[1] != KONG_DIXIE || !cranky_chosen()) return 0;
    Cpu entry = *c;
    uint64_t self = c->x[0];
    const uint32_t heads[] = {HEALTH_CRANKY, HEALTH_CRANKY_EMPTY};
    int have = 1;
    for (int i = 0; i < 2; i++) {
        if (unity_alive(LD64(self + heads[i]))) continue;
        uint64_t s = face(c, LD64(self + heads[i] - 0x10));   // Dixie's
        if (s) unity_store(self + heads[i], s);
        else have = 0;
    }
    *c = entry;
    if (have) c->x[1] = KONG_CRANKY;
    return 0;
}

void dkcr_cranky_init(uint64_t main_base) {
    const DkcrOff *o = dkcr_off();
    g_main = main_base;
    if (!o->model_awake) return;
    cranky_model_init(main_base);
    rt_entry_hook_set(g_main + o->widget_set_character, hook_widget, NULL);
    rt_entry_hook_set(g_main + o->chooser_show_second, hook_show_second, NULL);
    rt_entry_hook_set(g_main + o->chooser_start, hook_accept, NULL);
    rt_entry_hook_set(g_main + o->chooser_map_accept, hook_accept, NULL);
    rt_entry_hook_set(g_main + o->swapper_activate, hook_swapper_shown, (void *)(uintptr_t)o->swapper_activate);
    rt_entry_hook_set(g_main + o->swapper_fix, hook_swapper_shown, (void *)(uintptr_t)o->swapper_fix);
    rt_entry_hook_set(g_main + o->swapper_event, hook_swapper_event, NULL);
    rt_entry_hook_set(g_main + o->icon_set_second, hook_icon, NULL);
    rt_entry_hook_set(g_main + o->health_set_second, hook_health, NULL);
}
