// Country-Box: a lost bonus room can be entered again (gameplay.bonus_retry). Tropical Freeze; Returns HD: dkcr_bonus_rooms.c.
// A room and its entrance are used up by a visit: switches, relays and pickups work once. After a lost visit their script
// layers are deleted and loaded again through the functions the game uses for the whole level after a death.
// Which layers: docs/plans/0010.
#include <stdlib.h>
#include <string.h>

#include "cfg.h"
#include "host.h"

enum { LAYERS_MAX = 1024, PARTS_MAX = 8192, SET_MAX = 64, CANNONS_MAX = 32 };
enum { SHOT_FRAMES = 360 };   // a cannon fired this long before the visit shot the player in

// CStateManager, CGameArea, CLayerManager, CScriptLayer, CGameObjectComponent, CEntityGOC, SConnection
enum { MGR_OBJECTS = 0x28, AREA_LAYERS = 0x60, LAYERS_N = 0x30, LAYERS_AT = 0x38 };
enum { LAYER_GUID = 0, LAYER_ENTITIES_N = 0x40, LAYER_ENTITIES = 0x48, LAYER_RELOAD_SET = 0x78 };
enum { PART_ID = 8, PART_ENTITY = 0x10, PART_OUT_N = 0x18, PART_OUT = 0x20, PART_GUID = 0x68, ENTITY_N = 0x88, ENTITY_PARTS = 0x90 };
enum { OUT_SIZE = 32, OUT_TARGET = 8, ROOM_WON = 0xe3, CANNON_INSIDE = 0xf0 };
enum { MSG_ACTION = 0x40, REMOVE_HINT = 0x49413034 };   // CScriptMsg, "IA04"

typedef struct { uint64_t a, b; } Guid;
typedef struct { Guid guid; int layer; } Part;
typedef struct { int from, to; } Edge;

static struct {
    uint64_t area_of, part_by_id, unload, load, unload_step, layers_for_sets, cannon_type;
} g_fn;

enum { NOTHING, LOST, CONTROL_BACK, UNLOADING };   // after a visit
static struct {
    uint64_t area;
    Guid layers[SET_MAX];
    int n;
    uint32_t cannons[CANNONS_MAX];
    int cannons_n;
    int after;
} g_room;
static struct { Guid layer; uint64_t area; uint32_t frame; } g_shot;
static uint32_t g_frame;
static int g_filter;

static int on(void) { return cfg_value("MP4_BONUS_RETRY")[0] == '1'; }
static Guid guid_at(uint64_t at) { return (Guid){LD64(at), LD64(at + 8)}; }
static int guid_eq(Guid x, Guid y) { return x.a == y.a && x.b == y.b; }

static uint64_t area_of(Cpu *c, uint64_t mgr) { return rt_call(c, g_fn.area_of, 1, mgr + MGR_OBJECTS); }
static uint64_t part_by_id(Cpu *c, uint64_t mgr, uint32_t id) { return rt_call(c, g_fn.part_by_id, 2, mgr + MGR_OBJECTS, (uint64_t)id); }
static uint64_t layer_at(uint64_t area, int i) { return LD64(LD64(area + AREA_LAYERS + LAYERS_AT) + 16 * (uint64_t)i); }

static int layer_of_entity(uint64_t area, uint32_t id) {
    int n = (int)LD32(area + AREA_LAYERS + LAYERS_N);
    for (int i = 0; i < n; i++) {
        uint64_t l = layer_at(area, i), at = LD64(l + LAYER_ENTITIES);
        for (uint32_t k = 0, m = LD32(l + LAYER_ENTITIES_N); k < m; k++)
            if (LD32(at + 4 * k) == id) return i;
    }
    return -1;
}

static uint32_t entity_id(uint64_t part) {
    uint64_t entity = LD64(part + PART_ENTITY);
    return LD32((entity ? entity : part) + PART_ID);
}

static int by_guid(const void *x, const void *y) {
    const Guid *p = &((const Part *)x)->guid, *q = &((const Part *)y)->guid;
    return p->a != q->a ? (p->a < q->a ? -1 : 1) : p->b != q->b ? (p->b < q->b ? -1 : 1) : 0;
}

// ---- which layers a room is made of
typedef struct {
    Part *parts;
    uint64_t *objects;
    int n, cap;
    Edge *edges;
    int edges_n;
} Level;

