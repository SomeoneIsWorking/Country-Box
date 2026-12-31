// Country-Box: see dkcr_unity.h.
#include <stdio.h>
#include <string.h>

#include "dkcr_offsets.h"
#include "dkcr_unity.h"

static uint64_t g_main;

void unity_init(uint64_t main_base) { g_main = main_base; }

uint64_t unity_call(Cpu *c, uint64_t off, int n, uint64_t a0, uint64_t a1, uint64_t a2) {
    return rt_call(c, g_main + off, n + 1, a0, a1, a2, 0ull);   // n managed arguments, then MethodInfo* = 0
}

int unity_ok(uint64_t p) { return p >= 0x1000 && p < (1ull << 39) && !(p & 7); }

const char *unity_class_name(uint64_t obj) {
    if (!unity_ok(obj) || !unity_ok(LD64(obj + OBJ_CLASS))) return "?";
    uint64_t n = LD64(LD64(obj + OBJ_CLASS) + CLASS_NAME);
    return n ? (const char *)(uintptr_t)n : "?";
}

int unity_alive(uint64_t obj) { return unity_ok(obj) && LD64(obj + 0x10); }   // UnityEngine.Object.m_CachedPtr

const char *unity_text(uint64_t s, char *out, size_t cap) {
    size_t k = 0;
    if (unity_ok(s)) {
        uint32_t n = LD32(s + STRING_LEN);
        for (; k < n && k + 1 < cap; k++) {
            uint16_t ch = LD16(s + STRING_CHARS + 2 * k);
            out[k] = ch < 0x80 ? (char)ch : '?';
        }
    }
    out[k] = 0;
    return out;
}

uint64_t unity_string(Cpu *c, const char *text) {
    uint16_t u[256];
    size_t n = 0;
    for (const unsigned char *p = (const unsigned char *)text; *p && n < 256;) {
        unsigned cp = *p++;
        if (cp >= 0xE0 && p[0] && p[1]) cp = ((cp & 0x0F) << 12) | ((p[0] & 0x3F) << 6) | (p[1] & 0x3F), p += 2;
        else if (cp >= 0xC0 && p[0]) cp = ((cp & 0x1F) << 6) | (p[0] & 0x3F), p += 1;
        u[n++] = (uint16_t)cp;
    }
    uint64_t s = unity_call(c, dkcr_off()->fn_alloc_string, 1, n, 0, 0);
    if (!unity_ok(s)) return 0;
    for (size_t i = 0; i < n; i++) ST16(s + STRING_CHARS + 2 * i, u[i]);
    return s;
}

uint64_t unity_type(Cpu *c, uint64_t klass) {
    return unity_call(c, dkcr_off()->fn_type_from_handle, 1, klass + CLASS_BYVAL_ARG, 0, 0);
}

uint64_t unity_type_named(Cpu *c, uint64_t instance, const char *name) {
    uint64_t k = unity_ok(instance) ? LD64(instance + OBJ_CLASS) : 0;
    for (int depth = 0; unity_ok(k) && depth < 16; depth++, k = LD64(k + CLASS_PARENT)) {
        uint64_t n = LD64(k + CLASS_NAME);
        if (n && !strcmp((const char *)(uintptr_t)n, name)) return unity_type(c, k);
    }
    return 0;
}

uint64_t unity_type_by_name(Cpu *c, const char *name) {
    char full[128];
    snprintf(full, sizeof full, strncmp(name, "System.", 7) ? "%s, UnityEngine.CoreModule" : "%s", name);
    uint64_t text = unity_string(c, full), type = text ? unity_call(c, dkcr_off()->fn_type_by_name, 1, text, 0, 0) : 0;
    return unity_ok(type) ? type : 0;
}

uint64_t unity_blank(Cpu *c, const char *name) {
    uint64_t type = unity_type_by_name(c, name), obj = type ? unity_call(c, dkcr_off()->fn_new_blank, 1, type, 0, 0) : 0;
    return unity_ok(obj) ? obj : 0;
}

void unity_keep_asset(Cpu *c, uint64_t obj) {
    unity_keep(c, obj);
    unity_call(c, dkcr_off()->fn_set_hide_flags, 1, obj, 32, 0);   // DontUnloadUnusedAsset
}

