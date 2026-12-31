// Country-Box: the PC settings inside Donkey Kong Country Returns HD's own Options screen. The game's Options planks
// stay as they are; one more plank (PC_OPTIONS_LABEL) is a clone of the game's last plank, made at run time from the
// player's copy (nothing of the game ships with us), and it opens our pages, made the same way. Every row reads and
// writes the settings model (settings.c), the same as the overlay menu and the launcher.
//
// How the game builds its Options (measured from main's IL2CPP code; offsets main+, version 1.0.0): one class,
// OptionsUIController, serves the title, the pause menu and the island map. Its Initialize (main+0x294ff90) runs when
// the screen's scene loads; its m_optionsPanel (UINavPanel, +0x28) holds the planks as UIButton[] _buttons (+0xB0)
// whose clicks are UnityEvents of the prefab calling the controller (ActivateAudioPanel, ActivateControlsPanel,
// ActivateRumblePanel). A plank's label is a LocalizationTarget in its children: SetLocalizationKey(hash) shows the
// game's text, SetNonTranslationText(string) shows ours.
//
//   CB_NATIVE_OPTIONS=0   leaves the game's Options screen as it is
//   CB_NATIVE_OPTIONS=log only log what the Options screen holds
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dkcr_offsets.h"
#include "dkcr_unity.h"
#include "host.h"
#include "options_pages.h"
#include "options_tour.h"
#include "settings.h"

#define PC_OPTIONS_LABEL "PC OPTIONS"   // working label ("PC Options" or "Recomp options")
#define VIBRATION_LABEL "VIBRATION"     // the game's "HD RUMBLE" plank, renamed

// OptionsUIController
#define OFF_OPT_INITIALIZE (dkcr_off()->off_opt_initialize)
#define OFF_OPT_ACT_OPTIONS (dkcr_off()->off_opt_act_options)          // OptionsUIController.ActivateOptionsPanel()
#define OFF_OPT_ACT_OPTIONS_FORCED (dkcr_off()->off_opt_act_options_forced)   // OptionsUIController.ActivateOptionsPanelForced()
#define OFF_ADAPTER_ACT_OPTIONS (dkcr_off()->off_adapter_act_options)      // IslandHUDOptionsScreenUnityAdapter.ActivateOptionsPanel() (map)
#define ADAPTER_WORLD_MAP 0x68                    // its WorldMapUIController
#define WORLD_MAP_OPTIONS 0x90                    // WorldMapUIController.m_optionsController
#define OPT_PANELS 0x20          // UIPanelsController m_panelsController
#define OPT_OPTIONS_PANEL 0x28   // UINavPanel m_optionsPanel
#define OPT_AUDIO_PANEL 0x30
#define OPT_RUMBLE_PANEL 0x40
#define OPT_RUMBLE_ACTIVE 0x78   // LocalizationTarget m_rumbleActive: an instance gives the class
#define OPT_MUSIC_TEXT 0x58      // TextMeshProUGUI m_music
// UINavPanel / UIPanelBase / UIButton
#define NAV_BUTTONS 0xB0
#define PANEL_ACTIVE 0x62
#define PANEL_ACTIVATED_EVENT 0x20     // UIPanelBase.PanelActivatedEvent (UnityEvent)
#define PANEL_DEACTIVATED_EVENT 0x28

// Engine and game methods called from the host (rt_call; the last argument of each is its MethodInfo*, 0)
#define FN_INSTANTIATE_PARENT (dkcr_off()->fn_instantiate_parent)   // Object.Instantiate(Object, Transform parent, bool worldSpace)
#define FN_SET_NAME (dkcr_off()->fn_set_name)             // Object.set_name(string)
#define FN_GET_NAME (dkcr_off()->fn_get_name)             // Object.get_name()
#define FN_GET_TRANSFORM (dkcr_off()->fn_get_transform)        // Component.get_transform()
#define FN_GET_PARENT (dkcr_off()->fn_get_parent)           // Transform.get_parent()
#define FN_CHILD_COUNT (dkcr_off()->fn_child_count)          // Transform.get_childCount()
#define FN_GET_CHILD (dkcr_off()->fn_get_child)            // Transform.GetChild(int)
#define FN_GET_GAMEOBJECT (dkcr_off()->fn_get_gameobject)       // Component.get_gameObject()
#define FN_ACTIVE_SELF (dkcr_off()->fn_active_self)          // GameObject.get_activeSelf()
#define FN_LOCAL_POS (dkcr_off()->fn_local_pos)            // Transform.get_localPosition_Injected(out Vector3)
#define FN_LOCAL_SCALE (dkcr_off()->fn_local_scale)          // Transform.get_localScale_Injected(out Vector3)
#define FN_SET_LOCAL_SCALE (dkcr_off()->fn_set_local_scale)  // Transform.set_localScale_Injected(ref Vector3)
#define FN_ANCHORED_POS (dkcr_off()->fn_anchored_pos)         // RectTransform.get_anchoredPosition_Injected(out Vector2)
#define FN_SET_ANCHORED_POS (dkcr_off()->fn_set_anchored_pos)     // RectTransform.set_anchoredPosition_Injected(ref Vector2)
#define FN_SIZE_DELTA (dkcr_off()->fn_size_delta)           // RectTransform.get_sizeDelta_Injected(out Vector2)
#define FN_SET_SIZE_DELTA (dkcr_off()->fn_set_size_delta)       // RectTransform.set_sizeDelta_Injected(ref Vector2)
#define FN_IN_CHILDREN (dkcr_off()->fn_in_children)          // Component.GetComponentInChildren(Type, bool includeInactive)
#define FN_TMP_GET_TEXT (dkcr_off()->fn_tmp_get_text)         // TMP_Text.get_text()
#define FN_NAV_ADD_BUTTON (dkcr_off()->fn_nav_add_button)       // UINavPanel.AddButton(UIButton)
#define OFF_NAV_ACTIVATE_SRC (dkcr_off()->off_nav_activate_src)    // UINavPanel.Activate(UIInputSource)
#define OFF_NAV_ACTIVATE (dkcr_off()->off_nav_activate)        // UINavPanel.Activate()
#define FN_BUTTON_SHOW (dkcr_off()->fn_button_show)          // UIButton.AnimatedButtonShow()
#define FN_GET_ON_CLICK (dkcr_off()->fn_get_on_click)         // Button.get_onClick()
#define FN_SET_ON_CLICK (dkcr_off()->fn_set_on_click)         // Button.set_onClick(ButtonClickedEvent)
#define BUTTON_ON_SELECT 0x108               // UIButton.OnSelectAction (UnityEvent)
#define BUTTON_ON_CLICK_EARLY 0x110          // UIButton.OnClickBeforeAnimationAction
#define FN_BUTTON_RESET (dkcr_off()->fn_button_reset)         // UIButton.ResetState(Action)
#define FN_GET_COMPONENT (dkcr_off()->fn_get_component)        // Component.GetComponent(Type)
#define OFF_OPT_AUDIO_LEVEL (dkcr_off()->off_opt_audio_level)     // OptionsUIController.ChangeAudioLevel(float)
#define OFF_OPT_AUDIO_HOLD (dkcr_off()->off_opt_audio_hold)      // OptionsUIController.ChangeAudioLevelHold(float)
#define OFF_OPT_AUDIO_MUSIC (dkcr_off()->off_opt_audio_music)     // OptionsUIController.SetAudioTypeMusic()
#define OFF_OPT_AUDIO_SFX (dkcr_off()->off_opt_audio_sfx)       // OptionsUIController.SetAudioTypeSFX()
#define OFF_OPT_ACT_RUMBLE (dkcr_off()->off_opt_act_rumble)      // OptionsUIController.ActivateRumblePanel()
#define OFF_OPT_ACT_AUDIO (dkcr_off()->off_opt_act_audio)       // OptionsUIController.ActivateAudioPanel()

