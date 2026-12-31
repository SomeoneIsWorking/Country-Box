// Country-Box: the choice of the second Kong (dkcr_second_kong.h). The game's own menus were written for Cranky too: the character
// screen gets the others as more entries, the island map's switch goes through all of them, and the head icons take any picture.
// The save file keeps Dixie; the setting SECOND_KONG tells who she is.
#include <string.h>

#include "cfg.h"
#include "dkcr_offsets.h"
#include "dkcr_second_kong.h"
#include "dkcr_unity.h"

#define SETTING "MP4_SECOND_KONG"
// ChooseCharacterMenuController, ChooseCharacterWidgetController
#define MENU_WIDGET 0x28
#define WIDGET_ICON 0x30
#define WIDGET_NAME 0x38
#define WIDGET_OPTIONS 0x48   // List<ECharacterType>
#define WIDGET_CURRENT 0x68
// WorldMapCharacterSwapper: its button shows who comes next
#define SWAPPER_ICON 0x28
#define SWAPPER_SWITCH 0xb   // the event of its button
// KONGPlayer
#define PLAYER_ACTOR 0x40
#define ACTOR_KONG 0x18   // ECharacterType
#define PLAYER_MOUNT 0x1c0
// CharacterTypeSetter
#define ICON_IMAGE 0x20
// SecondCharacterHealthPanelSetter
#define HEALTH_CRANKY 0x40
#define HEALTH_CRANKY_EMPTY 0x48
#define HEALTH_PANEL 0x50
// the panel's two pictures
#define PANEL_HEAD 0x90
#define PANEL_HEAD_EMPTY 0xa0

static uint64_t g_main;
static __thread int g_inside;
static uint64_t g_face;   // the game's picture of Cranky's head, a Sprite

static uint64_t kong_type(void) {   // where the game keeps the second Kong's type
    const DkcrOff *o = dkcr_off();
    uint64_t at = LD64(g_main + o->off_globals_class);
    const uint64_t path[] = {0xb8, o->globals_game_state, 0xb8};   // static fields, the game state, its character types
    for (size_t i = 0; unity_ok(at) && i < sizeof path / sizeof *path; i++) at = LD64(at + path[i]);
    return unity_ok(at) ? at + 0x24 : 0;
}

static const struct { const char *setting, *name; } kongs[SECOND_KONGS] = {
    [DIXIE_HERSELF] = {"", NULL}, [CRANKY] = {"cranky", "CRANKY KONG"}, [FUNKY] = {"funky", "FUNKY KONG"},
};

static int offered(int kong) { return kong != FUNKY || funky_ready(); }

// The Kong the setting names, as far as it is offered.
static int wanted(void) {
    const char *v = cfg_get(SETTING);
    for (int k = 1; v && k < SECOND_KONGS; k++)
        if (!strcmp(v, kongs[k].setting) && offered(k)) return k;
    return DIXIE_HERSELF;
}

static int next_of(int kong) {   // 0 after the last
    while (++kong < SECOND_KONGS)
        if (offered(kong)) return kong;
    return DIXIE_HERSELF;
}

SecondKong second_kong(void) {
    int k = wanted();
    uint64_t kong = k ? kong_type() : 0;
    return kong && LD32(kong) == KONG_DIXIE ? (SecondKong)k : DIXIE_HERSELF;
}

static uint64_t kong_of(uint64_t player) {
    uint64_t actor = unity_ok(player) ? LD64(player + PLAYER_ACTOR) : 0;
    return unity_ok(actor) ? actor + ACTOR_KONG : 0;
}

uint64_t second_kong_with(Cpu *c, uint64_t player, int *himself) {
    uint64_t kong = kong_of(player), mount = kong ? LD64(player + PLAYER_MOUNT) : 0;
    *himself = kong && LD32(kong) == KONG_DIXIE;
    if (!*himself) kong = mount ? kong_of(unity_call(c, dkcr_off()->mount_rider, 1, mount, KONG_DIXIE, 0)) : 0;
    return kong && LD32(kong) == KONG_DIXIE ? kong : 0;
}

static void choose(int kong) {
    if (kong == wanted()) return;
    cfg_set(SETTING, kongs[kong].setting);
    cfg_save();
}

