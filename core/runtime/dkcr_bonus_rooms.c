// Country-Box: a lost bonus room can be entered again (gameplay.bonus_retry). Returns HD; Tropical Freeze: dktf_bonus_rooms.c.
// A room and its entrance are used up by a visit. After a lost one the script objects they are made of start over, with the
// steps the game takes for the whole level after a death (ScriptModule.ReInitLayers). Which objects: docs/plans/0010.
#include <stdlib.h>
#include <string.h>

#include "cfg.h"
#include "dkcr_offsets.h"
#include "host.h"

enum { MSG_ENTER = 0x494e4352, MSG_LEAVE = 0x44454352, MSG_WON = 0x494d3133, MSG_RESET = 0x524e5431, MSG_RESET_2 = 0x524e5432 };
enum { TYPE_BARREL_CANNON = 0x4241524c, COMPONENTS_RESET = 5 };
enum { LEFT_FRAMES = 60, GIVE_UP_FRAMES = 900 };   // after the barrel lets go; a room whose way out has no barrel

// Il2CppArray, List<T>, ScriptModule, its layer info and layers, BonusRoom, BarrelCannon, a connection's group of targets
enum { ARRAY_N = 0x18, ARRAY_AT = 0x20, LIST_ITEMS = 0x10, LIST_N = 0x18 };
enum { MODULE_OBJECTS = 0x10, MODULE_LAYERS = 0x78, LAYERS_LIST = 0x20, LAYER_OBJECTS = 0x18 };
enum { ROOM_OBJECT = 0x40, BARREL_INSIDE = 0x2e8, TARGET_FIRST = 0x10, TARGET_COUNT = 0x12 };

typedef struct { float at[12]; } Frame;

enum { NOTHING, INSIDE, LEFT };
static struct {
    int state, won, frames, held, released;
    uint64_t object;   // the room's own script object
    int *members;      // indices into the module's objects
    Frame *frames_in;  // where each stood when the visit began
    int n;
} g_room;
static uint64_t g_main, g_module;
static int g_resetting;

static int on(void) { return cfg_value("MP4_BONUS_RETRY")[0] == '1'; }
static uint64_t item(uint64_t array, int i) { return LD64(array + ARRAY_AT + 8 * (uint64_t)i); }
static uint64_t objects(int *n) {   // the module's object list: its item array and count
    uint64_t list = g_module ? LD64(g_module + MODULE_OBJECTS) : 0;
    *n = list ? (int)LD32(list + LIST_N) : 0;
    return list ? LD64(list + LIST_ITEMS) : 0;
}

static void forget(void) {
    free(g_room.members);
    free(g_room.frames_in);
    memset(&g_room, 0, sizeof g_room);
}

// ---- which objects a room is made of
enum { IN_LAYER = 1, LEADS_IN = 2, REACHED = 4 };

// Marks the objects of the layer that holds `object`.
static int mark_layer(uint64_t all, int n, uint64_t object, unsigned char *mark) {
    uint64_t info = LD64(g_module + MODULE_LAYERS), layers = info ? LD64(info + LAYERS_LIST) : 0;
    for (int i = 0, m = layers ? (int)LD32(layers + LIST_N) : 0; i < m; i++) {
        uint64_t layer = item(LD64(layers + LIST_ITEMS), i), list = layer ? LD64(layer + LAYER_OBJECTS) : 0;
        int count = list ? (int)LD32(list + LIST_N) : 0, found = 0;
        for (int k = 0; k < count && !found; k++) found = item(LD64(list + LIST_ITEMS), k) == object;
        if (!found) continue;
        for (int k = 0, at = 0; k < count; k++) {   // both lists are in the level's order: go on from the last hit
            uint64_t o = item(LD64(list + LIST_ITEMS), k);
            for (int step = 0; step < n; step++, at = at + 1 < n ? at + 1 : 0)
                if (item(all, at) == o) {
                    mark[at] = IN_LAYER;
                    break;
                }
        }
        return 1;
    }
    return 0;
}

// Marks the targets of object i with `bit`, or, backwards, object i when a target of it has the bit; 1 when that is new.
static int spread(uint64_t all, int n, int i, unsigned char *mark, int bit, int backwards) {
    const DkcrOff *o = dkcr_off();
    uint64_t object = item(all, i), groups = object ? LD64(object + o->object_targets) : 0;
    int first = groups ? (int)LD32(object + o->object_targets + 8) : 0, count = groups ? (int)LD32(object + o->object_targets + 12) : 0;
    int more = 0;
    for (int k = first; k < first + count && k < (int)LD32(groups + ARRAY_N); k++) {
        uint64_t group = item(groups, k);
        if (!group) continue;
        int from = *(const int16_t *)(uintptr_t)(group + TARGET_FIRST), targets = *(const int16_t *)(uintptr_t)(group + TARGET_COUNT);
        for (int t = from; t < from + targets; t++) {
            if (t < 0 || t >= n || !(mark[t] & IN_LAYER) || (backwards && !(mark[t] & bit))) continue;
            int to = backwards ? i : t;
            if (!(mark[to] & bit)) mark[to] |= (unsigned char)bit, more = 1;
        }
    }
    return more;
}