static uint64_t g_main;
static int g_mode;   // 0 off, 1 rows, 2 log only
static __thread int g_in_init;   // the game's body runs under a hook of ours (Initialize, Activate)
static __thread int g_opening;   // a plank's handler runs for a panel of ours (open_as)

static uint64_t g_lt_type;   // System.Type of LocalizationTarget

// The LocalizationTarget among a component's children (the plank's label), 0 if none.
static uint64_t label_of(Cpu *c, uint64_t comp) {
    return g_lt_type && unity_ok(comp) ? unity_call(c, FN_IN_CHILDREN, 2, comp, g_lt_type, 1) : 0;
}

static void label_text(Cpu *c, uint64_t lt, char *out, size_t cap) {
    out[0] = 0;
    if (!unity_ok(lt)) return;
    uint64_t list = LD64(lt + LT_TEXTS);
    if (!unity_ok(list) || !LD32(list + LIST_SIZE)) return;
    uint64_t tmp = LD64(LD64(list + LIST_ITEMS) + ARRAY_DATA);
    if (unity_ok(tmp)) unity_text(unity_call(c, FN_TMP_GET_TEXT, 0, tmp, 0, 0), out, cap);
}

// A Vector2/3 an engine method writes through its out argument: on the guest stack below sp.
static void vec_out(Cpu *c, uint64_t fn, uint64_t obj, float out[3]) {
    c->sp -= 64;
    uint64_t at = c->sp + 16;
    ST64(at, 0), ST32(at + 8, 0);
    uint64_t self = unity_native(obj);
    if (self) unity_call(c, fn, 1, self, at, 0);
    for (int i = 0; i < 3; i++) {
        uint32_t u = LD32(at + 4 * i);
        memcpy(&out[i], &u, 4);
    }
    c->sp += 64;
}

static void vec3_in(Cpu *c, uint64_t fn, uint64_t rect, float x, float y, float z) {
    c->sp -= 64;
    uint64_t at = c->sp + 16;
    uint32_t ux, uy, uz;
    memcpy(&ux, &x, 4), memcpy(&uy, &y, 4), memcpy(&uz, &z, 4);
    ST32(at, ux), ST32(at + 4, uy), ST32(at + 8, uz);
    uint64_t self = unity_native(rect);
    if (self) unity_call(c, fn, 1, self, at, 0);
    c->sp += 64;
}

static void vec2_in(Cpu *c, uint64_t fn, uint64_t rect, float x, float y) { vec3_in(c, fn, rect, x, y, 0); }

static void set_anchored(Cpu *c, uint64_t rect, float x, float y) { vec2_in(c, FN_SET_ANCHORED_POS, rect, x, y); }

static void describe_children(Cpu *c, uint64_t parent) {
    char name[128];
    int k = (int)unity_call(c, FN_CHILD_COUNT, 0, parent, 0, 0);
    for (int j = 0; j < k && j < 12; j++) {
        uint64_t t = unity_call(c, FN_GET_CHILD, 1, parent, (uint64_t)j, 0);
        float lp[3], sc[3], ap[3];
        vec_out(c, FN_LOCAL_POS, t, lp);
        vec_out(c, FN_LOCAL_SCALE, t, sc);
        vec_out(c, FN_ANCHORED_POS, t, ap);
        uint64_t go = unity_call(c, FN_GET_GAMEOBJECT, 0, t, 0, 0);
        rt_log("options:   Buttons child %d '%s' %s active %d local (%.1f, %.1f) scale (%.2f, %.2f) anchored (%.1f, %.1f)", j,
               unity_text(unity_call(c, FN_GET_NAME, 0, t, 0, 0), name, sizeof name), unity_class_name(t),
               (int)(unity_call(c, FN_ACTIVE_SELF, 0, go, 0, 0) & 1), lp[0], lp[1], sc[0], sc[1], ap[0], ap[1]);
    }
}

static uint64_t g_tmp_type;   // System.Type of TMP_Text
static uint64_t g_graphic_type;   // ... and of MaskableGraphic, the base of TMP_Text and Image

// The hierarchy under t, with the labels and texts it holds (discovery; CB_NATIVE_OPTIONS=log).
static void dump_tree(Cpu *c, uint64_t t, int depth) {
    char name[128], text[128], tt[128] = "";
    uint64_t lt = unity_call(c, FN_GET_COMPONENT, 1, t, g_lt_type, 0), tmp = unity_call(c, FN_GET_COMPONENT, 1, t, g_tmp_type, 0);
    label_text(c, lt, text, sizeof text);
    if (unity_ok(tmp)) unity_text(unity_call(c, FN_TMP_GET_TEXT, 0, tmp, 0, 0), tt, sizeof tt);
    float ap[3], sz[3] = {0}, sc[3];
    vec_out(c, FN_ANCHORED_POS, t, ap);
    vec_out(c, FN_LOCAL_SCALE, t, sc);
    if (FN_SIZE_DELTA) vec_out(c, FN_SIZE_DELTA, t, sz);
    uint64_t go = unity_call(c, FN_GET_GAMEOBJECT, 0, t, 0, 0);
    rt_log("options: %*s'%s' active %d at (%.0f, %.0f) size (%.0f, %.0f) scale (%.2f, %.2f)%s%s%s%s%s%s", depth * 2, "", unity_text(unity_call(c, FN_GET_NAME, 0, t, 0, 0), name, sizeof name),
           (int)(unity_call(c, FN_ACTIVE_SELF, 0, go, 0, 0) & 1), ap[0], ap[1], sz[0], sz[1], sc[0], sc[1], unity_ok(lt) ? " label " : "", unity_ok(lt) ? unity_class_name(lt) : "",
           unity_ok(lt) ? " " : "", unity_ok(lt) ? text : "", unity_ok(tmp) ? " text " : "", unity_ok(tmp) ? tt : "");
    int k = depth < 5 ? (int)unity_call(c, FN_CHILD_COUNT, 0, t, 0, 0) : 0;
    for (int j = 0; j < k && j < 16; j++) dump_tree(c, unity_call(c, FN_GET_CHILD, 1, t, (uint64_t)j, 0), depth + 1);
}

