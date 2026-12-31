// Country-Box: Cranky's body (dkcr_cranky.h). Returns HD has his model in his shop on the island map, with the shop's animations
// only. It is copied there once and kept; every model of Dixie in a level gets a copy of its own, whose joints turn by what hers
// have turned from the rest pose. Hers stays, on a layer no camera draws. The pogo cane is CPlayerModulePogoStick, which the game
// gives to every second Kong and asks only for Cranky.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "dkcr_cranky.h"
#include "dkcr_offsets.h"
#include "dkcr_unity.h"

#define SCALE 0.69f       // his model to her height
#define STRAIGHT 0.7f     // how much of his stoop is taken out, so that he looks ahead where she does
#define LAYER_UNSEEN 3
#define SETTLE_FRAMES 10  // a model lists its own renderers in its first frames
#define MODELS 16
#define RENDERERS 24
// KONGPlayer
#define PLAYER_ACTOR 0x40
#define ACTOR_KONG 0x18   // ECharacterType
#define PLAYER_MOUNT 0x1c0
#define PLAYER_POGO 0x1e0
#define POGO_STATE 0x18
#define POGO_ACTIVE 2
#define FUR_RENDERER 0x90   // FurController's SkinnedMeshRenderer
// the shop's model: children of its node, by index
enum { PART_CHAIR = 1, PART_CLOSED_EYES = 5, PART_CANE_PLANTED = 6, PART_CANE_IN_HAND = 7 };

typedef struct { float x, y, z, w; } Quat;
typedef struct { float x, y, z; } Vec;

static const Quat NO_TURN = {0, 0, 0, 1}, HALF_TURN = {0, 1, 0, 0};   // he faces away from her