static void level_add(Level *v, uint64_t object, int layer) {
    if (!object) return;
    if (v->n == v->cap) {
        v->cap = v->cap ? 2 * v->cap : PARTS_MAX;
        v->parts = realloc(v->parts, (size_t)v->cap * sizeof *v->parts);
        v->objects = realloc(v->objects, (size_t)v->cap * sizeof *v->objects);
        if (!v->parts || !v->objects) rt_fatal("bonus rooms: out of memory");
    }
    v->parts[v->n] = (Part){guid_at(object + PART_GUID), layer}, v->objects[v->n++] = object;
}

static void level_read(Cpu *c, uint64_t mgr, uint64_t area, int layers, Level *v) {
    for (int i = 0; i < layers; i++) {
        uint64_t l = layer_at(area, i);
        for (uint32_t k = 0, m = LD32(l + LAYER_ENTITIES_N); k < m; k++) {
            uint64_t entity = part_by_id(c, mgr, LD32(LD64(l + LAYER_ENTITIES) + 4 * k));
            if (!entity) continue;
            level_add(v, entity, i);
            for (uint32_t j = 0, parts = LD32(entity + ENTITY_N); j < parts; j++)
                level_add(v, part_by_id(c, mgr, LD32(LD64(entity + ENTITY_PARTS) + 4 * j)), i);
        }
    }
    int edges = 0;
    for (int i = 0; i < v->n; i++) edges += (int)LD32(v->objects[i] + PART_OUT_N);
    v->edges = malloc((size_t)(edges + 1) * sizeof *v->edges);
    Part *sorted = malloc((size_t)(v->n + 1) * sizeof *sorted);
    if (!v->edges || !sorted) rt_fatal("bonus rooms: out of memory");
    memcpy(sorted, v->parts, (size_t)v->n * sizeof *sorted);
    qsort(sorted, (size_t)v->n, sizeof *sorted, by_guid);
    for (int i = 0; i < v->n; i++)
        for (uint32_t k = 0, m = LD32(v->objects[i] + PART_OUT_N); k < m; k++) {
            Part key = {guid_at(LD64(v->objects[i] + PART_OUT) + OUT_SIZE * (uint64_t)k + OUT_TARGET), 0};
            const Part *to = bsearch(&key, sorted, (size_t)v->n, sizeof *sorted, by_guid);
            if (to && to->layer != v->parts[i].layer) v->edges[v->edges_n++] = (Edge){v->parts[i].layer, to->layer};
        }
    free(sorted);
}

// The next layer beside i that holds anything.
static int beside(uint64_t area, int layers, int i, int dir) {
    for (i += dir; i >= 0 && i < layers; i += dir)
        if (LD32(layer_at(area, i) + LAYER_ENTITIES_N)) return i;
    return -1;
}

static void room_take(uint64_t area, int layer) {
    Guid g = guid_at(layer_at(area, layer) + LAYER_GUID);
    for (int i = 0; i < g_room.n; i++)
        if (guid_eq(g_room.layers[i], g)) return;
    if (g_room.n < SET_MAX) g_room.layers[g_room.n++] = g;
}

static void room_find(Cpu *c, uint64_t mgr, uint64_t room) {
    memset(&g_room, 0, sizeof g_room);
    uint64_t area = area_of(c, mgr);
    int layers = area ? (int)LD32(area + AREA_LAYERS + LAYERS_N) : 0, own = area ? layer_of_entity(area, entity_id(room)) : -1;
    if (own < 0 || layers > LAYERS_MAX) return;
    Level v = {0};
    level_read(c, mgr, area, layers, &v);

    // Everything the room's messages reach; of that, the room is the run of layers around its own.
    char reached[LAYERS_MAX] = {0}, block[LAYERS_MAX] = {0};
    reached[own] = block[own] = 1;
    for (int more = 1; more;) {
        more = 0;
        for (int i = 0; i < v.edges_n; i++)
            if (reached[v.edges[i].from] && !reached[v.edges[i].to]) reached[v.edges[i].to] = 1, more = 1;
    }
    for (int dir = -1; dir <= 1; dir += 2)
        for (int i = own; i >= 0 && reached[i]; i = beside(area, layers, i, dir)) block[i] = 1;
    for (int i = 0; i < layers; i++)
        if (block[i]) room_take(area, i);
    // The entrance is the layer that sends the player in; the way out follows it.
    for (int k = 0; k < v.edges_n; k++) {
        int from = v.edges[k].from, i = from;
        if (block[from] || !reached[from] || !block[v.edges[k].to]) continue;
        room_take(area, from);
        for (int step = 0; step < 3 && (i = beside(area, layers, i, 1)) >= 0; step++)
            if (reached[i]) room_take(area, i);
    }
    if (g_shot.area == area && g_frame - g_shot.frame < SHOT_FRAMES) {
        for (int i = 0; i < layers; i++)
            if (guid_eq(guid_at(layer_at(area, i) + LAYER_GUID), g_shot.layer)) room_take(area, i);
    }
    for (int i = 0; i < v.n; i++) {
        if (LD64(v.objects[i]) != g_fn.cannon_type || g_room.cannons_n == CANNONS_MAX) continue;
        Guid g = guid_at(layer_at(area, v.parts[i].layer) + LAYER_GUID);
        for (int k = 0; k < g_room.n; k++)
            if (guid_eq(g_room.layers[k], g)) g_room.cannons[g_room.cannons_n++] = LD32(v.objects[i] + PART_ID);
    }
    g_room.area = area;
    rt_log("bonus rooms: entered; %d of %d layers, %d cannons", g_room.n, layers, g_room.cannons_n);
    free(v.parts), free(v.objects), free(v.edges);
}