// The game's function this hook stands in front of.
static void original(Cpu *c, uint64_t off, uint64_t self, uint64_t arg) {
    g_inside++;
    unity_call(c, off, 1, self, arg, 0);
    g_inside--;
}

// The title's menus have the picture loaded; from then on it is kept.
static uint64_t cranky_face(Cpu *c, uint64_t any_sprite) {
    if (unity_alive(g_face)) return g_face;
    uint64_t type = unity_type_named(c, any_sprite, "Sprite"), all = type ? unity_call(c, dkcr_off()->fn_find_all, 1, type, 0, 0) : 0;
    char name[64];
    for (uint32_t i = 0, n = unity_ok(all) ? LD32(all + ARRAY_LEN) : 0; i < n; i++) {
        uint64_t s = LD64(all + ARRAY_DATA + 8 * i);
        if (!unity_alive(s)) continue;
        unity_text(unity_call(c, dkcr_off()->fn_get_name, 0, s, 0, 0), name, sizeof name);
        if (strncmp(name, "cranky_head_", 12)) continue;
        unity_keep_asset(c, s);
        return g_face = s;
    }
    return 0;
}

static uint64_t face(Cpu *c, int kong, uint64_t any_sprite) { return kong == FUNKY ? funky_face(c) : cranky_face(c, any_sprite); }

// The images that show such a head, and the scale each had before.
static struct { uint64_t image; float scale[4]; } g_faced[8];
static unsigned g_faced_next;

