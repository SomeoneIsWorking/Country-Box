// Country-Box: Funky Kong as Tropical Freeze stores him: mesh, joints and pictures of his playable character, read from the
// player's own copy into plain arrays. Coordinates and winding are Unity's (left-handed, y up). No game is started for it.
#pragma once
#include <stddef.h>
#include <stdint.h>

typedef struct {
    float at[3], normal[3], uv[2];
    uint8_t joint[4];
    float weight[4];
} FunkyVertex;

typedef enum { FUNKY_BODY, FUNKY_BOARD, FUNKY_SURFACES } FunkySurface;

typedef struct {
    char name[32];
    int parent;                   // -1 for a root
    float turn[4], at[3];         // the rest pose in the model's space: rotation x y z w, position
} FunkyJoint;

typedef struct {
    int joints;
    FunkyJoint *joint;
    struct {
        int vertices, indices;
        FunkyVertex *vertex;
        uint16_t *index;          // triangles
        int width, height;
        uint8_t *rgba;            // the colour picture, first row at v = 0
    } surface[FUNKY_SURFACES];
} FunkyData;

// romfs: Tropical Freeze's folder as in rom_files.h. NULL, and why says what is missing, when it cannot be read.
FunkyData *funky_data_load(const char *romfs, char *why, size_t cap);
void funky_data_free(FunkyData *d);
int funky_data_joint(const FunkyData *d, const char *name);   // -1 when absent
// A picture of his head, size by size, first row at the top, clear around him.
void funky_data_face(const FunkyData *d, int size, uint8_t *rgba);
