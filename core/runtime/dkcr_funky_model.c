// Country-Box: Funky's body and moves (dkcr_second_kong.h). Returns HD has nothing of him: his mesh, joints and pictures are
// read from the player's Tropical Freeze (dktf_funky_data.h), whose folder the launcher names (--freeze-romfs). He is skinned
// here every frame and drawn by the game's own renderer with a copy of Dixie's material. His second jump is her hair spin with
// a jump at its start, on his board, and the board takes what lies under it: he stands on spikes.
#include <math.h>
#include <string.h>

#include "dkcr_offsets.h"
#include "dkcr_second_kong.h"
#include "dkcr_unity.h"
#include "dktf_funky_data.h"
#include "platform/platform.h"

#define SCALE 0.8f        // his model to her height
#define FACE_SIZE 256
#define JUMP_HEIGHT 1.6f  // of the second jump
#define JUMP_TIME 0.35f
// CPlayerModuleFlutterJump
#define FLUTTER_TIME 0x1c
// KONGPlayer
#define PLAYER_BODY 0xe0
#define BODY_RISE 0x18    // its velocity upwards
#define HAZARD 2          // EDamageType: spikes, thorns

// ---- his data, read once beside the game
static FunkyData *g_data;
static uint8_t g_face[FACE_SIZE * FACE_SIZE * 4];   // his head, first row at the bottom
static _Atomic int g_ready;

static void load(void *arg) {
    char why[512] = "";
    FunkyData *d = funky_data_load(arg, why, sizeof why);
    if (!d) {
        rt_log("funky: %s", why);
        return;
    }
    funky_data_face(d, FACE_SIZE, g_face);
    for (int y = 0; y < FACE_SIZE / 2; y++) {
        uint8_t row[FACE_SIZE * 4], *a = g_face + y * FACE_SIZE * 4, *b = g_face + (FACE_SIZE - 1 - y) * FACE_SIZE * 4;
        memcpy(row, a, sizeof row), memcpy(a, b, sizeof row), memcpy(b, row, sizeof row);
    }
    // to her space, which faces the other way
    for (int i = 0; i < d->joints; i++) d->joint[i].at[0] = -d->joint[i].at[0], d->joint[i].at[2] = -d->joint[i].at[2];
    for (int s = 0; s < FUNKY_SURFACES; s++) {
        for (int i = 0; i < d->surface[s].vertices; i++) {
            FunkyVertex *v = &d->surface[s].vertex[i];
            v->at[0] = -v->at[0], v->at[2] = -v->at[2], v->normal[0] = -v->normal[0], v->normal[2] = -v->normal[2];
        }
    }
    g_data = d;
    g_ready = 1;
    rt_log("funky: his model is read from Tropical Freeze");
}

int funky_ready(void) { return g_ready; }

// ---- the joints
static const struct { const char *his; int hers; float share; int sided; } map[] = {   // share: of the turn from his parent's
    {"skeleton_root", HER_SPINE_1, 1, 0}, {"spine_2_skin", HER_SPINE_2, 1, 0}, {"spine_4_skin", HER_SPINE_4, 1, 0},
    {"neck_skin", HER_HEAD, 0.5f, 0}, {"head_skin", HER_HEAD, 1, 0}, {"jaw_skin", HER_JAW, 0.5f, 0},
    {"collar_?_skin", HER_COLLAR, 1, 1}, {"shoulder_?_skin_halfrot", HER_SHOULDER, 0.5f, 1}, {"shoulder_?_skin.double", HER_SHOULDER, 1, 1},
    {"elbow_mid_?_skin", HER_ELBOW, 0.5f, 1}, {"elbow_high_?_skin", HER_ELBOW, 0.5f, 1}, {"elbow_low_?_skin", HER_ELBOW, 1, 1},
    {"wrist_?_skin", HER_WRIST, 1, 1},
    {"finger_thumbbase_?_skin", HER_THUMB_1, 1, 1}, {"finger_thumbtip_?_skin", HER_THUMB_2, 1, 1},
    {"finger_indexbase_?_skin", HER_INDEX_1, 1, 1}, {"finger_indexmid_?_skin", HER_INDEX_2, 1, 1}, {"finger_indextip_?_skin", HER_INDEX_3, 1, 1},
    {"finger_midbase_?_skin", HER_INDEX_1, 1, 1}, {"finger_midmid_?_skin", HER_INDEX_2, 1, 1}, {"finger_midtip_?_skin", HER_INDEX_3, 1, 1},
    {"finger_ringbase_?_skin", HER_RING_1, 1, 1}, {"finger_ringmid_?_skin", HER_RING_2, 1, 1}, {"finger_ringtip_?_skin", HER_RING_3, 1, 1},
    {"finger_pinkybase_?_skin", HER_RING_1, 1, 1}, {"finger_pinkymid_?_skin", HER_RING_2, 1, 1}, {"finger_pinkytip_?_skin", HER_RING_3, 1, 1},
    {"hip_?_skin.double", HER_HIP, 1, 1}, {"hip_?_halfrot_skin", HER_HIP, 0.5f, 1}, {"knee_high_?_skin", HER_KNEE, 0.5f, 1},
    {"knee_low_?_skin", HER_KNEE, 1, 1}, {"ankle_?_skin", HER_ANKLE, 1, 1}, {"ball_?_skin", HER_BALL, 1, 1},
};
static struct { int hers; float share; } g_joint[256];   // hers < 0: turns with its parent