static int in_room(uint64_t area, uint64_t part) {
    int layer = layer_of_entity(area, entity_id(part));
    if (layer < 0) return 0;
    Guid g = guid_at(layer_at(area, layer) + LAYER_GUID);
    for (int i = 0; i < g_room.n; i++)
        if (guid_eq(g_room.layers[i], g)) return 1;
    return 0;
}

// ---- the hooks
static int hook_enter(Cpu *c, void *arg) {   // CBonusRoomGOC::OnAction_EnterBonusRoom
    (void)arg;
    uint64_t room = c->x[0], mgr = c->x[1], msg = c->x[2];
    if (on()) room_find(c, mgr, room);
    c->x[0] = room, c->x[1] = mgr, c->x[2] = msg;
    return 0;
}

static int hook_exit(Cpu *c, void *arg) {   // CBonusRoomGOC::OnAction_ExitBonusRoom
    (void)arg;
    g_room.after = on() && g_room.area && !*(const uint8_t *)(uintptr_t)(c->x[0] + ROOM_WON) ? LOST : NOTHING;
    return 0;
}

static int hook_control(Cpu *c, void *arg) {   // CPlayerActionHintGOC::AcceptScriptMsg; removing the hint ends the way out
    (void)arg;
    if (g_room.after == LOST && LD32(c->x[2] + MSG_ACTION) == REMOVE_HINT && in_room(g_room.area, c->x[0])) g_room.after = CONTROL_BACK;
    return 0;
}

static int hook_shot(Cpu *c, void *arg) {   // CBarrelCannonGOC::LaunchInhabitants
    (void)arg;
    uint64_t cannon = c->x[0], mgr = c->x[1];
    if (!LD32(cannon + CANNON_INSIDE)) return 0;
    uint64_t area = area_of(c, mgr);
    int layer = area ? layer_of_entity(area, entity_id(cannon)) : -1;
    if (layer >= 0) g_shot.layer = guid_at(layer_at(area, layer) + LAYER_GUID), g_shot.area = area, g_shot.frame = g_frame;
    c->x[0] = cannon, c->x[1] = mgr;
    return 0;
}

// CLayerManager::GetLayersForReloadSets(sets, out): out holds the room's layers only.
static int hook_layers(Cpu *c, void *arg) {
    (void)arg;
    if (!g_filter) return 0;
    uint64_t out = c->x[2];
    g_filter = 0;
    rt_call(c, g_fn.layers_for_sets, 3, c->x[0], c->x[1], out);
    g_filter = 1;
    uint32_t kept = 0;
    for (uint32_t i = 0, n = LD32(out); i < n; i++) {
        Guid g = guid_at(LD64(out + 8) + 16 * (uint64_t)i);
        for (int k = 0; k < g_room.n; k++)
            if (guid_eq(g_room.layers[k], g)) {
                uint64_t to = LD64(out + 8) + 16 * (uint64_t)kept++;
                ST64(to, g.a), ST64(to + 8, g.b);
                break;
            }
    }
    ST32(out, kept);
    return 1;
}

// CGameArea::UnloadReloadSets or LoadReloadSets, on the room's layers.
static void room_layers(Cpu *c, uint64_t mgr, uint64_t fn) {
    uint64_t area = g_room.area, layer = 0;
    for (int i = 0, n = (int)LD32(area + AREA_LAYERS + LAYERS_N); i < n && !layer; i++)
        if (guid_eq(guid_at(layer_at(area, i) + LAYER_GUID), g_room.layers[0])) layer = layer_at(area, i);
    if (!layer) return;
    c->sp -= 64;
    uint64_t sets = c->sp + 16;   // rstl::vector<CGuid> with the room's reload set
    ST32(sets, 1), ST32(sets + 4, 1), ST64(sets + 8, layer + LAYER_RELOAD_SET);
    g_filter = 1;
    rt_call(c, fn, 3, area, mgr, sets);
    g_filter = 0;
    c->sp += 64;
}

