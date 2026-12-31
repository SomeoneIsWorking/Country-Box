// Country-Box: vectors and unit quaternions in Unity's left-handed space.
#pragma once
#include <math.h>

typedef struct { float x, y, z, w; } Quat;
typedef struct { float x, y, z; } Vec;

#define NO_TURN ((Quat){0, 0, 0, 1})
#define HALF_TURN ((Quat){0, 1, 0, 0})   // about the up axis

static inline Quat q_mul(Quat a, Quat b) {
    return (Quat){a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                  a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
static inline Quat q_inv(Quat a) { return (Quat){-a.x, -a.y, -a.z, a.w}; }
static inline Quat q_unit(Quat q) {
    float n = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n < 1e-4f ? (Quat){1, 0, 0, 0} : (Quat){q.x / n, q.y / n, q.z / n, q.w / n};
}
// The part t of the turn q, the short way round.
static inline Quat q_part(Quat q, float t) {
    float s = q.w < 0 ? -t : t;
    return q_unit((Quat){q.x * s, q.y * s, q.z * s, 1 - t + q.w * s});
}
static inline Vec q_turn(Quat q, Vec v) {
    Quat r = q_mul(q_mul(q, (Quat){v.x, v.y, v.z, 0}), q_inv(q));
    return (Vec){r.x, r.y, r.z};
}
static inline Vec v_add(Vec a, Vec b) { return (Vec){a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline Vec v_sub(Vec a, Vec b) { return (Vec){a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline Vec v_scale(Vec a, float k) { return (Vec){a.x * k, a.y * k, a.z * k}; }
static inline float v_dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
// The shortest turn from a to b.
static inline Quat q_arc(Vec a, Vec b) {
    float l = sqrtf(v_dot(a, a) * v_dot(b, b));
    if (l < 1e-9f) return NO_TURN;
    return q_unit((Quat){(a.y * b.z - a.z * b.y) / l, (a.z * b.x - a.x * b.z) / l, (a.x * b.y - a.y * b.x) / l, 1 + v_dot(a, b) / l});
}