uint64_t unity_object(Cpu *c, uint64_t comp) { return unity_call(c, dkcr_off()->fn_get_gameobject, 0, comp, 0, 0); }
int unity_children(Cpu *c, uint64_t t) { return (int)unity_call(c, dkcr_off()->fn_child_count, 0, t, 0, 0); }
uint64_t unity_child(Cpu *c, uint64_t t, int i) { return unity_call(c, dkcr_off()->fn_get_child, 1, t, (uint64_t)i, 0); }
uint64_t unity_component(Cpu *c, uint64_t comp, uint64_t type) { return type ? unity_call(c, dkcr_off()->fn_get_component, 1, comp, type, 0) : 0; }
int unity_layer(Cpu *c, uint64_t comp) { return (int)unity_call(c, dkcr_off()->fn_get_layer, 0, unity_object(c, comp), 0, 0); }
void unity_set_layer(Cpu *c, uint64_t comp, int layer) { unity_call(c, dkcr_off()->fn_set_layer, 1, unity_object(c, comp), (uint64_t)layer, 0); }
void unity_set_active(Cpu *c, uint64_t comp, int on) { unity_call(c, dkcr_off()->fn_set_active, 1, unity_object(c, comp), (uint64_t)on, 0); }

// A CommonLocalizationTarget (CommonLocalizationTarget.Initialize, main+0x27b4090) shows its common text again when
// both keys are 0; with a current key and no predefined one it keeps what it shows.
#define OUR_KEY 0xCB0CB0CBu
void unity_set_label(Cpu *c, uint64_t lt, const char *text) {
    if (!unity_ok(lt)) return;
    ST32(lt + LT_PREDEFINED_KEY, 0);
    ST32(lt + LT_CURRENT_KEY, strcmp(unity_class_name(lt), "CommonLocalizationTarget") ? 0 : OUR_KEY);
    uint64_t s = unity_string(c, text);
    if (s) unity_call(c, dkcr_off()->fn_lt_set_text, 1, lt, s, 0);
}

// 1.1.0: the *_Injected icalls are static (IntPtr _unity_self, ...) and the managed wrapper passes the object's native pointer
// (UnityEngine.Object.m_CachedPtr, +0x10, a null one throws there); 1.0.0 passed the managed object itself.
uint64_t unity_native(uint64_t obj) {
    if (!dkcr_off()->injected_native_self) return obj;
    return unity_ok(obj) ? LD64(obj + 0x10) : 0;
}

void unity_get(Cpu *c, uint64_t off, uint64_t obj, float v[4]) {
    uint64_t self = unity_native(obj);
    c->sp -= 64;
    void *at = (void *)(uintptr_t)(c->sp + 16);
    memset(at, 0, 16);
    if (self) unity_call(c, off, 1, self, c->sp + 16, 0);
    memcpy(v, at, 16);
    c->sp += 64;
}

void unity_set(Cpu *c, uint64_t off, uint64_t obj, const float v[4]) {
    uint64_t self = unity_native(obj);
    c->sp -= 64;
    memcpy((void *)(uintptr_t)(c->sp + 16), v, 16);
    if (self) unity_call(c, off, 1, self, c->sp + 16, 0);
    c->sp += 64;
}

uint64_t unity_transform(Cpu *c, uint64_t comp) { return unity_call(c, dkcr_off()->fn_get_transform, 0, comp, 0, 0); }

uint64_t unity_find(Cpu *c, uint64_t comp, const char *path) {
    uint64_t s = unity_string(c, path);
    return s ? unity_call(c, dkcr_off()->fn_find, 1, unity_transform(c, comp), s, 0) : 0;
}

// The incremental GC's write barrier, as the game's code inlines it (UIPanelsController.GetAndInitializeChildPanels,
// main+0x1df70a0): while main+0x570e4f0 is set, a pointer stored at addr marks its 4 KiB card, bit (addr >> 12) & 63
// of the word ((addr >> 18) & 0x7fff) of the table at main+0x55424e0.
void unity_store(uint64_t addr, uint64_t value) {
    ST64(addr, value);
    if (LD32(g_main + dkcr_off()->gc_barrier_on))
        __atomic_fetch_or((uint64_t *)(uintptr_t)(g_main + dkcr_off()->gc_cards + ((addr >> 18) & 0x7fff) * 8), 1ull << ((addr >> 12) & 63),
                          __ATOMIC_SEQ_CST);
}

uint64_t unity_array(Cpu *c, uint64_t type, uint32_t n) {
    uint64_t a = unity_ok(type) ? unity_call(c, dkcr_off()->fn_array_new, 2, type, n, 0) : 0;
    return unity_ok(a) ? a : 0;
}

void unity_keep(Cpu *c, uint64_t obj) { unity_call(c, dkcr_off()->fn_gc_handle, 3, obj, 0, 2); }   // GCHandleType.Normal