static int anyone_in_a_cannon(Cpu *c, uint64_t mgr) {
    for (int i = 0; i < g_room.cannons_n; i++) {
        uint64_t cannon = part_by_id(c, mgr, g_room.cannons[i]);
        if (cannon && LD64(cannon) == g_fn.cannon_type && LD32(cannon + CANNON_INSIDE)) return 1;
    }
    return 0;
}

static void room_step(Cpu *c, uint64_t mgr) {
    if (area_of(c, mgr) != g_room.area) {
        g_room.after = NOTHING;
    } else if (g_room.after == CONTROL_BACK) {
        if (anyone_in_a_cannon(c, mgr)) return;
        room_layers(c, mgr, g_fn.unload);
        g_room.after = UNLOADING;
    } else {
        c->v[0] = 0;
        if (rt_call(c, g_fn.unload_step, 2, mgr + MGR_OBJECTS, mgr) & 1) return;
        room_layers(c, mgr, g_fn.load);
        g_room.after = NOTHING;
        rt_log("bonus rooms: lost; the room and its entrance are loaded again");
    }
}

static int hook_frame(Cpu *c, void *arg) {   // CStateManager::UpdateEverything(float)
    (void)arg;
    g_frame++;
    if (g_room.after < CONTROL_BACK) return 0;
    uint64_t mgr = c->x[0];
    __typeof__(c->v[0]) dt = c->v[0];
    room_step(c, mgr);
    c->x[0] = mgr, c->v[0] = dt;
    return 0;
}

void dktf_bonus_rooms_init(void) {
    static const struct { const char *name; RtEntryHook hook; } hooks[] = {
        {"_ZN13CBonusRoomGOC23OnAction_EnterBonusRoomER13CStateManagerRK10CScriptMsg", hook_enter},
        {"_ZN13CBonusRoomGOC22OnAction_ExitBonusRoomER13CStateManagerRK10CScriptMsg", hook_exit},
        {"_ZN20CPlayerActionHintGOC15AcceptScriptMsgER13CStateManagerRK10CScriptMsg", hook_control},
        {"_ZN16CBarrelCannonGOC17LaunchInhabitantsER13CStateManager", hook_shot},
        {"_ZNK13CLayerManager22GetLayersForReloadSetsERKN4rstl6vectorI5CGuidNS0_17rmemory_allocatorEEERS4_", hook_layers},
        {"_ZN13CStateManager16UpdateEverythingEf", hook_frame},
    };
    const struct { uint64_t *to; const char *name; } calls[] = {
        {&g_fn.area_of, "_ZN19CStateManagerObject4AreaEv"},
        {&g_fn.part_by_id, "_ZNK19CStateManagerObject29GetComponentByIdEvenIfInLimboE9TUniqueId"},
        {&g_fn.unload, "_ZN9CGameArea16UnloadReloadSetsER13CStateManagerRKN4rstl6vectorI5CGuidNS2_17rmemory_allocatorEEE"},
        {&g_fn.load, "_ZN9CGameArea14LoadReloadSetsER13CStateManagerRKN4rstl6vectorI5CGuidNS2_17rmemory_allocatorEEE"},
        {&g_fn.unload_step, "_ZN19CStateManagerObject28UpdateUnloadtimeProcessQueueER13CStateManagerf"},
        {&g_fn.layers_for_sets, hooks[4].name},
        {&g_fn.cannon_type, "_ZTV16CBarrelCannonGOC"},
    };
    int missing = 0;
    for (size_t i = 0; i < sizeof calls / sizeof *calls; i++) missing += !(*calls[i].to = ldr_symbol(calls[i].name));
    for (size_t i = 0; i < sizeof hooks / sizeof *hooks; i++) missing += !ldr_symbol(hooks[i].name);
    if (missing) {
        rt_log("bonus rooms: main lacks %d of the functions; a lost room stays shut", missing);
        return;
    }
    g_fn.cannon_type += 16;   // an object points past the table's two leading words
    for (size_t i = 0; i < sizeof hooks / sizeof *hooks; i++) rt_entry_hook_set(ldr_symbol(hooks[i].name), hooks[i].hook, NULL);
}