static int hook_log_call(Cpu *c, void *arg) {
    float f;
    uint32_t u = (uint32_t)c->v[0];
    memcpy(&f, &u, 4);
    rt_log("options: call main+%#llx (s0 %.3f)", (unsigned long long)(uintptr_t)arg, f);
    return 0;
}

static void describe(Cpu *c, uint64_t ctrl) {
    uint64_t panel = LD64(ctrl + OPT_OPTIONS_PANEL);
    uint64_t buttons = unity_ok(panel) ? LD64(panel + NAV_BUTTONS) : 0;
    uint32_t n = unity_ok(buttons) ? LD32(buttons + ARRAY_LEN) : 0;
    char name[128], text[128];
    uint64_t parent = n ? unity_call(c, FN_GET_PARENT, 0, unity_call(c, FN_GET_TRANSFORM, 0, LD64(buttons + ARRAY_DATA), 0, 0), 0, 0) : 0;
    rt_log("options: controller %#llx (%s), options panel %#llx (%s), %u planks under %s (%d children)",
           (unsigned long long)ctrl, unity_class_name(ctrl), (unsigned long long)panel, unity_class_name(panel), n,
           parent ? unity_text(unity_call(c, FN_GET_NAME, 0, parent, 0, 0), name, sizeof name) : "-",
           parent ? (int)unity_call(c, FN_CHILD_COUNT, 0, parent, 0, 0) : -1);
    if (parent) describe_children(c, parent);
    for (uint32_t i = 0; i < n; i++) {
        uint64_t b = LD64(buttons + ARRAY_DATA + 8 * i), lt = label_of(c, b);
        label_text(c, lt, text, sizeof text);
        rt_log("options:   plank %u: %s '%s', label %s key %08x '%s'", i, unity_class_name(b),
               unity_text(unity_call(c, FN_GET_NAME, 0, b, 0, 0), name, sizeof name), unity_class_name(lt),
               unity_ok(lt) ? LD32(lt + LT_PREDEFINED_KEY) : 0, text);
    }
}

// ---- our pages
#define FN_IMAGE_SPRITE (dkcr_off()->fn_image_sprite)         // UI.Image.get_sprite()
#define FN_SET_IMAGE_SPRITE (dkcr_off()->fn_set_image_sprite)     // UI.Image.set_sprite(Sprite)
#define FN_SET_ACTIVE (dkcr_off()->fn_set_active)           // GameObject.SetActive(bool)
#define FN_TMP_SET_TEXT (dkcr_off()->fn_tmp_set_text)         // TMP_Text.set_text(string)
#define FN_NAV_INITIALIZE (dkcr_off()->fn_nav_initialize)       // UINavPanel.Initialize()
#define FN_NAV_CURRENT (dkcr_off()->fn_nav_current)          // UINavPanel.get_CurrentSelected()
#define OFF_OPT_ACT_CONTROLS (dkcr_off()->off_opt_act_controls)    // OptionsUIController.ActivateControlsPanel()
#define OFF_OPT_ACT_PAIRING (dkcr_off()->off_opt_act_pairing)     // OptionsUIController.ActivatePairingPanel() (the Controls plank)

#define ROWS OPTIONS_ROWS   // a cloned Audio page holds four
#define CATS OPTIONS_PAGES
enum { LABEL_LETTERS = 14, PLANK_LETTERS = 11 };   // what fits on a row and between its arrows (place_row)

typedef struct {
    uint64_t ctrl, panels, opt_panel, plank;   // the game's controller, its panels controller and options panel; our plank
    uint64_t cat_panel, cat_extra[CATS];         // the categories page (a clone of the options panel) and its last plank
    uint64_t page, page_title, rows[ROWS], values[ROWS], extra[ROWS];   // one category's page (a clone of Audio)
    int cat, hold;
    unsigned shown;                            // the version of the page (options_pages.h) that the rows show
} Ctx;
static Ctx g_ctx[4];
static int g_nctx;

static Ctx *ctx_of(uint64_t ctrl) {
    for (int i = 0; i < g_nctx; i++)
        if (g_ctx[i].ctrl == ctrl) return &g_ctx[i];
    return NULL;
}

static uint64_t buttons_of(uint64_t panel) { return LD64(panel + NAV_BUTTONS); }
static uint32_t count_of(uint64_t panel) { return unity_ok(buttons_of(panel)) ? LD32(buttons_of(panel) + ARRAY_LEN) : 0; }
static uint64_t button_at(uint64_t panel, uint32_t i) { return LD64(buttons_of(panel) + ARRAY_DATA + 8 * i); }

static void set_name(Cpu *c, uint64_t obj, const char *name) {
    uint64_t s = unity_string(c, name);
    if (s) unity_call(c, FN_SET_NAME, 1, obj, s, 0);
}

// A clone of button under its parent, one step (the distance of the last two buttons) below the last button of panel,
// added to the panel's navigation.
static uint64_t add_button(Cpu *c, uint64_t panel, uint64_t button, const char *name) {
    uint32_t n = count_of(panel);
    uint64_t last = button_at(panel, n - 1);
    uint64_t clone = unity_call(c, FN_INSTANTIATE_PARENT, 2, button, unity_call(c, FN_GET_PARENT, 0, unity_transform(c, button), 0, 0), 0);
    if (!unity_ok(clone)) return 0;
    // the planks have no layout group: each sits at its own anchored position, a fixed step apart
    float prev[3], at[3];
    vec_out(c, FN_ANCHORED_POS, unity_transform(c, button_at(panel, n - 2)), prev);
    vec_out(c, FN_ANCHORED_POS, unity_transform(c, last), at);
    set_anchored(c, unity_transform(c, clone), at[0], at[1] + (at[1] - prev[1]));
    set_name(c, clone, name);
    unity_call(c, FN_NAV_ADD_BUTTON, 1, panel, clone, 0);
    return clone;
}

// The game centres a panel's planks between its title and BACK by their heights, where four fit: more are drawn smaller.
// The panel's opening animation sets the size of the group, so each plank takes its own.
#define PLANKS_FIT 4
static void fit_planks(Cpu *c, uint64_t panel) {
    uint32_t n = count_of(panel);
    if (n <= PLANKS_FIT) return;
    float by = (float)PLANKS_FIT / (float)n;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t plank = unity_transform(c, button_at(panel, i));
        float scale[3], size[3];
        vec_out(c, FN_LOCAL_SCALE, plank, scale);
        vec_out(c, FN_SIZE_DELTA, plank, size);
        vec3_in(c, FN_SET_LOCAL_SCALE, plank, scale[0] * by, scale[1] * by, scale[2]);
        vec2_in(c, FN_SET_SIZE_DELTA, plank, size[0], size[1] * by);
    }
}

