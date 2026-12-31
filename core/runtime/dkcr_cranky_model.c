// Country-Box: Cranky's body (dkcr_second_kong.h). Returns HD has his model in his shop on the island map, with the shop's
// animations only. It is copied there once and kept; every model of Dixie in a level gets a copy of its own. The pogo cane is
// CPlayerModulePogoStick, which the game gives to every second Kong and asks only for Cranky.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "dkcr_offsets.h"
#include "dkcr_second_kong.h"
#include "dkcr_unity.h"

#define SCALE 0.69f       // his model to her height
#define STRAIGHT 0.7f     // how much of his stoop is taken out, so that he looks ahead where she does
#define SETTLE_FRAMES 10  // the shop sets its model up in its first frames
// KONGPlayer
#define PLAYER_POGO 0x1e0
#define POGO_STATE 0x18
#define POGO_ACTIVE 2
// the shop's model: children of its node, by index
enum { PART_CHAIR = 1, PART_CLOSED_EYES = 5, PART_CANE_PLANTED = 6, PART_CANE_IN_HAND = 7 };

// ---- the joints, parents before their children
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
#define FINGER_OF(s, n, his, hers) \
    {WRIST_OF(s) "/" his "_base_" s "_jnt", HER_SIDED(n, HER_##hers##_1), FINGER}, \
    {WRIST_OF(s) "/" his "_base_" s "_jnt/" his "_mid_" s "_jnt", HER_SIDED(n, HER_##hers##_2), FINGER}, \
    {WRIST_OF(s) "/" his "_base_" s "_jnt/" his "_mid_" s "_jnt/" his "_tip_" s "_jnt", HER_SIDED(n, HER_##hers##_3), FINGER}
#define SIDE(s, n) \
    {CHEST "/collar_" s "_jnt", HER_SIDED(n, HER_COLLAR), COLLAR}, {SHOULDER_OF(s), HER_SIDED(n, HER_SHOULDER), SHOULDER}, \
    {ELBOW_OF(s), HER_SIDED(n, HER_ELBOW), ELBOW}, {WRIST_OF(s), HER_SIDED(n, HER_WRIST), HAND}, \
    {WRIST_OF(s) "/thumb_base_" s "_jnt", HER_SIDED(n, HER_THUMB_1), FINGER}, \
    {WRIST_OF(s) "/thumb_base_" s "_jnt/thumb_tip_" s "_jnt", HER_SIDED(n, HER_THUMB_2), FINGER}, \
    FINGER_OF(s, n, "pointer", INDEX), FINGER_OF(s, n, "index", INDEX), FINGER_OF(s, n, "ring", RING), \
    FINGER_OF(s, n, "pinky", RING), \
    {HIP_OF(s), HER_SIDED(n, HER_HIP), HIP}, {KNEE_OF(s), HER_SIDED(n, HER_KNEE), KNEE}, {KNEE_OF(s) "/ankle_" s "_jnt", HER_SIDED(n, HER_ANKLE), FOOT}, \
    {KNEE_OF(s) "/ankle_" s "_jnt/toe_" s "_jnt", HER_SIDED(n, HER_BALL), FOOT}
static const struct { const char *his; int hers; Part part; } joints[] = {
    {ROCKER "/pelvis_jnt", HER_SPINE_1, BODY}, {SPINE, HER_SPINE_1, BACK}, {SPINE "/spine_1_jnt", HER_SPINE_2, BACK},
    {CHEST, HER_SPINE_4, BACK}, {SKULL, HER_HEAD, HEAD}, {SKULL "/jaw_jnt", HER_JAW, HEAD}, SIDE("l", 0), SIDE("r", 1),
};
enum { JOINTS = sizeof joints / sizeof *joints, SIDE_JOINTS = (JOINTS - 6) / 2 };
static int right_of(int joint) { return joint >= 6 + SIDE_JOINTS; }

// His rest pose in his model's space, which faces -z.
static struct {
    Quat turn[JOINTS];
    Vec pelvis, back;
    Quat up;    // his back towards hers
} g_rest;

// ---- kept objects
enum { KEEP_MASTER, KEEP_SHOP, KEEP_PARTS, KEPT = KEEP_PARTS + DIXIE_MODELS };
enum { PART_BODY = JOINTS, PART_ROCKER, PART_CANE, PARTS };
static uint64_t g_main, g_kept;
static int g_shop_wait;
static uint64_t g_pogo;   // the module of the Kong on the cane, while he is the player himself
static __thread int g_inside;
static int g_on_cane[DIXIE_MODELS];   // the cane is under him

static uint64_t kept(int i) { return LD64(g_kept + ARRAY_DATA + 8 * (uint64_t)i); }
static void keep(int i, uint64_t obj) { unity_store(g_kept + ARRAY_DATA + 8 * (uint64_t)i, obj); }
static uint64_t part(int model, int i) { return LD64(kept(KEEP_PARTS + model) + ARRAY_DATA + 8 * (uint64_t)i); }

// ---- engine calls
static void set_layers(Cpu *c, uint64_t t, int layer, int depth) {
    unity_set_layer(c, t, layer);
    for (int i = 0, n = depth < 24 ? unity_children(c, t) : 0; i < n; i++) set_layers(c, unity_child(c, t, i), layer, depth + 1);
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

// ---- the rest pose
static void learn(Cpu *c, uint64_t body) {
    const DkcrOff *o = dkcr_off();
    Quat turned = q_inv(get4(c, o->fn_rotation, body));
    for (int i = 0; i < JOINTS; i++) g_rest.turn[i] = q_mul(turned, get4(c, o->fn_rotation, unity_find(c, body, joints[i].his)));
    Vec at = get3(c, o->fn_position, body), pelvis = get3(c, o->fn_position, unity_find(c, body, joints[0].his));
    Vec spine = get3(c, o->fn_position, unity_find(c, body, SPINE)), neck = get3(c, o->fn_position, unity_find(c, body, NECK));
    g_rest.pelvis = q_turn(HALF_TURN, q_turn(turned, v_sub(pelvis, at)));
    g_rest.back = q_turn(HALF_TURN, q_turn(turned, v_sub(neck, spine)));
}

// ---- his model
static int has(Cpu *c, uint64_t body, const char *path) { return unity_alive(unity_find(c, body, path)); }

// The shop's model without its chair, asleep until a copy is taken.
static void take_master(Cpu *c) {
    const DkcrOff *o = dkcr_off();
    uint64_t body = unity_call(c, o->fn_instantiate_parent, 3, kept(KEEP_SHOP), 0, 0);
    if (!unity_alive(body)) return;
    uint64_t still = unity_component(c, body, unity_type_by_name(c, "UnityEngine.Behaviour"));   // its Animator
    uint64_t renderer_type = unity_type_by_name(c, "UnityEngine.Renderer");
    if (unity_alive(still)) unity_call(c, o->fn_set_behaviour_enabled, 1, still, 0, 0);
    for (int i = 0, n = unity_children(c, body); i < n; i++) {
        uint64_t t = unity_child(c, body, i), renderer = unity_component(c, t, renderer_type);
        if (unity_alive(renderer)) unity_call(c, o->fn_set_renderer_enabled, 1, renderer, 1, 0);
        unity_set_active(c, t, i != PART_CHAIR && i != PART_CLOSED_EYES && i != PART_CANE_PLANTED);
    }
    unity_set_active(c, body, 0);
    unity_call(c, o->fn_dont_destroy, 1, unity_object(c, body), 0, 0);
    keep(KEEP_MASTER, body);
    rt_log("cranky: his model is taken from the shop");
}

static int dress(Cpu *c, int m, uint64_t hers, int layer) {
    const DkcrOff *o = dkcr_off();
    uint64_t parts = unity_array(c, unity_type_named(c, hers, "Object"), PARTS);
    if (!parts) return 0;
    keep(KEEP_PARTS + m, parts);
    uint64_t body = unity_call(c, o->fn_instantiate_parent, 3, kept(KEEP_MASTER), hers, 0);
    if (!unity_alive(body)) return 0;
    unity_store(parts + ARRAY_DATA + 8 * PART_BODY, body);
    set_layers(c, body, layer, 0);
    set3(c, o->fn_set_local_position, body, (Vec){0, 0, 0});
    set4(c, o->fn_set_local_rotation, body, HALF_TURN);
    set3(c, o->fn_set_local_scale, body, (Vec){SCALE, SCALE, SCALE});
    for (int i = 0; i < JOINTS; i++) unity_store(parts + ARRAY_DATA + 8 * (uint64_t)i, unity_find(c, body, joints[i].his));
    unity_store(parts + ARRAY_DATA + 8 * PART_ROCKER, unity_find(c, body, ROCKER));
    unity_store(parts + ARRAY_DATA + 8 * PART_CANE, unity_find(c, body, "staff_world_jnt"));
    Quat a = q_arc(g_rest.back, dixie_rest()->back);
    g_rest.up = q_unit((Quat){a.x * STRAIGHT, a.y * STRAIGHT, a.z * STRAIGHT, 1 - STRAIGHT + STRAIGHT * a.w});
    g_on_cane[m] = 0;
    return 1;
}

static void show(Cpu *c, int m, int on) { unity_set_active(c, part(m, PART_BODY), on); }

// On the cane: upright, both hands before the chest, knees drawn up.
static Quat pogo_turn(int i, Quat as_hers) {
    static const Vec upper_arm = {0.35f, -0.35f, 0.85f}, forearm = {-0.45f, -0.45f, 0.75f}, thigh = {0.35f, -0.45f, 0.8f}, shin = {-0.2f, -0.95f, -0.2f};
    float side = dixie_rest()->knee[right_of(i)].x > 0 ? 1.0f : -1.0f;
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

static void pose(Cpu *c, int m, const DixiePose *p) {
    const DkcrOff *o = dkcr_off();
    int on_cane = g_pogo && LD32(g_pogo + POGO_STATE) == POGO_ACTIVE;
    if (on_cane != g_on_cane[m]) {
        g_on_cane[m] = on_cane;
        unity_set_active(c, unity_child(c, part(m, PART_BODY), PART_CANE_PLANTED), on_cane);
        unity_set_active(c, unity_child(c, part(m, PART_BODY), PART_CANE_IN_HAND), !on_cane);
    }
    for (int i = 0; i < JOINTS; i++) {
        uint64_t joint = part(m, i);
        if (!unity_alive(joint)) continue;
        Quat turn = p->turn[joints[i].hers];
        if (on_cane) turn = pogo_turn(i, turn);
        if (joints[i].part == BACK || joints[i].part == COLLAR) turn = q_mul(turn, g_rest.up);
        set4(c, o->fn_set_rotation, joint, q_mul(p->space, q_mul(turn, q_mul(HALF_TURN, g_rest.turn[i]))));
    }
    // the pelvis in its rest place, moved as her spine is
    Vec pelvis = v_add(p->at, q_turn(p->space, v_add(v_scale(g_rest.pelvis, SCALE), p->moved)));
    Vec now = get3(c, o->fn_position, part(m, 0)), rocker = get3(c, o->fn_position, part(m, PART_ROCKER));
    set3(c, o->fn_set_position, part(m, PART_ROCKER), v_add(rocker, v_sub(pelvis, now)));
    if (!on_cane) return;
    static const Quat down = {0.70710678f, 0, 0, 0.70710678f};
    enum { LEFT_WRIST = 9, RIGHT_WRIST = LEFT_WRIST + SIDE_JOINTS };
    Vec hands = v_add(get3(c, o->fn_position, part(m, LEFT_WRIST)), get3(c, o->fn_position, part(m, RIGHT_WRIST)));
    set3(c, o->fn_set_position, part(m, PART_CANE), v_scale(hands, 0.5f));
    set4(c, o->fn_set_rotation, part(m, PART_CANE), down);
}

static const KongBody g_body = {dress, show, pose};

static int ready(void) { return second_kong() == CRANKY && g_kept && unity_alive(kept(KEEP_MASTER)); }

const KongBody *cranky_body(void) { return ready() ? &g_body : NULL; }

// ---- the shop
void cranky_meet(Cpu *c, uint64_t body) {
    g_pogo = 0;   // a new scene
    if (g_kept && unity_alive(kept(KEEP_MASTER))) return;
    if (!has(c, body, SKULL "/eyeglasses_jnt")) return;
    if (!g_kept) {
        uint64_t all = unity_array(c, unity_type_named(c, body, "Object"), KEPT);
        if (!all) return;
        unity_keep(c, g_kept = all);
    }
    learn(c, body);
    keep(KEEP_SHOP, body);
    g_shop_wait = SETTLE_FRAMES;
}

void cranky_frame(Cpu *c) {
    if (!g_shop_wait || --g_shop_wait) return;
    if (unity_alive(kept(KEEP_SHOP))) take_master(c);
    keep(KEEP_SHOP, 0);
}

// ---- the pogo cane
// (module, player): the pogo's questions, asked with Dixie, alone or carried by the player, passed off as Cranky.
static int hook_pogo(Cpu *c, void *arg) {
    if (g_inside || !ready()) return 0;
    Cpu entry = *c;
    uint64_t module = c->x[0], player = c->x[1];
    int himself;
    uint64_t kong = second_kong_with(c, player, &himself);
    if (kong) {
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

void cranky_init(uint64_t main_base) {
    const DkcrOff *o = dkcr_off();
    g_main = main_base;
    rt_entry_hook_set(g_main + o->pogo_can_jump, hook_pogo, (void *)(uintptr_t)o->pogo_can_jump);
    rt_entry_hook_set(g_main + o->pogo_jump_held, hook_pogo, (void *)(uintptr_t)o->pogo_jump_held);
    rt_entry_hook_set(g_main + o->flutter_can_jump, hook_flutter, NULL);
}
