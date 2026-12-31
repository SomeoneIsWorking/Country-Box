// See dkcr_dixie.h.
#include <stdio.h>
#include <string.h>

#include "dkcr_dixie.h"
#include "dkcr_offsets.h"
#include "dkcr_unity.h"

#define LAYER_UNSEEN 3
#define SETTLE_FRAMES 10  // a model lists its own renderers in its first frames
#define RENDERERS 24

// Hers lie flat under her model, without hips.
static const char *const middle[HER_LEFT] = {"spine_1_jnt", "spine_2_jnt", "spine_4_jnt", "head_jnt", "jaw_jnt"};
static const char *const sided[HER_SIDE] = {"collar_jnt",  "shoulder_jnt", "elbow_jnt", "wrist_jnt",  "thumb_1_jnt", "thumb_2_jnt",
                                            "index_1_jnt", "index_2_jnt",  "index_3_jnt", "ring_1_jnt", "ring_2_jnt",  "ring_3_jnt",
                                            NULL,          "knee_jnt",     "ankle_jnt", "ball_jnt"};
static int is_hip(int joint) { return joint == HER_LEFT + HER_HIP || joint == HER_RIGHT + HER_HIP; }

static struct {
    int known;
    Quat turn[HER_JOINTS];
    Vec hip[2];
    DixieRest at;
} g_rest;

enum { KEEP_MODEL, KEEP_PARTS = KEEP_MODEL + DIXIE_MODELS, KEPT = KEEP_PARTS + DIXIE_MODELS };
enum { PARTS_RENDERERS = HER_JOINTS, PARTS = PARTS_RENDERERS + RENDERERS };
static uint64_t g_kept;
static struct {
    int used, frames, renderers;
    const KongBody *made;      // what was made for it
    const KongBody *wears;
    int shown;
    unsigned char layer[RENDERERS];
} g_model[DIXIE_MODELS];

static uint64_t kept(int i) { return LD64(g_kept + ARRAY_DATA + 8 * (uint64_t)i); }
static void keep(int i, uint64_t obj) { unity_store(g_kept + ARRAY_DATA + 8 * (uint64_t)i, obj); }
static uint64_t part(int m, int i) { return LD64(kept(KEEP_PARTS + m) + ARRAY_DATA + 8 * (uint64_t)i); }

static Quat get_turn(Cpu *c, uint64_t fn, uint64_t t) {
    float v[4];
    unity_get(c, fn, t, v);
    return (Quat){v[0], v[1], v[2], v[3]};
}
static Vec get_at(Cpu *c, uint64_t fn, uint64_t t) {
    Quat q = get_turn(c, fn, t);
    return (Vec){q.x, q.y, q.z};
}

static uint64_t find_joint(Cpu *c, uint64_t body, int joint) {
    char path[64];
    if (joint < HER_LEFT) snprintf(path, sizeof path, "Dixie:%s", middle[joint]);
    else snprintf(path, sizeof path, "Dixie:%c_%s", joint < HER_RIGHT ? 'l' : 'r', sided[(joint - HER_LEFT) % HER_SIDE]);
    return unity_find(c, body, path);
}

const DixieRest *dixie_rest(void) { return &g_rest.at; }

static void learn(Cpu *c, uint64_t body) {   // every model of a new scene stands in the rest pose
    const DkcrOff *o = dkcr_off();
    for (int i = 0; i < HER_JOINTS; i++)
        if (!is_hip(i)) g_rest.turn[i] = get_turn(c, o->fn_local_rotation, find_joint(c, body, i));
    g_rest.at.spine = get_at(c, o->fn_local_pos, find_joint(c, body, HER_SPINE_1));
    g_rest.at.back = v_sub(get_at(c, o->fn_local_pos, find_joint(c, body, HER_HEAD)), get_at(c, o->fn_local_pos, find_joint(c, body, HER_SPINE_2)));
    for (int s = 0; s < 2; s++) {
        g_rest.at.knee[s] = get_at(c, o->fn_local_pos, find_joint(c, body, HER_SIDED(s, HER_KNEE)));
        g_rest.hip[s] = (Vec){g_rest.at.knee[s].x, g_rest.at.spine.y - 0.03f, 0};
    }
    g_rest.known = 1;
}

void dixie_meet(Cpu *c, uint64_t body) {
    if (!unity_alive(unity_find(c, body, "Dixie:l_knee_jnt"))) return;
    if (!g_kept) {
        uint64_t all = unity_array(c, unity_type_named(c, body, "Object"), KEPT);
        if (!all) return;
        unity_keep(c, g_kept = all);
    }
    if (!g_rest.known) learn(c, body);
    for (int i = 0; i < DIXIE_MODELS; i++) {
        if (g_model[i].used) continue;
        memset(&g_model[i], 0, sizeof g_model[i]);
        g_model[i].used = 1;
        keep(KEEP_MODEL + i, body);
        return;
    }
    rt_log("second kong: more than %d models of Dixie", DIXIE_MODELS);
}