// A clone of a whole panel beside it, initialized as the game initializes its own.
static uint64_t clone_panel(Cpu *c, uint64_t panel, const char *name) {
    uint64_t clone = unity_call(c, FN_INSTANTIATE_PARENT, 2, panel, unity_call(c, FN_GET_PARENT, 0, unity_transform(c, panel), 0, 0), 0);
    if (!unity_ok(clone)) return 0;
    set_name(c, clone, name);
    unity_call(c, FN_NAV_INITIALIZE, 0, clone, 0, 0);
    return clone;
}

static void set_tmp(Cpu *c, uint64_t tmp, const char *text) {
    uint64_t s = unity_ok(tmp) ? unity_string(c, text) : 0;
    if (s) unity_call(c, FN_TMP_SET_TEXT, 1, tmp, s, 0);
}

static void fill_row(Cpu *c, Ctx *x, int i) {
    char t[64];
    if (i >= options_page_rows(x->cat) || !unity_ok(x->rows[i])) return;
    options_row_label(x->cat, i, LABEL_LETTERS, t, sizeof t);
    unity_set_label(c, label_of(c, x->rows[i]), t);
    options_row_value(x->cat, i, PLANK_LETTERS, t, sizeof t);
    set_tmp(c, x->values[i], t);
}

static void fill_page(Cpu *c, Ctx *x) {
    x->shown = options_page_version(x->cat);
    unity_set_label(c, x->page_title, options_page_title(x->cat));
    for (int i = 0; i < ROWS; i++) {
        if (!unity_ok(x->rows[i])) continue;
        uint64_t go = unity_call(c, FN_GET_GAMEOBJECT, 0, x->rows[i], 0, 0);
        unity_call(c, FN_SET_ACTIVE, 1, go, i < options_page_rows(x->cat), 0);
        fill_row(c, x, i);
    }
}

// The panel's independent button (UIPanelBase._independentButtons, +0x68) for an input action, 0 if none.
#define PANEL_INDEPENDENT 0x68
#define IND_ACTION 0x20              // IndependentButtonController.actionId (UIInputAction)
#define IND_ON_PRESSED (dkcr_off()->ind_on_pressed)          // UnityEvent OnPressed
#define IND_ON_PRESS_ANIM (dkcr_off()->ind_on_press_anim)       // UnityEvent OnStartPressAnimation
#define UI_ACTION_CANCEL 5
static uint64_t independent(uint64_t panel, uint32_t action) {
    uint64_t arr = unity_ok(panel) ? LD64(panel + PANEL_INDEPENDENT) : 0;
    uint32_t n = unity_ok(arr) ? LD32(arr + ARRAY_LEN) : 0;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t b = LD64(arr + ARRAY_DATA + 8 * i);
        if (unity_ok(b) && LD32(b + IND_ACTION) == action) return b;
    }
    return 0;
}

// The parts of a plank that have its outline.
static const char *const k_planks[] = {"ButtonGraphics", "ButtonGraphics/SelectionHighlight", "Effects/fe_boardglow.GPSM"};
enum { PLANK_PARTS = sizeof k_planks / sizeof *k_planks };

static uint64_t plank_image(Cpu *c, uint64_t button, int part) {
    uint64_t t = unity_find(c, button, k_planks[part]), image = t ? unity_call(c, FN_GET_COMPONENT, 1, t, g_graphic_type, 0) : 0;
    return unity_ok(image) && !strcmp(unity_class_name(image), "Image") ? image : 0;
}

// The game draws a menu's first, middle and last plank differently.
typedef struct { uint64_t middle[PLANK_PARTS], last[PLANK_PARTS]; } Outlines;

static void outlines_of(Cpu *c, uint64_t panel, Outlines *o) {
    for (int k = 0; k < PLANK_PARTS; k++) {
        uint64_t middle = plank_image(c, button_at(panel, 1), k), last = plank_image(c, button_at(panel, count_of(panel) - 1), k);
        o->middle[k] = middle ? unity_call(c, FN_IMAGE_SPRITE, 0, middle, 0, 0) : 0;
        o->last[k] = last ? unity_call(c, FN_IMAGE_SPRITE, 0, last, 0, 0) : 0;
    }
}

static void set_outlines(Cpu *c, uint64_t panel, const Outlines *o) {
    uint32_t n = count_of(panel);
    for (uint32_t i = 1; i < n; i++)
        for (int k = 0; k < PLANK_PARTS; k++) {
            uint64_t image = plank_image(c, button_at(panel, i), k), sprite = i + 1 < n ? o->middle[k] : o->last[k];
            if (image && sprite) unity_call(c, FN_SET_IMAGE_SPRITE, 1, image, sprite, 0);
        }
}

// A row of ours: the Audio page's plank (600 wide) made wider, its label and value apart and with room for whole words.
#define ROW_WIDER 1.65f
static void place_row(Cpu *c, uint64_t row) {
    static const struct { const char *path; float x, w; } parts[] = {   // w 0: the size stays
        {"ButtonGraphics/ButtonText", -240, 440}, {"ButtonGraphics/OnSelectedText", -240, 440},
        {"ButtonGraphics/Left", 32, 0}, {"ButtonGraphics/ValueTxt", 240, 300}, {"ButtonGraphics/Right", 448, 0},
        {"Effects/motionlines03_lite", 455, 0}, {"Effects/motionlines03_lite (01)", -455, 0},
        {"Effects/motionlines03_lite (02)", 415, 0}, {"Effects/motionlines03_lite (03)", -415, 0},
    };
    float at[3], size[3];
    for (size_t i = 0; i < PLANK_PARTS; i++) {
        uint64_t t = unity_find(c, row, k_planks[i]);
        if (!t) continue;
        vec_out(c, FN_SIZE_DELTA, t, size);   // 0: stretched with its parent
        if (size[0] > 1) vec2_in(c, FN_SET_SIZE_DELTA, t, size[0] * ROW_WIDER, size[1]);
    }
    for (size_t i = 0; i < sizeof parts / sizeof *parts; i++) {
        uint64_t t = unity_find(c, row, parts[i].path);
        if (!t) continue;
        vec_out(c, FN_ANCHORED_POS, t, at);
        set_anchored(c, t, parts[i].x, at[1]);
        vec_out(c, FN_SIZE_DELTA, t, size);
        if (parts[i].w > 0) vec2_in(c, FN_SET_SIZE_DELTA, t, parts[i].w, size[1]);
    }
}