static void find_joints(void) {
    for (int i = 0; i < g_data->joints; i++) g_joint[i].hers = -1;
    for (size_t k = 0; k < sizeof map / sizeof *map; k++) {
        for (int side = 0; side <= map[k].sided; side++) {
            char name[32];
            strcpy(name, map[k].his);
            if (map[k].sided) *strchr(name, '?') = side ? 'r' : 'l';
            int i = funky_data_joint(g_data, name);
            if (i < 0) rt_log("funky: no joint %s", name);
            else g_joint[i].hers = map[k].sided ? HER_SIDED(side, map[k].hers) : map[k].hers, g_joint[i].share = map[k].share;
        }
    }
}

typedef struct { float r[9], at[3]; } Move;   // a joint's move from its rest place

static void move_joints(const DixiePose *p, Move *move) {
    Quat turn[256];
    Vec at[256];
    for (int i = 0; i < g_data->joints; i++) {
        const FunkyJoint *j = &g_data->joint[i];
        Vec rest = {j->at[0], j->at[1], j->at[2]};
        Quat up = j->parent < 0 ? NO_TURN : turn[j->parent];
        at[i] = rest;
        if (j->parent >= 0) {
            const FunkyJoint *to = &g_data->joint[j->parent];
            at[i] = v_add(at[j->parent], q_turn(up, v_sub(rest, (Vec){to->at[0], to->at[1], to->at[2]})));
        }
        if (g_joint[i].hers == HER_SPINE_1) at[i] = v_add(at[i], v_scale(p->moved, 1 / SCALE));
        turn[i] = g_joint[i].hers < 0 ? up : q_mul(q_part(q_mul(p->turn[g_joint[i].hers], q_inv(up)), g_joint[i].share), up);
        Quat q = turn[i];
        const float r[9] = {1 - 2 * (q.y * q.y + q.z * q.z), 2 * (q.x * q.y - q.w * q.z), 2 * (q.x * q.z + q.w * q.y),
                            2 * (q.x * q.y + q.w * q.z), 1 - 2 * (q.x * q.x + q.z * q.z), 2 * (q.y * q.z - q.w * q.x),
                            2 * (q.x * q.z - q.w * q.y), 2 * (q.y * q.z + q.w * q.x), 1 - 2 * (q.x * q.x + q.y * q.y)};
        memcpy(move[i].r, r, sizeof r);
        Vec off = v_sub(at[i], q_turn(q, rest));
        move[i].at[0] = off.x, move[i].at[1] = off.y, move[i].at[2] = off.z;
    }
}

// Places and normals of the body, into arrays of Vector3.
static void skin(const Move *move, float *restrict at, float *restrict normal) {
    const FunkyVertex *v = g_data->surface[FUNKY_BODY].vertex;
    for (int i = 0, n = g_data->surface[FUNKY_BODY].vertices; i < n; i++, v++, at += 3, normal += 3) {
        float m[12] = {0};
        for (int k = 0; k < 4; k++) {
            if (v->weight[k] <= 0) continue;
            const float *from = move[v->joint[k]].r;   // the turn and the place behind it
            for (int e = 0; e < 12; e++) m[e] += v->weight[k] * from[e];
        }
        for (int k = 0; k < 3; k++) {
            at[k] = m[3 * k] * v->at[0] + m[3 * k + 1] * v->at[1] + m[3 * k + 2] * v->at[2] + m[9 + k];
            normal[k] = m[3 * k] * v->normal[0] + m[3 * k + 1] * v->normal[1] + m[3 * k + 2] * v->normal[2];
        }
    }
}