static void show_face(Cpu *c, int kong, uint64_t image) {
    const DkcrOff *o = dkcr_off();
    uint64_t was = unity_ok(image) ? unity_call(c, o->fn_image_sprite, 0, image, 0, 0) : 0, s = face(c, kong, was);
    if (!s || s == was) return;
    // the game's round icons lie in a wide empty border, these heads have none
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
static int is_dixie(uint64_t list, int i) { return LD32(LD64(list + LIST_ITEMS) + ARRAY_DATA + 4 * (uint64_t)i) == KONG_DIXIE; }

// The option that stands for the Kong: each is one more Dixie, in their order. -1: none.
static int option_of(uint64_t list, int kong) {
    int at = DIXIE_HERSELF;
    for (int i = 0, n = (int)LD32(list + LIST_SIZE); i < n; i++) {
        if (!is_dixie(list, i)) continue;
        if (at == kong) return i;
        if (!(at = next_of(at))) break;
    }
    return -1;
}
static int kong_at(uint64_t list, int option) {
    for (int k = next_of(DIXIE_HERSELF); k; k = next_of(k))
        if (option_of(list, k) == option) return k;
    return DIXIE_HERSELF;
}

// The widget's options with every offered Kong among them; 0 where Dixie cannot be chosen.
static uint64_t options(Cpu *c, uint64_t widget) {
    uint64_t list = LD64(widget + WIDGET_OPTIONS), items = unity_ok(list) ? LD64(list + LIST_ITEMS) : 0;
    if (!items || option_of(list, DIXIE_HERSELF) < 0) return 0;
    uint32_t missing = 0, n = LD32(list + LIST_SIZE);
    for (int k = next_of(DIXIE_HERSELF); k; k = next_of(k)) missing += option_of(list, k) < 0;
    if (!missing) return list;
    uint64_t more = unity_array(c, unity_type(c, LD64(LD64(items) + CLASS_ELEMENT)), n + missing);
    if (!more) return 0;
    unity_call(c, dkcr_off()->fn_array_copy, 3, items, more, n);
    for (uint32_t i = 0; i < missing; i++) ST32(more + ARRAY_DATA + 4 * (uint64_t)(n + i), KONG_DIXIE);
    unity_store(list + LIST_ITEMS, more);
    ST32(list + LIST_SIZE, n + missing);
    return list;
}

static int hook_widget(Cpu *c, void *arg) {   // SetCharacter(option)
    (void)arg;
    if (g_inside) return 0;
    Cpu entry = *c;
    uint64_t widget = c->x[0], list = options(c, widget);
    int kong = list ? kong_at(list, (int)entry.x[1]) : DIXIE_HERSELF;
    before_other_face(c, LD64(widget + WIDGET_ICON));
    if (!kong) return *c = entry, 0;
    original(c, dkcr_off()->widget_set_character, widget, (uint64_t)option_of(list, DIXIE_HERSELF));
    show_face(c, kong, LD64(widget + WIDGET_ICON));
    unity_set_label(c, LD64(widget + WIDGET_NAME), kongs[kong].name);
    return 1;
}

static int hook_show_second(Cpu *c, void *arg) {
    (void)arg;
    if (g_inside) return 0;
    uint64_t menu = c->x[0], widget = LD64(menu + MENU_WIDGET);
    original(c, dkcr_off()->chooser_show_second, menu, 0);
    uint64_t list = options(c, widget);
    if (!list || !second_kong()) return 1;
    int option = option_of(list, second_kong());
    ST32(widget + WIDGET_CURRENT, (uint32_t)option);
    unity_call(c, dkcr_off()->widget_set_character, 1, widget, (uint64_t)option, 0);
    return 1;
}

static int hook_accept(Cpu *c, void *arg) {
    (void)arg;
    Cpu entry = *c;
    uint64_t widget = LD64(c->x[0] + MENU_WIDGET), list = options(c, widget);
    choose(list ? kong_at(list, (int)LD32(widget + WIDGET_CURRENT)) : DIXIE_HERSELF);
    *c = entry;
    return 0;
}

// ---- the island map's switch
static void swapper_next(Cpu *c, uint64_t self) {
    uint64_t kong = kong_type();
    int next = kong && LD32(kong) == KONG_DIXIE ? next_of(wanted()) : DIXIE_HERSELF;
    if (next) show_face(c, next, LD64(self + SWAPPER_ICON));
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
    uint64_t self = c->x[0], event = c->x[1], kong = kong_type();
    if (g_inside || !kong || (uint32_t)event != SWAPPER_SWITCH) return 0;
    uint32_t was = LD32(kong);
    int next = was == KONG_DIXIE ? next_of(wanted()) : DIXIE_HERSELF;
    if (next) ST32(kong, KONG_DIDDY);   // the game's step from Diddy to Dixie
    uint32_t from = LD32(kong);
    original(c, dkcr_off()->swapper_event, self, event);
    if (LD32(kong) == from) return ST32(kong, was), 1;   // the map was not ready for it
    before_other_face(c, LD64(self + SWAPPER_ICON));
    choose(next);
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
    if ((uint32_t)kong == KONG_DIXIE && second_kong()) show_face(c, second_kong(), image);
    return 1;
}

static int hook_health(Cpu *c, void *arg) {   // SecondCharacterHealthPanelSetter.SetForSecondaryCharacter(kong)
    (void)arg;
    int kong = second_kong();
    if (g_inside || (uint32_t)c->x[1] != KONG_DIXIE || !kong) return 0;
    uint64_t self = c->x[0];
    if (kong == CRANKY && unity_alive(LD64(self + HEALTH_CRANKY)) && unity_alive(LD64(self + HEALTH_CRANKY_EMPTY))) return c->x[1] = KONG_CRANKY, 0;
    original(c, dkcr_off()->health_set_second, self, KONG_DIXIE);
    uint64_t panel = LD64(self + HEALTH_PANEL), s = unity_ok(panel) ? face(c, kong, LD64(panel + PANEL_HEAD)) : 0;
    if (s) unity_store(panel + PANEL_HEAD, s), unity_store(panel + PANEL_HEAD_EMPTY, s);
    return 1;
}

// ---- the models
static int hook_model(Cpu *c, void *arg) {   // every model of a scene
    (void)arg;
    Cpu entry = *c;
    uint64_t t = unity_transform(c, entry.x[0]), body = unity_alive(t) ? unity_find(c, t, "f") : 0;
    if (unity_alive(body)) cranky_meet(c, body), dixie_meet(c, body);
    *c = entry;
    return 0;
}

static int hook_update(Cpu *c, void *arg) {   // once a frame
    (void)arg;
    Cpu entry = *c;
    cranky_frame(c);
    funky_frame(c);
    dixie_frame(c, second_kong() == FUNKY ? funky_body() : cranky_body());
    *c = entry;
    return 0;
}

void dkcr_second_kong_init(uint64_t main_base) {
    const DkcrOff *o = dkcr_off();
    g_main = main_base;
    if (!o->model_awake) return;
    cranky_init(main_base);
    funky_init(main_base);
    rt_entry_hook_set(g_main + o->model_awake, hook_model, NULL);
    rt_entry_hook_set(g_main + o->main_update, hook_update, NULL);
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