static void build(Cpu *c, Ctx *x) {
    Outlines looks;
    outlines_of(c, x->opt_panel, &looks);
    // the categories page, from the options panel before our plank is added to it
    x->cat_panel = clone_panel(c, x->opt_panel, "CB_PcOptionsPanel");
    if (x->cat_panel) {
        unity_set_label(c, label_of(c, unity_find(c, x->cat_panel, "Options/OptionsTxt")), PC_OPTIONS_LABEL);
        // the options panel's activated / deactivated events close the whole Options screen: the categories take the
        // Audio page's instead (a page under the options panel)
        uint64_t audio = LD64(x->ctrl + OPT_AUDIO_PANEL);
        unity_store(x->cat_panel + PANEL_ACTIVATED_EVENT, LD64(audio + PANEL_ACTIVATED_EVENT));
        unity_store(x->cat_panel + PANEL_DEACTIVATED_EVENT, LD64(audio + PANEL_DEACTIVATED_EVENT));
        // its B (an independent button of the panel) closed the Options screen (the adapter's OnCancel): it goes back
        // one page as the Audio page's does
        uint64_t mine = independent(x->cat_panel, UI_ACTION_CANCEL), theirs = independent(audio, UI_ACTION_CANCEL);
        if (mine && theirs) {
            unity_store(mine + IND_ON_PRESSED, LD64(theirs + IND_ON_PRESSED));
            unity_store(mine + IND_ON_PRESS_ANIM, LD64(theirs + IND_ON_PRESS_ANIM));
        } else {
            rt_log("options: no B button to rewire (categories %#llx, audio %#llx)", (unsigned long long)mine,
                   (unsigned long long)theirs);
        }
        uint32_t n = count_of(x->cat_panel);
        for (uint32_t i = n; n && i < CATS; i++) x->cat_extra[i] = add_button(c, x->cat_panel, button_at(x->cat_panel, n - 1), "CB_Category");
        fit_planks(c, x->cat_panel);
        // every category plank clicks as the Audio plank (the Controls plank also starts the controller pairing)
        uint64_t first = button_at(x->cat_panel, 0), click = unity_call(c, FN_GET_ON_CLICK, 0, first, 0, 0);
        for (uint32_t i = 0; i < CATS && i < count_of(x->cat_panel); i++) {
            uint64_t b = button_at(x->cat_panel, i);
            unity_set_label(c, label_of(c, b), options_page_title((int)i));
            if (i && unity_ok(click)) {
                unity_call(c, FN_SET_ON_CLICK, 1, b, click, 0);
                unity_store(b + BUTTON_ON_SELECT, LD64(first + BUTTON_ON_SELECT));
                unity_store(b + BUTTON_ON_CLICK_EARLY, LD64(first + BUTTON_ON_CLICK_EARLY));
            }
        }
        set_outlines(c, x->cat_panel, &looks);
    }
    // one category's page, from the Audio panel (its rows: label, value, arrows), with rows added to four
    x->page = clone_panel(c, LD64(x->ctrl + OPT_AUDIO_PANEL), "CB_PcOptionsPage");
    if (x->page) {
        x->page_title = label_of(c, unity_find(c, x->page, "Options/OptionsTxt"));
        if (getenv("CB_NATIVE_OPTIONS_TRACE")) dump_tree(c, unity_transform(c, x->page), 0);
        for (int i = (int)count_of(x->page); i < ROWS; i++) x->extra[i] = add_button(c, x->page, button_at(x->page, 0), "CB_Row");
        for (uint32_t i = 0; i < ROWS && i < count_of(x->page); i++) {
            x->rows[i] = button_at(x->page, i);
            place_row(c, x->rows[i]);
            uint64_t vt = unity_find(c, x->rows[i], "ButtonGraphics/ValueTxt");
            x->values[i] = vt ? unity_call(c, FN_GET_COMPONENT, 1, vt, g_tmp_type, 0) : 0;
        }
        set_outlines(c, x->page, &looks);
        fill_page(c, x);
    }
    // our plank on the game's options panel
    uint32_t n = count_of(x->opt_panel);
    x->plank = add_button(c, x->opt_panel, button_at(x->opt_panel, n - 1), "CB_PcOptions");
    unity_set_label(c, label_of(c, x->plank), PC_OPTIONS_LABEL);
    set_outlines(c, x->opt_panel, &looks);
    rt_log("options: PC OPTIONS plank %#llx, categories %#llx (%u planks), page %#llx (%u rows)", (unsigned long long)x->plank,
           (unsigned long long)x->cat_panel, x->cat_panel ? count_of(x->cat_panel) : 0, (unsigned long long)x->page,
           x->page ? count_of(x->page) : 0);
}

static int active(uint64_t panel) { return unity_ok(panel) && LD8(panel + PANEL_ACTIVE); }

static int selected(Cpu *c, uint64_t panel) {
    uint64_t b = unity_call(c, FN_NAV_CURRENT, 0, panel, 0, 0);
    for (uint32_t i = 0; i < count_of(panel); i++)
        if (button_at(panel, i) == b) return (int)i;
    return -1;
}

// UIPanelsController.ActivatePanel opens only a panel of its m_ControlledPanelsList (List<UIPanelBase>, +0x28): ours
// goes in its spare capacity (the list's own Add is generic code the host cannot call without its method data).
#define PANELS_LIST 0x28
#define LIST_VERSION 0x1C
#define FN_ARRAY_NEW (dkcr_off()->fn_array_new)           // Array.CreateInstance(Type, int)
#define FN_ARRAY_COPY (dkcr_off()->fn_array_copy)          // Array.Copy(Array, Array, int)
static int register_panel(Cpu *c, uint64_t panels, uint64_t panel) {
    uint64_t list = unity_ok(panels) ? LD64(panels + PANELS_LIST) : 0, items = unity_ok(list) ? LD64(list + LIST_ITEMS) : 0;
    if (!items || !unity_ok(panel)) return 0;
    uint32_t n = LD32(list + LIST_SIZE), cap = LD32(items + ARRAY_LEN);
    for (uint32_t i = 0; i < n; i++)
        if (LD64(items + ARRAY_DATA + 8 * i) == panel) return 1;
    if (n >= cap) {   // a larger array of the same element type, as List<T> grows its own
        uint64_t type = unity_type_named(c, panel, "UIPanelBase");
        uint64_t grown = type ? unity_call(c, FN_ARRAY_NEW, 2, type, cap + 8, 0) : 0;
        if (!unity_ok(grown)) {
            rt_log("options: the panels list is full (%u) and could not grow", n);
            return 0;
        }
        unity_call(c, FN_ARRAY_COPY, 3, items, grown, n);
        unity_store(list + LIST_ITEMS, grown);
        items = grown;
    }
    unity_store(items + ARRAY_DATA + 8 * n, panel);
    ST32(list + LIST_SIZE, n + 1);
    ST32(list + LIST_VERSION, LD32(list + LIST_VERSION) + 1);
    return 1;
}