// ---- kept objects
enum {
    KEEP_FACE, KEEP_PLACES, KEEP_NORMALS, KEEP_MATERIAL, KEEP_BOARD_MESH = KEEP_MATERIAL + FUNKY_SURFACES, KEEP_MESH,
    KEEP_BODY = KEEP_MESH + DIXIE_MODELS, KEEP_BOARD = KEEP_BODY + DIXIE_MODELS, KEPT = KEEP_BOARD + DIXIE_MODELS
};
static uint64_t g_main, g_kept;
static struct { int shown, board; } g_worn[DIXIE_MODELS];
static struct { uint64_t module; float time; } g_jump;   // the flutter going on
static int g_board;   // frames for which the board is still out

static uint64_t kept(int i) { return LD64(g_kept + ARRAY_DATA + 8 * (uint64_t)i); }
static void keep(int i, uint64_t obj) { unity_store(g_kept + ARRAY_DATA + 8 * (uint64_t)i, obj); }

static int ready(Cpu *c) {
    if (!g_ready) return 0;
    if (g_kept) return 1;
    uint64_t all = unity_array(c, unity_type_by_name(c, "System.Object"), KEPT);
    if (!all) return 0;
    unity_keep(c, g_kept = all);
    find_joints();
    return 1;
}

static uint64_t make_texture(Cpu *c, int width, int height, const uint8_t *rgba) {
    enum { RGBA32 = 4 };
    const DkcrOff *o = dkcr_off();
    uint64_t t = unity_blank(c, "UnityEngine.Texture2D");
    if (!t) return 0;
    rt_call(c, g_main + o->fn_texture_init, 6, t, (uint64_t)width, (uint64_t)height, (uint64_t)RGBA32, 1ull, 0ull);
    if (!unity_alive(t)) return 0;
    unity_keep_asset(c, t);
    uint64_t to = unity_call(c, o->fn_texture_pixels, 1, t, 0, 0);
    if (to) memcpy((void *)(uintptr_t)to, rgba, (size_t)width * (size_t)height * 4);
    unity_call(c, o->fn_texture_apply, 2, t, 1, 1);
    return t;
}

uint64_t funky_face(Cpu *c) {
    if (!ready(c)) return 0;
    if (unity_alive(kept(KEEP_FACE))) return kept(KEEP_FACE);
    uint64_t t = make_texture(c, FACE_SIZE, FACE_SIZE, g_face);
    if (!t) return 0;
    const float rect_and_middle[6] = {0, 0, FACE_SIZE, FACE_SIZE, 0.5f, 0.5f};
    for (int i = 0; i < 6; i++) c->v[i] = 0, memcpy(&c->v[i], &rect_and_middle[i], 4);
    uint64_t s = unity_call(c, dkcr_off()->fn_new_sprite, 0, t, 0, 0);
    if (!unity_alive(s)) return 0;
    unity_keep_asset(c, s);
    keep(KEEP_FACE, s);
    return s;
}

static uint64_t make_array(Cpu *c, const char *type, int n) { return unity_array(c, unity_type_by_name(c, type), (uint32_t)n); }

static void set_places(Cpu *c, uint64_t mesh) {
    unity_call(c, dkcr_off()->fn_mesh_vertices, 1, mesh, kept(KEEP_PLACES), 0);
    unity_call(c, dkcr_off()->fn_mesh_normals, 1, mesh, kept(KEEP_NORMALS), 0);
}