static Quat q_mul(Quat a, Quat b) {
    return (Quat){a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                  a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
static Quat q_inv(Quat a) { return (Quat){-a.x, -a.y, -a.z, a.w}; }
static Quat q_unit(Quat q) {
    float n = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n < 1e-4f ? (Quat){1, 0, 0, 0} : (Quat){q.x / n, q.y / n, q.z / n, q.w / n};
}
static Vec q_turn(Quat q, Vec v) {
    Quat r = q_mul(q_mul(q, (Quat){v.x, v.y, v.z, 0}), q_inv(q));
    return (Vec){r.x, r.y, r.z};
}
static Vec v_add(Vec a, Vec b) { return (Vec){a.x + b.x, a.y + b.y, a.z + b.z}; }
static Vec v_sub(Vec a, Vec b) { return (Vec){a.x - b.x, a.y - b.y, a.z - b.z}; }
static Vec v_scale(Vec a, float k) { return (Vec){a.x * k, a.y * k, a.z * k}; }
static float v_dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
// The shortest turn from a to b.
static Quat q_arc(Vec a, Vec b) {
    float l = sqrtf(v_dot(a, a) * v_dot(b, b));
    if (l < 1e-9f) return NO_TURN;
    return q_unit((Quat){(a.y * b.z - a.z * b.y) / l, (a.z * b.x - a.x * b.z) / l, (a.x * b.y - a.y * b.x) / l, 1 + v_dot(a, b) / l});
}

// ---- the joints. Hers lie flat under her model and have no hips; his form a tree.
typedef enum { BODY, BACK, HEAD, COLLAR, SHOULDER, ELBOW, FINGER, HAND, HIP, KNEE, FOOT } Part;
#define SKELETON "root/Skeleton_Root"
#define ROCKER SKELETON "/rocker_jnt"
#define SPINE ROCKER "/spine_base_jnt"
#define CHEST SPINE "/spine_1_jnt/spine_chest_jnt"
#define NECK CHEST "/neck_jnt"
#define SKULL NECK "/head_scalecomp_jnt/head_jnt"
#define SHOULDER_OF(s) CHEST "/collar_" s "_jnt/shoulder_" s "_jnt"
#define ELBOW_OF(s) SHOULDER_OF(s) "/elbow_" s "_jnt"
#define WRIST_OF(s) ELBOW_OF(s) "/wrist_scalecomp_" s "_jnt/wrist_" s "_jnt"
#define HIP_OF(s) ROCKER "/pelvis_jnt/hip_" s "_jnt"
#define KNEE_OF(s) HIP_OF(s) "/knee_" s "_jnt"
#define FINGER_OF(s, his, hers)                                                                                        \
    {WRIST_OF(s) "/" his "_base_" s "_jnt", s "_" hers "_1_jnt", FINGER},                                             \
    {WRIST_OF(s) "/" his "_base_" s "_jnt/" his "_mid_" s "_jnt", s "_" hers "_2_jnt", FINGER},                       \
    {WRIST_OF(s) "/" his "_base_" s "_jnt/" his "_mid_" s "_jnt/" his "_tip_" s "_jnt", s "_" hers "_3_jnt", FINGER}
#define SIDE(s)                                                                                                        \
    {CHEST "/collar_" s "_jnt", s "_collar_jnt", COLLAR}, {SHOULDER_OF(s), s "_shoulder_jnt", SHOULDER},              \
    {ELBOW_OF(s), s "_elbow_jnt", ELBOW}, {WRIST_OF(s), s "_wrist_jnt", HAND},                                        \
    {WRIST_OF(s) "/thumb_base_" s "_jnt", s "_thumb_1_jnt", FINGER},                                                  \
    {WRIST_OF(s) "/thumb_base_" s "_jnt/thumb_tip_" s "_jnt", s "_thumb_2_jnt", FINGER},                              \
    FINGER_OF(s, "pointer", "index"), FINGER_OF(s, "index", "index"), FINGER_OF(s, "ring", "ring"),                   \
    FINGER_OF(s, "pinky", "ring"),                                                                                    \
    {HIP_OF(s), NULL, HIP}, {KNEE_OF(s), s "_knee_jnt", KNEE}, {KNEE_OF(s) "/ankle_" s "_jnt", s "_ankle_jnt", FOOT}, \
    {KNEE_OF(s) "/ankle_" s "_jnt/toe_" s "_jnt", s "_ball_jnt", FOOT}
// parents before their children; a hip is followed by its knee
static const struct { const char *his, *hers; Part part; } joints[] = {
    {ROCKER "/pelvis_jnt", "spine_1_jnt", BODY}, {SPINE, "spine_1_jnt", BACK}, {SPINE "/spine_1_jnt", "spine_2_jnt", BACK},
    {CHEST, "spine_4_jnt", BACK}, {SKULL, "head_jnt", HEAD}, {SKULL "/jaw_jnt", "jaw_jnt", HEAD}, SIDE("l"), SIDE("r"),
};
enum { JOINTS = sizeof joints / sizeof *joints, SIDE_JOINTS = (JOINTS - 6) / 2 };
static int right_of(int joint) { return joint >= 6 + SIDE_JOINTS; }

// The rest poses, each in its model's space.
static struct {
    int his, hers;                // known
    Quat him[JOINTS], her[JOINTS];
    Vec pelvis, back;             // his
    Vec spine, hip[2], knee[2];   // hers
    Quat up;                      // his back towards hers
} g_rest;

// ---- kept objects
enum { KEEP_MASTER, KEEP_SHOP, KEEP_RENDERER_TYPE, KEEP_BEHAVIOUR_TYPE, KEEP_MODEL, KEEP_PARTS = KEEP_MODEL + MODELS, KEPT = KEEP_PARTS + MODELS };
enum { PARTS_HIS, PARTS_HERS = PARTS_HIS + JOINTS, PARTS_RENDERERS = PARTS_HERS + JOINTS, PART_BODY = PARTS_RENDERERS + RENDERERS, PART_ROCKER, PART_CANE, PARTS };
static uint64_t g_main, g_kept;
static int g_shop_wait;
static uint64_t g_pogo;   // the module of the Kong on the cane, while he is the player himself
static __thread int g_inside;
static struct {
    int used, frames, renderers;
    int taken, shown, on_cane;   // her place is his, he is drawn, the cane is under him
    unsigned char layer[RENDERERS];
} g_model[MODELS];

static uint64_t kept(int i) { return g_kept ? LD64(g_kept + ARRAY_DATA + 8 * (uint64_t)i) : 0; }
static void keep(int i, uint64_t obj) { unity_store(g_kept + ARRAY_DATA + 8 * (uint64_t)i, obj); }
static uint64_t part(int model, int i) { return LD64(kept(KEEP_PARTS + model) + ARRAY_DATA + 8 * (uint64_t)i); }

// ---- engine calls
static uint64_t child(Cpu *c, uint64_t t, int i) { return unity_call(c, dkcr_off()->fn_get_child, 1, t, (uint64_t)i, 0); }
static int children(Cpu *c, uint64_t t) { return (int)unity_call(c, dkcr_off()->fn_child_count, 0, t, 0, 0); }
static uint64_t object_of(Cpu *c, uint64_t t) { return unity_call(c, dkcr_off()->fn_get_gameobject, 0, t, 0, 0); }
static void set_active(Cpu *c, uint64_t t, int on) { unity_call(c, dkcr_off()->fn_set_active, 1, object_of(c, t), (uint64_t)on, 0); }
static uint64_t component(Cpu *c, uint64_t t, uint64_t type) { return type ? unity_call(c, dkcr_off()->fn_get_component, 1, t, type, 0) : 0; }
static int layer_of(Cpu *c, uint64_t t) { return (int)unity_call(c, dkcr_off()->fn_get_layer, 0, object_of(c, t), 0, 0); }
static void set_layer(Cpu *c, uint64_t t, int layer) { unity_call(c, dkcr_off()->fn_set_layer, 1, object_of(c, t), (uint64_t)layer, 0); }

static void set_layers(Cpu *c, uint64_t t, int layer, int depth) {
    set_layer(c, t, layer);
    for (int i = 0, n = depth < 24 ? children(c, t) : 0; i < n; i++) set_layers(c, child(c, t, i), layer, depth + 1);
}

static Quat get4(Cpu *c, uint64_t fn, uint64_t t) {
    float v[4];
    unity_get(c, fn, t, v);
    return (Quat){v[0], v[1], v[2], v[3]};
}
static void set4(Cpu *c, uint64_t fn, uint64_t t, Quat q) { unity_set(c, fn, t, (const float[4]){q.x, q.y, q.z, q.w}); }
static Vec get3(Cpu *c, uint64_t fn, uint64_t t) {
    Quat q = get4(c, fn, t);
    return (Vec){q.x, q.y, q.z};
}
static void set3(Cpu *c, uint64_t fn, uint64_t t, Vec v) { set4(c, fn, t, (Quat){v.x, v.y, v.z, 0}); }

static uint64_t her_joint(Cpu *c, uint64_t body, const char *name) {
    char path[64];
    snprintf(path, sizeof path, "Dixie:%s", name);
    return unity_find(c, body, path);
}

// ---- the rest poses
static void learn_his(Cpu *c, uint64_t body) {
    const DkcrOff *o = dkcr_off();
    Quat turned = q_inv(get4(c, o->fn_rotation, body));
    for (int i = 0; i < JOINTS; i++) g_rest.him[i] = q_mul(turned, get4(c, o->fn_rotation, unity_find(c, body, joints[i].his)));
    Vec at = get3(c, o->fn_position, body), pelvis = get3(c, o->fn_position, unity_find(c, body, joints[0].his));
    Vec spine = get3(c, o->fn_position, unity_find(c, body, SPINE)), neck = get3(c, o->fn_position, unity_find(c, body, NECK));
    g_rest.pelvis = q_turn(HALF_TURN, q_turn(turned, v_sub(pelvis, at)));
    g_rest.back = q_turn(HALF_TURN, q_turn(turned, v_sub(neck, spine)));
    g_rest.his = 1;
}

static void learn_hers(Cpu *c, uint64_t body) {
    const DkcrOff *o = dkcr_off();
    for (int i = 0; i < JOINTS; i++)
        if (joints[i].hers) g_rest.her[i] = get4(c, o->fn_local_rotation, her_joint(c, body, joints[i].hers));
    g_rest.spine = get3(c, o->fn_local_pos, her_joint(c, body, "spine_1_jnt"));
    g_rest.knee[0] = get3(c, o->fn_local_pos, her_joint(c, body, "l_knee_jnt"));
    g_rest.knee[1] = get3(c, o->fn_local_pos, her_joint(c, body, "r_knee_jnt"));
    for (int s = 0; s < 2; s++) g_rest.hip[s] = (Vec){g_rest.knee[s].x, g_rest.spine.y - 0.03f, 0};
    Vec hers = v_sub(get3(c, o->fn_local_pos, her_joint(c, body, "head_jnt")), get3(c, o->fn_local_pos, her_joint(c, body, "spine_2_jnt")));
    Quat a = q_arc(g_rest.back, hers);
    g_rest.up = q_unit((Quat){a.x * STRAIGHT, a.y * STRAIGHT, a.z * STRAIGHT, 1 - STRAIGHT + STRAIGHT * a.w});
    g_rest.hers = 1;
}

// ---- his model
static int has(Cpu *c, uint64_t body, const char *path) { return unity_alive(unity_find(c, body, path)); }

// The shop's model without its chair, asleep until a copy is taken.
static void take_master(Cpu *c) {
    const DkcrOff *o = dkcr_off();
    uint64_t body = unity_call(c, o->fn_instantiate_parent, 3, kept(KEEP_SHOP), 0, 0);
    if (!unity_alive(body)) return;
    uint64_t still = component(c, body, kept(KEEP_BEHAVIOUR_TYPE));   // its Animator
    if (unity_alive(still)) unity_call(c, o->fn_set_behaviour_enabled, 1, still, 0, 0);
    for (int i = 0, n = children(c, body); i < n; i++) {
        uint64_t t = child(c, body, i), renderer = component(c, t, kept(KEEP_RENDERER_TYPE));
        if (unity_alive(renderer)) unity_call(c, o->fn_set_renderer_enabled, 1, renderer, 1, 0);
        set_active(c, t, i != PART_CHAIR && i != PART_CLOSED_EYES && i != PART_CANE_PLANTED);
    }
    set_active(c, body, 0);
    unity_call(c, o->fn_dont_destroy, 1, object_of(c, body), 0, 0);
    keep(KEEP_MASTER, body);
    rt_log("cranky: his model is taken from the shop");
}

static void add_model(Cpu *c, uint64_t body) {
    (void)c;
    for (int i = 0; i < MODELS; i++) {
        if (g_model[i].used) continue;
        memset(&g_model[i], 0, sizeof g_model[i]);
        g_model[i].used = 1;
        keep(KEEP_MODEL + i, body);
        return;
    }
    rt_log("cranky: more than %d models of Dixie", MODELS);
}

static void drop_model(int m) {
    g_model[m].used = 0;
    keep(KEEP_MODEL + m, 0);
    keep(KEEP_PARTS + m, 0);
}

static void dress(Cpu *c, int m) {   // gives model m its copy of him
    const DkcrOff *o = dkcr_off();
    uint64_t hers = kept(KEEP_MODEL + m), parts = unity_array(c, unity_type_named(c, hers, "Object"), PARTS);
    if (!parts) return;
    keep(KEEP_PARTS + m, parts);
    int n = 0;
    for (int i = 0, k = children(c, hers); i < k && n < RENDERERS; i++) {
        uint64_t t = child(c, hers, i);
        uint64_t renderer = component(c, t, kept(KEEP_RENDERER_TYPE));
        if (!unity_alive(renderer)) continue;
        g_model[m].layer[n] = (unsigned char)layer_of(c, t);
        unity_store(parts + ARRAY_DATA + 8 * (uint64_t)(PARTS_RENDERERS + n++), renderer);
    }
    g_model[m].renderers = n;
    uint64_t body = unity_call(c, o->fn_instantiate_parent, 3, kept(KEEP_MASTER), hers, 0);
    if (!n || !unity_alive(body)) return drop_model(m);
    unity_store(parts + ARRAY_DATA + 8 * PART_BODY, body);
    set_layers(c, body, g_model[m].layer[0], 0);
    set3(c, o->fn_set_local_position, body, (Vec){0, 0, 0});
    set4(c, o->fn_set_local_rotation, body, HALF_TURN);
    set3(c, o->fn_set_local_scale, body, (Vec){SCALE, SCALE, SCALE});
    for (int i = 0; i < JOINTS; i++) {
        unity_store(parts + ARRAY_DATA + 8 * (uint64_t)(PARTS_HIS + i), unity_find(c, body, joints[i].his));
        if (joints[i].hers) unity_store(parts + ARRAY_DATA + 8 * (uint64_t)(PARTS_HERS + i), her_joint(c, hers, joints[i].hers));
    }
    unity_store(parts + ARRAY_DATA + 8 * PART_ROCKER, unity_find(c, body, ROCKER));
    unity_store(parts + ARRAY_DATA + 8 * PART_CANE, unity_find(c, body, "staff_world_jnt"));
}

// On the cane: upright, both hands before the chest, knees drawn up.
static Quat pogo_turn(int i, Quat as_hers) {
    static const Vec upper_arm = {0.35f, -0.35f, 0.85f}, forearm = {-0.45f, -0.45f, 0.75f}, thigh = {0.35f, -0.45f, 0.8f}, shin = {-0.2f, -0.95f, -0.2f};
    float side = g_rest.knee[right_of(i)].x > 0 ? 1.0f : -1.0f;
    Vec to;
    switch (joints[i].part) {
    case FINGER: return as_hers;
    case SHOULDER: to = upper_arm; break;
    case ELBOW: to = forearm; break;
    case HIP: to = thigh; break;
    case KNEE: to = shin; break;
    default: return NO_TURN;
    }
    int arm = joints[i].part == SHOULDER || joints[i].part == ELBOW;
    to.x *= side;
    return q_arc(arm ? (Vec){side, 0, 0} : (Vec){0, -1, 0}, to);
}

static void pose(Cpu *c, int m, int on_cane) {
    const DkcrOff *o = dkcr_off();
    uint64_t hers = kept(KEEP_MODEL + m);
    Quat space = get4(c, o->fn_rotation, hers), spine_turn = NO_TURN;
    Vec at = get3(c, o->fn_position, hers), spine = get3(c, o->fn_local_pos, part(m, PARTS_HERS));
    for (int i = 0; i < JOINTS; i++) {
        uint64_t joint = part(m, PARTS_HIS + i);
        if (!unity_alive(joint)) continue;
        Quat turn;   // from the rest pose, in her model's space
        if (joints[i].part == HIP) {   // towards her knee
            int s = right_of(i);
            Vec hip = v_add(spine, q_turn(spine_turn, v_sub(g_rest.hip[s], g_rest.spine)));
            Vec thigh = q_turn(spine_turn, v_sub(g_rest.knee[s], g_rest.hip[s]));
            turn = q_mul(q_arc(thigh, v_sub(get3(c, o->fn_local_pos, part(m, PARTS_HERS + i + 1)), hip)), spine_turn);
        } else {
            turn = q_mul(get4(c, o->fn_local_rotation, part(m, PARTS_HERS + i)), q_inv(g_rest.her[i]));
            if (!i) spine_turn = turn;
        }
        if (on_cane) turn = pogo_turn(i, turn);
        if (joints[i].part == BACK || joints[i].part == COLLAR) turn = q_mul(turn, g_rest.up);
        set4(c, o->fn_set_rotation, joint, q_mul(space, q_mul(turn, q_mul(HALF_TURN, g_rest.him[i]))));
    }
    // the pelvis in its rest place, moved as her spine is
    Vec pelvis = v_add(at, q_turn(space, v_add(v_scale(g_rest.pelvis, SCALE), v_sub(spine, g_rest.spine))));
    Vec now = get3(c, o->fn_position, part(m, PARTS_HIS)), rocker = get3(c, o->fn_position, part(m, PART_ROCKER));
    set3(c, o->fn_set_position, part(m, PART_ROCKER), v_add(rocker, v_sub(pelvis, now)));
    if (!on_cane) return;
    static const Quat down = {0.70710678f, 0, 0, 0.70710678f};
    enum { LEFT_WRIST = 9, RIGHT_WRIST = LEFT_WRIST + SIDE_JOINTS };
    Vec hands = v_add(get3(c, o->fn_position, part(m, PARTS_HIS + LEFT_WRIST)), get3(c, o->fn_position, part(m, PARTS_HIS + RIGHT_WRIST)));
    set3(c, o->fn_set_position, part(m, PART_CANE), v_scale(hands, 0.5f));
    set4(c, o->fn_set_rotation, part(m, PART_CANE), down);
}

// Hers out of sight and his as visible as the game wants hers, or the other way round.
static void show(Cpu *c, int m, int him) {
    const DkcrOff *o = dkcr_off();
    int visible = 0;
    for (int i = 0; i < g_model[m].renderers; i++) {
        uint64_t renderer = part(m, PARTS_RENDERERS + i);
        if (!unity_alive(renderer)) continue;
        visible |= (int)(unity_call(c, o->fn_renderer_enabled, 0, renderer, 0, 0) & 1);
        int layer = layer_of(c, renderer);
        if (him && layer != LAYER_UNSEEN) g_model[m].layer[i] = (unsigned char)layer, set_layer(c, renderer, LAYER_UNSEEN);
        if (!him && layer == LAYER_UNSEEN) set_layer(c, renderer, g_model[m].layer[i]);
    }
    him = him && visible;
    if (him != g_model[m].shown) set_active(c, part(m, PART_BODY), g_model[m].shown = him);
}

static void model_frame(Cpu *c, int m, int chosen) {
    uint64_t hers = kept(KEEP_MODEL + m);
    if (!unity_alive(hers)) return drop_model(m);
    if (g_model[m].frames < SETTLE_FRAMES) {
        g_model[m].frames++;
        return;
    }
    if (!kept(KEEP_PARTS + m)) {
        if (chosen) dress(c, m);
        return;
    }
    if (!(unity_call(c, dkcr_off()->fn_active_in_hierarchy, 0, object_of(c, hers), 0, 0) & 1)) return;
    if (chosen || g_model[m].taken) show(c, m, chosen);
    g_model[m].taken = chosen;
    if (!g_model[m].shown) return;
    int on_cane = g_pogo && LD32(g_pogo + POGO_STATE) == POGO_ACTIVE;
    if (on_cane != g_model[m].on_cane) {
        g_model[m].on_cane = on_cane;
        set_active(c, child(c, part(m, PART_BODY), PART_CANE_PLANTED), on_cane);
        set_active(c, child(c, part(m, PART_BODY), PART_CANE_IN_HAND), !on_cane);
    }
    pose(c, m, on_cane);
}

static int ready(void) { return cranky_chosen() && unity_alive(kept(KEEP_MASTER)); }

// ---- hooks
static void meet_model(Cpu *c, uint64_t model) {
    uint64_t t = unity_transform(c, model), body = unity_alive(t) ? unity_find(c, t, "f") : 0;
    if (!unity_alive(body)) return;
    if (has(c, body, "Dixie:l_knee_jnt")) {
        if (!g_rest.his || !g_kept) return;   // no shop was seen yet
        if (!g_rest.hers) learn_hers(c, body);
        g_pogo = 0;   // a new scene
        add_model(c, body);
    } else if (!unity_alive(kept(KEEP_MASTER)) && has(c, body, SKULL "/eyeglasses_jnt")) {
        if (!g_kept) {
            g_kept = unity_array(c, unity_type_named(c, t, "Object"), KEPT);
            if (!g_kept) return;
            unity_keep(c, g_kept);
        }
        uint64_t fur = unity_call(c, dkcr_off()->model_fur, 0, model, 0, 0), renderer = unity_alive(fur) ? LD64(fur + FUR_RENDERER) : 0;
        if (!unity_alive(renderer)) return;
        keep(KEEP_RENDERER_TYPE, unity_type(c, LD64(renderer + OBJ_CLASS)));
        keep(KEEP_BEHAVIOUR_TYPE, unity_type_named(c, model, "Behaviour"));
        learn_his(c, body);
        keep(KEEP_SHOP, body);
        g_shop_wait = SETTLE_FRAMES;
    }
}

static int hook_model(Cpu *c, void *arg) {   // every model of a scene
    (void)arg;
    Cpu entry = *c;
    meet_model(c, c->x[0]);
    *c = entry;
    return 0;
}

static int hook_update(Cpu *c, void *arg) {   // once a frame
    (void)arg;
    if (!g_kept) return 0;
    Cpu entry = *c;
    if (g_shop_wait && !--g_shop_wait) {
        if (unity_alive(kept(KEEP_SHOP))) take_master(c);
        keep(KEEP_SHOP, 0);
    }
    int chosen = ready();
    for (int m = 0; m < MODELS; m++)
        if (g_model[m].used) model_frame(c, m, chosen);
    *c = entry;
    return 0;
}

static uint64_t kong_of(uint64_t player) {
    uint64_t actor = unity_ok(player) ? LD64(player + PLAYER_ACTOR) : 0;
    return unity_ok(actor) ? actor + ACTOR_KONG : 0;
}

// (module, player): the pogo's questions, asked with Dixie, alone or carried by the player, passed off as Cranky.
static int hook_pogo(Cpu *c, void *arg) {
    if (g_inside || !ready()) return 0;
    Cpu entry = *c;
    uint64_t module = c->x[0], player = c->x[1], kong = kong_of(player), mount = kong ? LD64(player + PLAYER_MOUNT) : 0;
    int himself = kong && LD32(kong) == KONG_DIXIE;
    if (!himself) kong = mount ? kong_of(unity_call(c, dkcr_off()->mount_rider, 1, mount, KONG_DIXIE, 0)) : 0;
    if (kong && LD32(kong) == KONG_DIXIE) {
        ST32(kong, KONG_CRANKY);
        g_inside = 1;
        uint64_t answer = unity_call(c, (uint64_t)(uintptr_t)arg, 1, module, player, 0);
        g_inside = 0;
        ST32(kong, KONG_DIXIE);
        if (himself) g_pogo = LD64(player + PLAYER_POGO);
        *c = entry;
        c->x[0] = answer;
        return 1;
    }
    *c = entry;
    return 0;
}

static int hook_flutter(Cpu *c, void *arg) {   // her hair spin
    (void)arg;
    if (!ready()) return 0;
    c->x[0] = 0;
    return 1;
}

void cranky_model_init(uint64_t main_base) {
    const DkcrOff *o = dkcr_off();
    g_main = main_base;
    rt_entry_hook_set(g_main + o->model_awake, hook_model, NULL);
    rt_entry_hook_set(g_main + o->main_update, hook_update, NULL);
    rt_entry_hook_set(g_main + o->pogo_can_jump, hook_pogo, (void *)(uintptr_t)o->pogo_can_jump);
    rt_entry_hook_set(g_main + o->pogo_jump_held, hook_pogo, (void *)(uintptr_t)o->pogo_jump_held);
    rt_entry_hook_set(g_main + o->flutter_can_jump, hook_flutter, NULL);
}