// One step of the selected row by dir (+1 / -1), saved at once.
static void step_row(Cpu *c, Ctx *x, int dir) {
    int i = selected(c, x->page);
    if (i >= 0 && options_row_step(x->cat, i, dir)) fill_row(c, x, i);
}

// The game's handler of a plank, run with one of the controller's panel fields pointing at our panel: the game opens it
// on its own path (its timing, its input hand-over), then the field gets the game's panel back.
static void open_as(Cpu *c, Ctx *x, uint64_t handler, uint64_t field, uint64_t panel) {
    if (!register_panel(c, x->panels, panel)) return;
    uint64_t was = LD64(x->ctrl + field);
    unity_store(x->ctrl + field, panel);
    g_opening = 1;
    rt_call(c, g_main + handler, 2, x->ctrl, 0ull);
    g_opening = 0;
    unity_store(x->ctrl + field, was);
}

static void open_categories(Cpu *c, Ctx *x) { open_as(c, x, OFF_OPT_ACT_RUMBLE, OPT_RUMBLE_PANEL, x->cat_panel); }

static void open_category(Cpu *c, Ctx *x, int i) {
    x->cat = i;
    fill_page(c, x);
    open_as(c, x, OFF_OPT_ACT_AUDIO, OPT_AUDIO_PANEL, x->page);
}

// The plank clicks: our plank on the game's options panel (a clone of its Vibration plank: ActivateRumblePanel) opens
// the categories; a category plank (all clones of the Audio plank: ActivateAudioPanel) opens the category's page.
// A hook that calls the guest and then lets the game's body run gives it back the registers it was entered with.
typedef struct { uint64_t x[31], sp; __uint128_t v[32]; } Regs;
static void regs_save(const Cpu *c, Regs *r) {
    memcpy(r->x, c->x, sizeof r->x), memcpy(r->v, c->v, sizeof r->v);
    r->sp = c->sp;
}
static int regs_back(Cpu *c, const Regs *r) {
    memcpy(c->x, r->x, sizeof r->x), memcpy(c->v, r->v, sizeof r->v);
    c->sp = r->sp;
    return 0;
}

static int hook_plank(Cpu *c, void *arg) {
    if (g_opening) return 0;
    Ctx *x = ctx_of(c->x[0]);
    uint64_t off = (uint64_t)(uintptr_t)arg;
    int i;
    if (!x) return 0;
    Regs saved;
    regs_save(c, &saved);
    if (active(x->cat_panel) && (i = selected(c, x->cat_panel)) >= 0 && i < CATS) {
        open_category(c, x, i);
    } else if (active(x->opt_panel) && unity_call(c, FN_NAV_CURRENT, 0, x->opt_panel, 0, 0) == x->plank) {
        open_categories(c, x);
    } else {
        return regs_back(c, &saved);
    }
    rt_log("options: plank main+%#llx opened %s", (unsigned long long)off, active(x->page) ? "a page" : "our panel");
    c->x[0] = 0;
    return 1;
}

// Left and right on a row of our page: the arrows call the game's audio handlers.
static int hook_audio(Cpu *c, void *arg) {
    Ctx *x = ctx_of(c->x[0]);
    if (!x || !active(x->page)) return 0;
    uint64_t off = (uint64_t)(uintptr_t)arg;
    float f;
    uint32_t u = (uint32_t)c->v[0];
    memcpy(&f, &u, 4);
    if (off == OFF_OPT_AUDIO_LEVEL) {
        x->hold = 0;
        step_row(c, x, f < 0 ? -1 : 1);
    } else if (off == OFF_OPT_AUDIO_HOLD && ++x->hold > 24 && x->hold % 6 == 0) {   // held: repeat after 0.4 s
        step_row(c, x, f < 0 ? -1 : 1);
    }
    c->x[0] = 0;
    return 1;   // SetAudioTypeMusic / SFX and the game's audio levels are left alone on our page
}

// UINavPanel.Activate (both overloads): after the game's body, the buttons we added are shown as the panel shows its own.
static int hook_nav_activate(Cpu *c, void *arg) {
    if (g_in_init) return 0;
    uint64_t self = c->x[0], show[CATS + ROWS] = {0};
    int n = 0;
    for (int k = 0; k < g_nctx && !n; k++) {
        Ctx *x = &g_ctx[k];
        if (self == x->opt_panel) show[n++] = x->plank;
        else if (self == x->cat_panel)
            for (int i = 0; i < CATS; i++) show[n++] = x->cat_extra[i];
        else if (self == x->page)
            for (int i = 0; i < ROWS; i++)
                if (x->extra[i] && i < options_page_rows(x->cat)) show[n++] = x->extra[i];
    }
    if (!n) return 0;
    g_in_init = 1;
    rt_call(c, g_main + (uint64_t)(uintptr_t)arg, 3, self, c->x[1], c->x[2]);
    g_in_init = 0;
    for (int i = 0; i < n; i++)
        if (show[i]) {
            unity_call(c, FN_BUTTON_RESET, 1, show[i], 0, 0);
            unity_call(c, FN_BUTTON_SHOW, 0, show[i], 0, 0);
        }
    c->x[0] = 0;
    return 1;
}

// The categories' B runs the Audio page's back event, whose target is the game's Audio page (outside the clone): a
// call on the game's Audio page while our categories are up is meant for them.
#define OFF_NAV_DEACTIVATE_PANEL (dkcr_off()->off_nav_deactivate_panel)   // UINavPanel.DeactivatePanel()
#define OFF_NAV_DEACTIVATE (dkcr_off()->off_nav_deactivate)         // UINavPanel.Deactivate()
#define OFF_PANELS_DEACTIVATE (dkcr_off()->off_panels_deactivate)      // UIPanelsController.DeactivatePanel(bool, int)
static int hook_back(Cpu *c, void *arg) {
    (void)arg;
    for (int k = 0; k < g_nctx; k++) {
        Ctx *x = &g_ctx[k];
        if (c->x[0] == LD64(x->ctrl + OPT_AUDIO_PANEL) && active(x->cat_panel) && !active(c->x[0])) {
            c->x[0] = x->cat_panel;
        }
    }
    return 0;
}

// Our plank and pages for one controller (once), and the Vibration words.
static void setup(Cpu *c, uint64_t ctrl) {
    uint64_t panel = LD64(ctrl + OPT_OPTIONS_PANEL);
    if (!g_lt_type || !g_tmp_type || ctx_of(ctrl) || !unity_ok(panel) || count_of(panel) < 2) return;
    Ctx *x = &g_ctx[g_nctx < 4 ? g_nctx++ : (g_nctx = 4, 3)];   // the newest replaces the oldest kept past four
    memset(x, 0, sizeof *x);
    x->ctrl = ctrl, x->panels = LD64(ctrl + OPT_PANELS), x->opt_panel = panel;
    // the game's "HD Rumble" plank and page title say Vibration: words only
    unity_set_label(c, label_of(c, button_at(panel, count_of(panel) - 1)), VIBRATION_LABEL);
    unity_set_label(c, label_of(c, unity_find(c, LD64(ctrl + OPT_RUMBLE_PANEL), "Options/OptionsTxt")), VIBRATION_LABEL);
    build(c, x);
}