static uint64_t make_mesh(Cpu *c, FunkySurface s) {
    const DkcrOff *o = dkcr_off();
    int vertices = g_data->surface[s].vertices, indices = g_data->surface[s].indices;
    uint64_t mesh = unity_blank(c, "UnityEngine.Mesh");
    if (!mesh) return 0;
    unity_call(c, o->fn_mesh_init, 0, mesh, 0, 0);
    if (!unity_alive(mesh)) return 0;
    unity_keep_asset(c, mesh);
    uint64_t uv = make_array(c, "UnityEngine.Vector2", vertices);
    if (!uv) return 0;
    for (int i = 0; i < vertices; i++) memcpy((void *)(uintptr_t)(uv + ARRAY_DATA + 8 * (uint64_t)i), g_data->surface[s].vertex[i].uv, 8);
    keep(KEEP_PLACES, make_array(c, "UnityEngine.Vector3", vertices));
    keep(KEEP_NORMALS, make_array(c, "UnityEngine.Vector3", vertices));
    if (!kept(KEEP_PLACES) || !kept(KEEP_NORMALS)) return 0;
    for (int i = 0; i < vertices; i++) {
        memcpy((void *)(uintptr_t)(kept(KEEP_PLACES) + ARRAY_DATA + 12 * (uint64_t)i), g_data->surface[s].vertex[i].at, 12);
        memcpy((void *)(uintptr_t)(kept(KEEP_NORMALS) + ARRAY_DATA + 12 * (uint64_t)i), g_data->surface[s].vertex[i].normal, 12);
    }
    set_places(c, mesh);
    unity_call(c, o->fn_mesh_uv, 1, mesh, uv, 0);
    uint64_t index = make_array(c, "System.Int32", indices);
    if (!index) return 0;
    for (int i = 0; i < indices; i++) ST32(index + ARRAY_DATA + 4 * (uint64_t)i, g_data->surface[s].index[i]);
    unity_call(c, o->fn_mesh_triangles, 1, mesh, index, 0);
    return mesh;
}

// Hers with his picture; his body's arrays stay for skin().
static int make_looks(Cpu *c, uint64_t hers) {
    if (unity_alive(kept(KEEP_MATERIAL))) return 1;
    const DkcrOff *o = dkcr_off();
    uint64_t type = unity_type_by_name(c, "UnityEngine.Renderer"), model = 0;
    char name[64];
    for (int i = 0, n = unity_children(c, hers); i < n && !model; i++) {
        uint64_t renderer = unity_component(c, unity_child(c, hers, i), type), m = unity_alive(renderer) ? unity_call(c, o->fn_shared_material, 0, renderer, 0, 0) : 0;
        if (unity_alive(m) && !strncmp(unity_text(unity_call(c, o->fn_get_name, 0, m, 0, 0), name, sizeof name), "DX_Body", 7)) model = m;
    }
    if (!model) return 0;
    if (!kept(KEEP_BOARD_MESH)) keep(KEEP_BOARD_MESH, make_mesh(c, FUNKY_BOARD));
    for (int s = FUNKY_SURFACES - 1; s >= 0; s--) {
        uint64_t m = unity_call(c, o->fn_copy_object, 1, model, 0, 0);
        uint64_t t = make_texture(c, g_data->surface[s].width, g_data->surface[s].height, g_data->surface[s].rgba);
        if (!unity_alive(m) || !t) return 0;
        unity_keep_asset(c, m);
        unity_call(c, o->fn_set_main_texture, 1, m, t, 0);
        unity_call(c, o->fn_set_texture, 2, m, unity_string(c, "_BumpMap"), 0);   // hers does not fit him
        keep(KEEP_MATERIAL + s, m);
    }
    return 1;
}

static uint64_t make_part(Cpu *c, uint64_t hers, uint64_t mesh, uint64_t material, int layer) {
    const DkcrOff *o = dkcr_off();
    uint64_t object = unity_blank(c, "UnityEngine.GameObject");
    if (!object || !unity_alive(mesh)) return 0;
    unity_call(c, o->fn_object_init, 1, object, unity_string(c, "Funky"), 0);
    uint64_t filter = unity_call(c, o->fn_add_component, 1, object, unity_type_by_name(c, "UnityEngine.MeshFilter"), 0);
    uint64_t renderer = unity_call(c, o->fn_add_component, 1, object, unity_type_by_name(c, "UnityEngine.MeshRenderer"), 0);
    if (!unity_alive(filter) || !unity_alive(renderer)) return 0;
    unity_call(c, o->fn_filter_mesh, 1, filter, mesh, 0);
    unity_call(c, o->fn_set_material, 1, renderer, material, 0);
    unity_set_layer(c, renderer, layer);
    uint64_t t = unity_transform(c, renderer);
    unity_call(c, o->fn_set_parent, 2, t, hers, 0);
    unity_set(c, o->fn_set_local_position, t, (const float[4]){0, 0, 0, 0});
    unity_set(c, o->fn_set_local_rotation, t, (const float[4]){0, 0, 0, 1});
    unity_set(c, o->fn_set_local_scale, t, (const float[4]){SCALE, SCALE, SCALE, 0});
    unity_set_active(c, t, 0);
    return t;
}

