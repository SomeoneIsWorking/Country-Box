// Country-Box: Dixie's models in Returns HD 1.1.0's levels, and another Kong's body in place of one. Hers stays and is moved by
// the game as ever, on a layer no camera draws; the other body turns its joints by what hers have turned from the rest pose.
// Game thread only.
#pragma once
#include <stdint.h>

#include "host.h"
#include "quat.h"

#define DIXIE_MODELS 16

// Her joints. HIP is not one of hers: it points at the knee.
enum {
    HER_SPINE_1, HER_SPINE_2, HER_SPINE_4, HER_HEAD, HER_JAW, HER_LEFT,
    HER_COLLAR = 0, HER_SHOULDER, HER_ELBOW, HER_WRIST, HER_THUMB_1, HER_THUMB_2, HER_INDEX_1, HER_INDEX_2, HER_INDEX_3,
    HER_RING_1, HER_RING_2, HER_RING_3, HER_HIP, HER_KNEE, HER_ANKLE, HER_BALL, HER_SIDE,
    HER_RIGHT = HER_LEFT + HER_SIDE, HER_JOINTS = HER_RIGHT + HER_SIDE
};
#define HER_SIDED(side, joint) ((side) * HER_SIDE + HER_LEFT + (joint))   // side: 0 left, 1 right

// All in her model's space, which faces +z.
typedef struct { Vec spine, back, knee[2]; } DixieRest;   // the lowest spine joint, from there to the head, the knees
typedef struct {
    Quat space;               // her model in the world
    Vec at;
    Vec moved;                // her spine from its rest place
    Quat turn[HER_JOINTS];    // from the rest pose
} DixiePose;

// Another Kong's body, one for each model m that wears it.
typedef struct {
    int (*dress)(Cpu *c, int m, uint64_t hers, int layer);   // 0: it cannot be made; layer: where hers was drawn
    void (*show)(Cpu *c, int m, int on);                     // a body starts hidden
    void (*pose)(Cpu *c, int m, const DixiePose *pose);      // each frame it is shown
} KongBody;

const DixieRest *dixie_rest(void);
void dixie_meet(Cpu *c, uint64_t body);              // a model of a new scene; not hers is fine
void dixie_frame(Cpu *c, const KongBody *body);      // once a frame; NULL: she is herself