// OptionsUIController.Initialize: the game's body first (rt_call, with the hook passed over), then ours.
static int hook_initialize(Cpu *c, void *arg) {
    (void)arg;
    if (g_in_init) return 0;
    uint64_t ctrl = c->x[0];
    g_in_init = 1;
    rt_call(c, g_main + OFF_OPT_INITIALIZE, 2, ctrl, c->x[1]);
    g_in_init = 0;
    uint64_t lt = LD64(ctrl + OPT_RUMBLE_ACTIVE);
    if (!g_lt_type) g_lt_type = unity_type_named(c, lt, "LocalizationTarget");   // m_rumbleActive: a CommonLocalizationTarget
    if (!g_tmp_type) g_tmp_type = unity_type_named(c, LD64(ctrl + OPT_MUSIC_TEXT), "TMP_Text");
    if (!g_graphic_type) g_graphic_type = unity_type_named(c, LD64(ctrl + OPT_MUSIC_TEXT), "MaskableGraphic");
    if (g_mode == 2) describe(c, ctrl);
    if (g_mode == 2 && g_lt_type && g_tmp_type) {
        rt_log("options: audio panel:");
        dump_tree(c, unity_call(c, FN_GET_TRANSFORM, 0, LD64(ctrl + OPT_AUDIO_PANEL), 0, 0), 0);
        rt_log("options: rumble panel:");
        dump_tree(c, unity_call(c, FN_GET_TRANSFORM, 0, LD64(ctrl + OPT_RUMBLE_PANEL), 0, 0), 0);
        rt_log("options: options panel:");
        dump_tree(c, unity_call(c, FN_GET_TRANSFORM, 0, LD64(ctrl + OPT_OPTIONS_PANEL), 0, 0), 0);
    }
    if (g_mode == 1) setup(c, ctrl);
    c->x[0] = 0;
    return 1;
}

// OptionsUIController.ActivateOptionsPanel(Forced): the island map's controller opens its Options without the
// Initialize the title and the pause menu run first; ours are built then.
static int hook_activate_options(Cpu *c, void *arg) {
    uint64_t ctrl = c->x[0];
    if (arg) {   // IslandHUDOptionsScreenUnityAdapter: its WorldMapUIController's (+0x68) OptionsController (+0x90)
        uint64_t map = LD64(c->x[0] + ADAPTER_WORLD_MAP);
        ctrl = unity_ok(map) ? LD64(map + WORLD_MAP_OPTIONS) : 0;
        if (!unity_ok(ctrl) || strcmp(unity_class_name(ctrl), "OptionsUIController")) return 0;
    }
    if (ctx_of(ctrl)) return 0;
    Regs saved;
    regs_save(c, &saved);
    if (!g_lt_type) g_lt_type = unity_type_named(c, LD64(ctrl + OPT_RUMBLE_ACTIVE), "LocalizationTarget");
    if (!g_tmp_type) g_tmp_type = unity_type_named(c, LD64(ctrl + OPT_MUSIC_TEXT), "TMP_Text");
    if (!g_graphic_type) g_graphic_type = unity_type_named(c, LD64(ctrl + OPT_MUSIC_TEXT), "MaskableGraphic");
    setup(c, ctrl);
    return regs_back(c, &saved);
}

// ---- CB_OPTIONS_TOUR (options_tour.h)
static volatile uint64_t g_frame;   // the last frame presented

// Whether a panel is up and its planks have stood still for half a second of frames.
static int at_rest(Cpu *c, uint64_t panel) {
    static uint64_t of;
    static double was;
    static int still;
    double sum = 0;
    if (!active(panel)) { of = 0; return 0; }
    for (uint32_t i = 0; i < count_of(panel); i++) {
        uint64_t t = unity_transform(c, button_at(panel, i));
        for (int up = 0; unity_ok(t) && up < 4; up++, t = unity_call(c, FN_GET_PARENT, 0, t, 0, 0)) {
            float at[3], scale[3];
            vec_out(c, FN_LOCAL_POS, t, at);
            vec_out(c, FN_LOCAL_SCALE, t, scale);
            sum += at[0] + 3.0 * at[1] + 100.0 * scale[0] + 1000.0 * i;
        }
    }
    if (of != panel || sum != was) of = panel, was = sum, still = 0;
    return ++still > 30;
}

// The input source a menu was opened with is kept by its UIPanelsController (+0x50), which hands it to each panel it
// opens; the tour, which presses nothing, gives it the Options page's own (IndependentButtonController +0xA0).
#define PANELS_SOURCE 0x50
#define IND_SOURCE 0xA0
static void lend_source(Ctx *x) {
    uint64_t back = independent(x->opt_panel, UI_ACTION_CANCEL);
    if (back && !LD64(x->panels + PANELS_SOURCE)) unity_store(x->panels + PANELS_SOURCE, LD64(back + IND_SOURCE));
}

// The title's controller opens the Options, our categories and each of their pages in turn.
static void tour(Cpu *c) {
    static enum { T_OPTIONS, T_CATEGORIES, T_PAGE, T_BACK, T_END } step;
    static int cat;
    static const char *const names[CATS] = {"page-1", "page-2", "page-3", "page-4", "page-5"};
    Ctx *x = &g_ctx[0];
    switch (step) {
    case T_OPTIONS:
        if (!active(x->opt_panel)) {
            // the title is up once its "Press L + R" shows
            uint64_t top = unity_transform(c, x->ctrl), up;
            while (unity_ok(up = unity_call(c, FN_GET_PARENT, 0, top, 0, 0))) top = up;
            uint64_t press = unity_find(c, top, "InitMainMenu/Press/Text (TMP)");
            if (press && unity_call(c, FN_ACTIVE_SELF, 0, unity_call(c, FN_GET_GAMEOBJECT, 0, press, 0, 0), 0, 0) & 1) {
                unity_call(c, OFF_OPT_ACT_OPTIONS, 0, x->ctrl, 0, 0);
                uint64_t title = unity_find(c, top, "InitMainMenu");   // the prompt goes when a player opens a menu
                unity_call(c, FN_SET_ACTIVE, 1, unity_call(c, FN_GET_GAMEOBJECT, 0, title, 0, 0), 0, 0);
            }
        } else if (at_rest(c, x->opt_panel) && options_tour_shot("options"))
            lend_source(x), open_categories(c, x), step = T_CATEGORIES;
        return;
    case T_CATEGORIES:
        if (at_rest(c, x->cat_panel) && options_tour_shot("categories")) open_category(c, x, cat = 0), step = T_PAGE;
        return;
    case T_PAGE:
        if (at_rest(c, x->page) && options_tour_shot(names[cat])) unity_call(c, OFF_NAV_DEACTIVATE_PANEL, 0, x->page, 0, 0), step = T_BACK;
        return;
    case T_BACK:
        if (!at_rest(c, x->cat_panel)) return;
        if (++cat < CATS) open_category(c, x, cat), step = T_PAGE;
        else options_tour_end(), step = T_END;
        return;
    case T_END: return;
    }
}