static void drop(int m) {
    g_model[m].used = 0;
    keep(KEEP_MODEL + m, 0);
    keep(KEEP_PARTS + m, 0);
}

static int find_parts(Cpu *c, int m) {
    uint64_t hers = kept(KEEP_MODEL + m), renderer_type = unity_type_by_name(c, "UnityEngine.Renderer");
    uint64_t parts = renderer_type ? unity_array(c, unity_type_named(c, hers, "Object"), PARTS) : 0;
    if (!parts) return 0;
    keep(KEEP_PARTS + m, parts);
    int n = 0;
    for (int i = 0, k = unity_children(c, hers); i < k && n < RENDERERS; i++) {
        uint64_t t = unity_child(c, hers, i), renderer = unity_component(c, t, renderer_type);
        if (!unity_alive(renderer)) continue;
        g_model[m].layer[n] = (unsigned char)unity_layer(c, t);
        unity_store(parts + ARRAY_DATA + 8 * (uint64_t)(PARTS_RENDERERS + n++), renderer);
    }
    g_model[m].renderers = n;
    for (int i = 0; i < HER_JOINTS; i++)
        if (!is_hip(i)) unity_store(parts + ARRAY_DATA + 8 * (uint64_t)i, find_joint(c, hers, i));
    return n > 0;
}

// Hers out of sight, or back. Whether the game wants her seen: in a barrel it does not.
static int hide(Cpu *c, int m, int hidden) {
    int visible = 0;
    for (int i = 0; i < g_model[m].renderers; i++) {
        uint64_t renderer = part(m, PARTS_RENDERERS + i);
        if (!unity_alive(renderer)) continue;
        visible |= (int)(unity_call(c, dkcr_off()->fn_renderer_enabled, 0, renderer, 0, 0) & 1);
        int layer = unity_layer(c, renderer);
        if (hidden && layer != LAYER_UNSEEN) g_model[m].layer[i] = (unsigned char)layer, unity_set_layer(c, renderer, LAYER_UNSEEN);
        if (!hidden && layer == LAYER_UNSEEN) unity_set_layer(c, renderer, g_model[m].layer[i]);
    }
    return visible;
}

static void read_pose(Cpu *c, int m, DixiePose *p) {
    const DkcrOff *o = dkcr_off();
    uint64_t hers = kept(KEEP_MODEL + m);
    p->space = get_turn(c, o->fn_rotation, hers);
    p->at = get_at(c, o->fn_position, hers);
    Vec spine = get_at(c, o->fn_local_pos, part(m, HER_SPINE_1));
    p->moved = v_sub(spine, g_rest.at.spine);
    for (int i = 0; i < HER_JOINTS; i++)
        if (!is_hip(i)) p->turn[i] = q_mul(get_turn(c, o->fn_local_rotation, part(m, i)), q_inv(g_rest.turn[i]));
    for (int s = 0; s < 2; s++) {
        Quat body = p->turn[HER_SPINE_1];
        Vec hip = v_add(spine, q_turn(body, v_sub(g_rest.hip[s], g_rest.at.spine)));
        Vec thigh = q_turn(body, v_sub(g_rest.at.knee[s], g_rest.hip[s])), knee = get_at(c, o->fn_local_pos, part(m, HER_SIDED(s, HER_KNEE)));
        p->turn[HER_SIDED(s, HER_HIP)] = q_mul(q_arc(thigh, v_sub(knee, hip)), body);
    }
}

static void model_frame(Cpu *c, int m, const KongBody *body) {
    uint64_t hers = kept(KEEP_MODEL + m);
    if (!unity_alive(hers)) return drop(m);
    if (g_model[m].frames < SETTLE_FRAMES) {
        g_model[m].frames++;
        return;
    }
    if (!body && !g_model[m].wears) return;
    if (!kept(KEEP_PARTS + m) && !find_parts(c, m)) return drop(m);
    if (!(unity_call(c, dkcr_off()->fn_active_in_hierarchy, 0, unity_object(c, hers), 0, 0) & 1)) return;
    const KongBody *was = g_model[m].wears;
    if (was != body) {
        if (was && g_model[m].shown) was->show(c, m, 0);
        g_model[m].shown = 0;
        if (body && g_model[m].made != body) {
            if (!body->dress(c, m, hers, g_model[m].layer[0])) body = NULL;
            else g_model[m].made = body;
        }
        g_model[m].wears = body;
    }
    int visible = hide(c, m, body != NULL);
    if (!body) return;
    if (visible != g_model[m].shown) body->show(c, m, g_model[m].shown = visible);
    if (!visible) return;
    DixiePose pose;
    read_pose(c, m, &pose);
    body->pose(c, m, &pose);
}

void dixie_frame(Cpu *c, const KongBody *body) {
    if (!g_kept) return;
    for (int m = 0; m < DIXIE_MODELS; m++)
        if (g_model[m].used) model_frame(c, m, body);
}