static void room_find(uint64_t object) {
    forget();
    int n;
    uint64_t all = objects(&n);
    unsigned char *mark = calloc((size_t)n + 1, 1);
    g_room.members = malloc(((size_t)n + 1) * sizeof *g_room.members);
    g_room.frames_in = malloc(((size_t)n + 1) * sizeof *g_room.frames_in);
    if (!mark || !g_room.members || !g_room.frames_in) rt_fatal("bonus rooms: out of memory");
    if (mark_layer(all, n, object, mark)) {
        for (int i = 0; i < n; i++)
            if (item(all, i) == object) mark[i] |= LEADS_IN;
        for (int more = 1; more;) {   // everything whose messages lead to the room
            more = 0;
            for (int i = 0; i < n; i++)
                if (mark[i] & IN_LAYER) more |= spread(all, n, i, mark, LEADS_IN, 1);
        }
        for (int i = 0; i < n; i++)
            if (mark[i] & LEADS_IN) mark[i] |= REACHED;
        for (int more = 1; more;) {   // and everything those reach
            more = 0;
            for (int i = 0; i < n; i++)
                if (mark[i] & REACHED) more |= spread(all, n, i, mark, REACHED, 0);
        }
        for (int i = 0; i < n; i++)
            if (mark[i] & REACHED) {
                memcpy(&g_room.frames_in[g_room.n], (const void *)(uintptr_t)(item(all, i) + dkcr_off()->object_frame), sizeof(Frame));
                g_room.members[g_room.n++] = i;
            }
    }
    free(mark);
    g_room.object = object;
    g_room.state = g_room.n ? INSIDE : NOTHING;
    rt_log("bonus rooms: entered; %d of %d objects", g_room.n, n);
}

// ---- after a lost visit
static int is_barrel(uint64_t object) { return object && LD32(object + dkcr_off()->object_type) == TYPE_BARREL_CANNON; }

static int players_in_barrels(uint64_t all) {
    const DkcrOff *o = dkcr_off();
    int inside = 0;
    for (int i = 0; i < g_room.n; i++) {
        uint64_t object = item(all, g_room.members[i]);
        if (!is_barrel(object)) continue;
        uint64_t barrel = LD64(object + o->object_handler), list = barrel ? LD64(barrel + BARREL_INSIDE) : 0;
        inside += list ? (int)LD32(list + LIST_N) : 0;
    }
    return inside;
}

static void room_reset(Cpu *c, uint64_t all) {
    const DkcrOff *o = dkcr_off();
    g_resetting = 1;
    for (int i = 0; i < g_room.n; i++) {
        uint64_t object = item(all, g_room.members[i]);
        rt_call(c, g_main + o->object_reinit, 2, object, 0ull);
        // the way out is moved from the room to the entrance once, at the start of the level
        if (is_barrel(object)) rt_call(c, g_main + o->object_set_frame, 3, object, (uint64_t)(uintptr_t)&g_room.frames_in[i], 0ull);
    }
    rt_call(c, g_main + o->module_list_objects, 2, g_module, 0ull);
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < g_room.n; i++)
            rt_call(c, g_main + o->object_message, 5, item(all, g_room.members[i]), (uint64_t)(pass ? MSG_RESET_2 : MSG_RESET), 0ull, 0ull, 0ull);
    for (int i = 0; i < g_room.n; i++)
        rt_call(c, g_main + o->object_component_message, 3, item(all, g_room.members[i]), (uint64_t)COMPONENTS_RESET, 0ull);
    g_resetting = 0;
}

static int room_still_there(uint64_t all, int n) {
    for (int i = 0; i < g_room.n; i++)
        if (g_room.members[i] < n && item(all, g_room.members[i]) == g_room.object) return 1;
    return 0;
}

static int hook_update(Cpu *c, void *arg) {   // ScriptModule.Update()
    (void)arg;
    uint64_t module = c->x[0], method = c->x[1];
    if (module != g_module) forget();
    g_module = module;
    if (g_room.state != LEFT) return 0;
    int n;
    uint64_t all = objects(&n);
    if (!room_still_there(all, n)) {
        forget();
        return 0;
    }
    int inside = players_in_barrels(all);
    g_room.frames++;
    g_room.held |= inside > 0;
    g_room.released = g_room.held && !inside ? g_room.released + 1 : 0;
    if (g_room.released < LEFT_FRAMES && (g_room.held || g_room.frames < GIVE_UP_FRAMES)) return 0;
    room_reset(c, all);
    rt_log("bonus rooms: lost; the room and its entrance start over");
    forget();
    c->x[0] = module, c->x[1] = method;
    return 0;
}

static int hook_message(Cpu *c, void *arg) {   // BonusRoom.ISOH_ProcessMessage(message, sender, originator)
    (void)arg;
    if (g_resetting || !g_module) return 0;
    uint64_t object = LD64(c->x[0] + ROOM_OBJECT);
    switch ((uint32_t)c->x[1]) {
        case MSG_ENTER:
            if (on()) room_find(object);
            break;
        case MSG_WON:
            if (object == g_room.object) g_room.won = 1;
            break;
        case MSG_LEAVE:
            if (object != g_room.object || g_room.state != INSIDE) break;
            if (g_room.won) forget();
            else g_room.state = LEFT;
            break;
        case MSG_RESET:   // a death: the whole level starts over
            if (object == g_room.object) forget();
            break;
    }
    return 0;
}

void dkcr_bonus_rooms_init(uint64_t main_base) {
    const DkcrOff *o = dkcr_off();
    g_main = main_base;
    rt_entry_hook_set(g_main + o->bonus_room_message, hook_message, NULL);
    rt_entry_hook_set(g_main + o->module_update, hook_update, NULL);
}