// A page whose rows changed by themselves (a controller came, went or joined).
static void refresh(Cpu *c, Ctx *x) {
    if (!active(x->page) || x->shown == options_page_version(x->cat)) return;
    int had[ROWS];
    for (int i = 0; i < ROWS; i++) had[i] = unity_call(c, FN_ACTIVE_SELF, 0, unity_call(c, FN_GET_GAMEOBJECT, 0, x->rows[i], 0, 0), 0, 0) & 1;
    fill_page(c, x);
    for (int i = 0; i < options_page_rows(x->cat); i++)
        if (!had[i]) unity_call(c, FN_BUTTON_RESET, 1, x->rows[i], 0, 0), unity_call(c, FN_BUTTON_SHOW, 0, x->rows[i], 0, 0);
}

// The game reads its controllers on its main thread, where its methods may be called.
void dkcr_options_poll(Cpu *c) {
    static uint64_t seen;
    static __thread int inside;
    if (g_mode != 1 || !g_nctx || inside || g_in_init || g_frame == seen) return;
    seen = g_frame;
    inside = 1;
    Regs saved;
    regs_save(c, &saved);
    for (int i = 0; i < g_nctx; i++) refresh(c, &g_ctx[i]);
    if (options_tour()) tour(c);
    regs_back(c, &saved);
    inside = 0;
}

// CB_NATIVE_OPTIONS_TRACE=1: our panels' state and the panel stack twice a second (present thread; memory reads only).
void dkcr_options_frame(uint64_t frame) {
    static int trace = -1;
    g_frame = frame;
    if (trace < 0) trace = getenv("CB_NATIVE_OPTIONS_TRACE") != NULL;
    if (g_mode != 1 || !trace || frame % 30) return;
    for (int k = 0; k < g_nctx; k++) {
        Ctx *x = &g_ctx[k];
        uint64_t st = LD64(x->panels + 0x30), arr = unity_ok(st) ? LD64(st + 0x10) : 0;
        uint32_t n = unity_ok(st) ? LD32(st + 0x18) : 0;
        char line[256];
        int m = snprintf(line, sizeof line, "stack %u:", n);
        for (uint32_t i = 0; i < n && i < 6 && m < (int)sizeof line; i++) {
            uint64_t p = LD64(arr + 0x20 + 8 * i);
            m += snprintf(line + m, sizeof line - m, " %s", p == x->opt_panel ? "options" : p == x->cat_panel ? "categories"
                                                           : p == x->page ? "page" : p == LD64(x->panels + 0x20) ? "root" : "other");
        }
        if (active(x->opt_panel) || active(x->cat_panel) || active(x->page))
            rt_log("options: frame %llu: active options %d categories %d page %d; root is options %d; %s", (unsigned long long)frame,
                   active(x->opt_panel), active(x->cat_panel), active(x->page), LD64(x->panels + 0x20) == x->opt_panel, line);
    }
}

void dkcr_options_init(uint64_t main_base) {
    const char *e = getenv("CB_NATIVE_OPTIONS");
    g_mode = !e ? 1 : !strcmp(e, "0") ? 0 : !strcmp(e, "log") ? 2 : 1;
    if (!g_mode || settings_game() != SETTINGS_GAME_DKCR) return;
    if (!dkcr_off_or_null()) {
        rt_log("options: Returns HD version %d has no offset table; the native options screen is off", rt_game_version);
        return;
    }
    g_main = main_base;
    rt_entry_hook_set(g_main + OFF_OPT_INITIALIZE, hook_initialize, NULL);
    if (g_mode == 2) {
        const uint64_t logged[] = {OFF_OPT_AUDIO_LEVEL, OFF_OPT_AUDIO_HOLD, OFF_OPT_AUDIO_MUSIC, OFF_OPT_AUDIO_SFX,
                                          OFF_OPT_ACT_RUMBLE, OFF_OPT_ACT_AUDIO};
        for (size_t i = 0; i < sizeof logged / sizeof *logged; i++)
            rt_entry_hook_set(g_main + logged[i], hook_log_call, (void *)(uintptr_t)logged[i]);
    }
    if (g_mode == 1) {
        rt_entry_hook_set(g_main + OFF_OPT_ACT_OPTIONS, hook_activate_options, NULL);
        rt_entry_hook_set(g_main + OFF_OPT_ACT_OPTIONS_FORCED, hook_activate_options, NULL);
        rt_entry_hook_set(g_main + OFF_ADAPTER_ACT_OPTIONS, hook_activate_options, (void *)1);
        rt_entry_hook_set(g_main + OFF_NAV_ACTIVATE_SRC, hook_nav_activate, (void *)(uintptr_t)OFF_NAV_ACTIVATE_SRC);
        rt_entry_hook_set(g_main + OFF_NAV_ACTIVATE, hook_nav_activate, (void *)(uintptr_t)OFF_NAV_ACTIVATE);
        const uint64_t planks[] = {OFF_OPT_ACT_AUDIO, OFF_OPT_ACT_CONTROLS, OFF_OPT_ACT_PAIRING, OFF_OPT_ACT_RUMBLE};
        for (size_t i = 0; i < sizeof planks / sizeof *planks; i++)
            rt_entry_hook_set(g_main + planks[i], hook_plank, (void *)(uintptr_t)planks[i]);
        const uint64_t back[] = {OFF_NAV_DEACTIVATE_PANEL, OFF_NAV_DEACTIVATE, OFF_PANELS_DEACTIVATE};
        for (size_t i = 0; i < sizeof back / sizeof *back; i++)
            rt_entry_hook_set(g_main + back[i], hook_back, (void *)(uintptr_t)back[i]);
        const uint64_t audio[] = {OFF_OPT_AUDIO_LEVEL, OFF_OPT_AUDIO_HOLD, OFF_OPT_AUDIO_MUSIC, OFF_OPT_AUDIO_SFX};
        for (size_t i = 0; i < sizeof audio / sizeof *audio; i++)
            rt_entry_hook_set(g_main + audio[i], hook_audio, (void *)(uintptr_t)audio[i]);
    }
    rt_log("options: native PC options %s", g_mode == 1 ? "on" : "logging only");
}