static int dress(Cpu *c, int m, uint64_t hers, int layer) {
    if (!make_looks(c, hers)) return rt_log("funky: his model could not be made"), 0;
    if (!unity_alive(kept(KEEP_MESH + m))) {
        keep(KEEP_MESH + m, make_mesh(c, FUNKY_BODY));
        unity_call(c, dkcr_off()->fn_mesh_dynamic, 0, kept(KEEP_MESH + m), 0, 0);
    }
    keep(KEEP_BODY + m, make_part(c, hers, kept(KEEP_MESH + m), kept(KEEP_MATERIAL + FUNKY_BODY), layer));
    keep(KEEP_BOARD + m, make_part(c, hers, kept(KEEP_BOARD_MESH), kept(KEEP_MATERIAL + FUNKY_BOARD), layer));
    memset(&g_worn[m], 0, sizeof g_worn[m]);
    return kept(KEEP_BODY + m) && kept(KEEP_BOARD + m);
}

static void show_board(Cpu *c, int m, int on) {
    if (g_worn[m].board != on) unity_set_active(c, kept(KEEP_BOARD + m), g_worn[m].board = on);
}

static void show(Cpu *c, int m, int on) {
    unity_set_active(c, kept(KEEP_BODY + m), on);
    if (!on) show_board(c, m, 0);
}

static void pose(Cpu *c, int m, const DixiePose *p) {
    Move move[256];
    move_joints(p, move);
    skin(move, (float *)(uintptr_t)(kept(KEEP_PLACES) + ARRAY_DATA), (float *)(uintptr_t)(kept(KEEP_NORMALS) + ARRAY_DATA));
    set_places(c, kept(KEEP_MESH + m));
    unity_call(c, dkcr_off()->fn_mesh_bounds, 0, kept(KEEP_MESH + m), 0, 0);
    show_board(c, m, g_board > 0);
}

static const KongBody g_body = {dress, show, pose};

const KongBody *funky_body(void) { return second_kong() == FUNKY && g_kept ? &g_body : NULL; }

void funky_frame(Cpu *c) {
    if (g_board) g_board--;
    if (!g_kept && second_kong() == FUNKY) ready(c);
}

// ---- the second jump
static __thread int g_inside;

static float rise(float t) {
    float left = 1 - fminf(t / JUMP_TIME, 1);
    return JUMP_HEIGHT * (1 - left * left);
}

static int hook_impulse(Cpu *c, void *arg) {   // how far the flutter moves the player in this tick, a Vector3
    (void)arg;
    if (g_inside || second_kong() != FUNKY) return 0;
    uint64_t module = c->x[0];
    float time, up;
    memcpy(&time, (void *)(uintptr_t)(module + FLUTTER_TIME), 4);
    if (g_jump.module != module || time < g_jump.time) g_jump.time = 0;
    g_inside = 1;
    unity_call(c, dkcr_off()->flutter_impulse, 0, module, 0, 0);
    g_inside = 0;
    memcpy(&up, &c->v[1], 4);
    up += rise(time) - rise(g_jump.time);
    memcpy(&c->v[1], &up, 4);
    g_jump.module = module, g_jump.time = time, g_board = 3;
    return 1;
}

static int hook_avoids(Cpu *c, void *arg) {   // (player, damage)
    (void)arg;
    if ((uint32_t)c->x[1] != HAZARD || second_kong() != FUNKY) return 0;
    Cpu entry = *c;
    uint64_t player = c->x[0], body = LD64(player + PLAYER_BODY);
    int himself;
    float up = 0;
    if (unity_ok(body)) memcpy(&up, (void *)(uintptr_t)(body + BODY_RISE), 4);
    int stands = up <= 0.01f && second_kong_with(c, player, &himself);
    *c = entry;
    if (!stands) return 0;
    g_board = 15;
    c->x[0] = 1;
    return 1;
}

void funky_init(uint64_t main_base) {
    g_main = main_base;
    const char *romfs = rt_config()->freeze_romfs;
    if (!romfs) return;
    plat_thread_detach(plat_thread_new(load, (void *)(uintptr_t)romfs, "funky"));
    rt_entry_hook_set(g_main + dkcr_off()->flutter_impulse, hook_impulse, NULL);
    rt_entry_hook_set(g_main + dkcr_off()->player_avoids, hook_avoids, NULL);
}
