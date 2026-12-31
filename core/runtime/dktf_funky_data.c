// See dktf_funky_data.h.
#include "dktf_funky_data.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "quat.h"
#include "retro_pack.h"
#include "tex.h"

#define PACK "PreLoadPak.pak"
enum { MAX_BUFFERS = 32, VERTEX_COMPONENT = 20, MESH_ENTRY = 21, COORDS = 40 };

typedef struct { const uint8_t *p; size_t n; int ok; } Reader;   // a big-endian stream; ok falls at its end

static const uint8_t *take(Reader *r, size_t n) {
    static const uint8_t none[16];
    if (n > r->n) return r->ok = 0, r->n = 0, none;
    r->p += n, r->n -= n;
    return r->p - n;
}
static uint32_t take32(Reader *r) { return retro_u32(take(r, 4)); }
static uint32_t take16(Reader *r) { return retro_u16(take(r, 2)); }
static float take_float(Reader *r) {
    uint32_t v = take32(r);
    float f;
    memcpy(&f, &v, 4);
    return f;
}

static float half_float(const uint8_t *p) {   // little-endian
    int v = p[0] | p[1] << 8, e = v >> 10 & 31, m = v & 1023;
    float f = e ? ldexpf((float)(1024 + m), e - 25) : ldexpf((float)m, -24);
    return v & 0x8000 ? -f : f;
}

// ---- the skeleton
// A list of names; returns their number and leaves *first at the first one.
static uint32_t take_names(Reader *r, Reader *first) {
    take(r, 4);
    uint32_t count = take32(r);
    *first = *r;
    for (uint32_t i = 0; i < count && r->ok; i++) take(r, take32(r));
    take(r, 4);
    return count;
}

static int read_joints(FunkyData *d, const uint8_t *file, size_t n, const uint8_t **skin, int *skins) {
    Reader r = {file + 36, n > 36 ? n - 36 : 0, 1}, name, other;
    uint32_t names = take_names(&r, &name);
    // the counts of names, joints, skinned joints, joint sets and flag bytes
    uint32_t same = take16(&r), count = take16(&r), skinned = take16(&r), sets = take16(&r), flags = take16(&r);
    if (same != names) return 0;
    if (*take(&r, 1)) {   // a map of names, not needed here
        uint32_t of = take16(&r), four = *take(&r, 1), two = *take(&r, 1);
        take(&r, of * 5 + four * 4 + two * 2 + 4);
    }
    if (*take(&r, 1)) {   // the animated switches and values besides the joints
        if (*take(&r, 1)) take_names(&r, &other), take(&r, 8);
        if (*take(&r, 1)) take_names(&r, &other), take(&r, take32(&r) * (size_t)12);
    }
    if (!count || count > names || count > 255) return 0;
    const uint8_t *parent = take(&r, count);
    *skin = take(&r, skinned), *skins = (int)skinned;
    take(&r, names + flags + 4 * (size_t)sets);
    if (!r.ok || !(d->joint = calloc(count, sizeof *d->joint))) return 0;
    d->joints = (int)count;
    for (int i = 0; i < d->joints; i++) {
        FunkyJoint *j = &d->joint[i];
        size_t len = take32(&name);
        const char *text = (const char *)take(&name, len);
        snprintf(j->name, sizeof j->name, "%.*s", (int)len, text);
        j->parent = parent[i] == 255 ? -1 : parent[i];
        if (j->parent >= i) return 0;
        Quat q;
        q.w = take_float(&r), q.x = take_float(&r), q.y = take_float(&r), q.z = take_float(&r);
        take(&r, 12);   // scale, 1 everywhere
        float at[3];
        for (int k = 0; k < 3; k++) at[k] = take_float(&r);
        q.x = -q.x, q.y = -q.y, at[2] = -at[2];   // to the left-handed space
        if (j->parent >= 0) {
            const FunkyJoint *up = &d->joint[j->parent];
            Quat p = {up->turn[0], up->turn[1], up->turn[2], up->turn[3]};
            Vec moved = q_turn(p, (Vec){at[0], at[1], at[2]});
            at[0] = up->at[0] + moved.x, at[1] = up->at[1] + moved.y, at[2] = up->at[2] + moved.z;
            q = q_mul(p, q);
        }
        memcpy(j->turn, &q, sizeof j->turn);
        memcpy(j->at, at, sizeof j->at);
    }
    return r.ok;
}

// ---- the mesh
typedef struct { uint8_t *data; size_t size; } Buffer;
typedef struct { uint8_t id[RETRO_ID]; } Material;   // its colour picture

static int read_materials(Reader r, Material *m, uint32_t most, uint32_t *count) {
    *count = take32(&r);
    if (*count > most) return 0;
    for (uint32_t i = 0; i < *count; i++) {
        take(&r, take32(&r));   // its name
        take(&r, RETRO_ID + 8);   // the material's id, type and flags
        uint32_t data = take32(&r);
        if (data > 64) return 0;
        take(&r, 8 * (size_t)data);   // what each datum is
        for (uint32_t k = 0; k < data; k++) {
            const uint8_t *tag = take(&r, 8);
            if (!memcmp(tag + 4, "TXTR", 4)) {
                const uint8_t *id = take(&r, RETRO_ID + 20);
                if (!memcmp(tag, "DIFT", 4)) memcpy(m[i].id, id, RETRO_ID);
            } else if (!memcmp(tag + 4, "COLR", 4)) {
                take(&r, 16);
            } else if (!memcmp(tag + 4, "SCLR", 4)) {
                take(&r, 4);
            } else {
                return 0;
            }
        }
    }
    return r.ok;
}

// The model's compressed buffers: the vertex ones, then the index ones.
static int read_buffers(const uint8_t *file, size_t n, Reader meta, Buffer *b, uint32_t *vertex, uint32_t *all) {
    uint32_t at[MAX_BUFFERS];
    take(&meta, 8);
    uint32_t parts = take32(&meta);
    if (parts > MAX_BUFFERS) return 0;
    for (uint32_t i = 0; i < parts; i++) take32(&meta), at[i] = take32(&meta);
    *all = 0;
    for (int kind = 0; kind < 2; kind++) {
        uint32_t count = take32(&meta);
        if (!kind) *vertex = count;
        for (uint32_t i = 0; i < count; i++) {
            uint32_t part = take32(&meta), off = take32(&meta), packed = take32(&meta), size = take32(&meta);
            if (!meta.ok || part >= parts || *all == MAX_BUFFERS || (uint64_t)at[part] + off + packed > n || size > 1u << 26) return 0;
            const uint8_t *in = file + at[part] + off;
            Buffer *to = &b[(*all)++];
            to->size = size;
            if (!(to->data = malloc(size + 1))) return 0;
            if (packed == size) memcpy(to->data, in, size);
            else if (!retro_unpack(in, packed, to->data, size)) return 0;
        }
    }
    return meta.ok;
}

typedef struct { uint32_t count, stride, at, normal, uv, joints, weights; } Layout;   // offsets of the vertex buffers' parts

static int read_layouts(Reader r, Layout *l, uint32_t most) {
    uint32_t count = take32(&r);
    if (count > most) return 0;
    for (uint32_t i = 0; i < count; i++) {
        l[i].count = take32(&r);
        int seen = 0;
        for (uint32_t k = take32(&r); k && r.ok; k--) {
            Reader c = {take(&r, VERTEX_COMPONENT), VERTEX_COMPONENT, 1};
            take32(&c);
            uint32_t off = take32(&c), stride = take32(&c), format = take32(&c), what = take32(&c);
            l[i].stride = stride;
            if (what == 0 && format == 37) l[i].at = off, seen |= 1;
            if (what == 1 && format == 34) l[i].normal = off, seen |= 2;
            if (what == 4 && format == 20) l[i].uv = off, seen |= 4;
            if (what == 9 && format == 22) l[i].joints = off, seen |= 8;
            if (what == 10 && format == 34) l[i].weights = off, seen |= 16;
        }
        if (seen != 31 || l[i].stride < 40) return 0;
    }
    return r.ok;
}

static void read_vertex(FunkyVertex *v, const uint8_t *p, const Layout *l, const uint8_t *skin, int skins) {
    memcpy(v->at, p + l->at, 12);
    v->at[2] = -v->at[2];
    for (int k = 0; k < 3; k++) v->normal[k] = half_float(p + l->normal + 2 * k);
    v->normal[2] = -v->normal[2];
    for (int k = 0; k < 2; k++) v->uv[k] = half_float(p + l->uv + 2 * k);
    for (int k = 0; k < 4; k++) {
        int j = p[l->joints + k];
        v->joint[k] = j < skins ? skin[j] : 0;
        v->weight[k] = half_float(p + l->weights + 2 * k);
    }
}

// Where a vertex of a buffer went, plus one.
typedef struct { uint16_t *to[MAX_BUFFERS]; } Taken;

static int add_mesh(FunkyData *d, int surface, uint16_t **taken, const Buffer *vb, const Layout *l, const uint8_t *index, uint32_t count,
                    const uint8_t *skin, int skins) {
    if ((uint64_t)l->count * l->stride > vb->size || count % 3) return 0;
    if (!*taken && !(*taken = calloc(l->count + 1, sizeof **taken))) return 0;
    int have = d->surface[surface].vertices, from = d->surface[surface].indices;
    FunkyVertex *v = realloc(d->surface[surface].vertex, ((size_t)have + l->count) * sizeof *v);
    if (!v) return 0;
    d->surface[surface].vertex = v;
    uint16_t *t = realloc(d->surface[surface].index, ((size_t)from + count) * sizeof *t);
    if (!t) return 0;
    d->surface[surface].index = t;
    for (uint32_t i = 0; i < count; i++) {
        uint32_t at = i % 3 ? i - i % 3 + 3 - i % 3 : i;   // the mirrored space turns the triangles round
        unsigned of = index[2 * at] | (unsigned)index[2 * at + 1] << 8;
        if (of >= l->count) return 0;
        if (!(*taken)[of]) {
            if (have == 65535) return 0;
            read_vertex(&v[have], vb->data + (size_t)of * l->stride, l, skin, skins);
            (*taken)[of] = (uint16_t)++have;
        }
        t[(uint32_t)from + i] = (uint16_t)((*taken)[of] - 1);
    }
    d->surface[surface].vertices = have;
    d->surface[surface].indices = from + (int)count;
    return 1;
}

// picture: each surface's material.
static int build_meshes(FunkyData *d, const uint8_t *file, size_t n, uint32_t materials, const Buffer *b, uint32_t vertex, uint32_t all,
                        const uint8_t *skin, int skins, uint32_t picture[FUNKY_SURFACES]) {
    static const uint8_t shown[FUNKY_SURFACES] = {[FUNKY_BODY] = 0, [FUNKY_BOARD] = 4};   // the game shows the model's parts by group
    Layout layout[MAX_BUFFERS] = {0};
    size_t size, mesh_size;
    const uint8_t *c = retro_chunk(file, n, "VBUF", &size), *mesh = retro_chunk(file, n, "MESH", &mesh_size);
    if (!c || !mesh || vertex >= all || !read_layouts((Reader){c, size, 1}, layout, vertex)) return 0;
    int ok = 1;
    for (int s = 0; s < FUNKY_SURFACES && ok; s++) {
        Taken taken = {{0}};
        Reader r = {mesh, mesh_size, 1};
        for (uint32_t k = take32(&r); k && ok; k--) {
            const uint8_t *e = take(&r, MESH_ENTRY);
            uint32_t of = retro_u16(e + 4), vb = e[6], ib = e[7], first = retro_u32(e + 8), count = retro_u32(e + 12);
            ok = r.ok && retro_u32(e) == 3 && of < materials && vb < vertex && vertex + ib < all;
            if (!ok || e[19] != shown[s]) continue;
            const Buffer *indices = &b[vertex + ib];
            picture[s] = of;
            ok = ((uint64_t)first + count) * 2 <= indices->size &&
                 add_mesh(d, s, &taken.to[vb], &b[vb], &layout[vb], indices->data + 2 * (size_t)first, count, skin, skins);
        }
        for (uint32_t i = 0; i < vertex; i++) free(taken.to[i]);
        ok = ok && d->surface[s].indices;
    }
    return ok;
}

// ---- the pictures
static int read_picture(FunkyData *d, int surface, const RetroPack *p, const uint8_t *id) {
    enum { ASTC_8X5 = 58, BLOCK = 16 };
    size_t n, meta_size, head_size;
    const uint8_t *meta;
    uint8_t *file = retro_pack_read(p, id, &n, &meta, &meta_size), *blocks = NULL, *rows = NULL;
    const uint8_t *head = file ? retro_chunk(file, n, "HEAD", &head_size) : NULL;
    int ok = 0;
    if (!head || head_size < 32 || !meta || meta_size < 40) goto done;
    uint32_t format = retro_u32(head + 4), width = retro_u32(head + 8), height = retro_u32(head + 12);
    uint32_t start = retro_u32(meta + 16), size = retro_u32(meta + 28), packed = retro_u32(meta + 32), off = retro_u32(meta + 36);
    if (format != ASTC_8X5 || !width || !height || width > 4096 || height > 4096 || size > 1u << 26 || (uint64_t)start + off + packed > n) goto done;
    uint32_t across = (width + 7) / 8 * BLOCK, down = (height + 4) / 5;
    unsigned tall = 0;   // log2 of a block's height in GOBs of 8 rows
    while (tall < 4 && (8u << tall) < down) tall++;
    uint32_t blocks_across = (across + 63) / 64, blocks_down = (down + (8u << tall) - 1) >> (3 + tall);
    if ((uint64_t)blocks_across * blocks_down * (512u << tall) > size) goto done;
    d->surface[surface].width = (int)width, d->surface[surface].height = (int)height;
    d->surface[surface].rgba = malloc((size_t)width * height * 4);
    blocks = malloc(size), rows = malloc((size_t)across * down);
    if (!d->surface[surface].rgba || !blocks || !rows || !retro_unpack(file + start + off, packed, blocks, size)) goto done;
    tex_bl_copy(blocks, rows, across, across, down, 1, tall, 0, 1);
    astc_decode_ldr(rows, width, height, 8, 5, false, d->surface[surface].rgba);
    ok = 1;
done:
    free(rows);
    free(blocks);
    free(file);
    return ok;
}

// ---- the character
static int read_character(FunkyData *d, const RetroPack *p, uint8_t *file[3]) {
    uint8_t id[RETRO_ID];
    size_t n[3], meta_size, size;
    const uint8_t *meta, *skin;
    int skins, ok = 0;
    if (!retro_pack_find(p, "CHAR", "funky_kong_Funky", id) || !(file[0] = retro_pack_read(p, id, &n[0], NULL, NULL))) return 0;
    Reader r = {file[0] + 32, n[0] > 32 ? n[0] - 32 : 0, 1};
    take(&r, 4 + 16 + 3);   // the asset's header and what the character has
    take(&r, take32(&r));   // its name
    const uint8_t *skeleton = take(&r, RETRO_ID);
    if (!take32(&r)) return 0;
    take(&r, take32(&r));   // the first model set's name
    const uint8_t *model = take(&r, RETRO_ID);
    if (!r.ok || !(file[1] = retro_pack_read(p, skeleton, &n[1], NULL, NULL)) || !read_joints(d, file[1], n[1], &skin, &skins)) return 0;
    if (!(file[2] = retro_pack_read(p, model, &n[2], &meta, &meta_size)) || !meta) return 0;
    Buffer b[MAX_BUFFERS] = {{0}};
    Material material[16] = {{{0}}};
    uint32_t vertex = 0, all = 0, materials = 0, picture[FUNKY_SURFACES] = {0};
    const uint8_t *c = retro_chunk(file[2], n[2], "MTRL", &size);
    if (c && read_materials((Reader){c, size, 1}, material, 16, &materials) &&
        read_buffers(file[2], n[2], (Reader){meta, meta_size, 1}, b, &vertex, &all) &&
        build_meshes(d, file[2], n[2], materials, b, vertex, all, skin, skins, picture)) {
        ok = 1;
        for (int s = 0; s < FUNKY_SURFACES; s++) ok &= read_picture(d, s, p, material[picture[s]].id);
    }
    for (uint32_t i = 0; i < MAX_BUFFERS; i++) free(b[i].data);
    return ok;
}

FunkyData *funky_data_load(const char *romfs, char *why, size_t cap) {
    RomFolder *from = rom_folder_open(romfs, why, cap);
    if (!from) return NULL;
    RetroPack *p = retro_pack_open(from, PACK);
    FunkyData *d = calloc(1, sizeof *d);
    uint8_t *file[3] = {0};
    int ok = p && d && read_character(d, p, file);
    if (!ok) snprintf(why, cap, "Funky Kong could not be read from %s of %s.", PACK, romfs);
    for (int i = 0; i < 3; i++) free(file[i]);
    retro_pack_close(p);
    rom_folder_close(from);
    if (ok) return d;
    funky_data_free(d);
    return NULL;
}

void funky_data_free(FunkyData *d) {
    if (!d) return;
    for (int s = 0; s < FUNKY_SURFACES; s++) {
        free(d->surface[s].vertex);
        free(d->surface[s].index);
        free(d->surface[s].rgba);
    }
    free(d->joint);
    free(d);
}

int funky_data_joint(const FunkyData *d, const char *name) {
    for (int i = 0; i < d->joints; i++)
        if (!strcmp(d->joint[i].name, name)) return i;
    return -1;
}

// ---- the head, drawn small
static void sample(const FunkyData *d, float u, float v, float out[3]) {
    int w = d->surface[FUNKY_BODY].width, h = d->surface[FUNKY_BODY].height;
    int x = (int)((u - floorf(u)) * (float)w) % w, y = (int)((v - floorf(v)) * (float)h) % h;
    for (int k = 0; k < 3; k++) out[k] = d->surface[FUNKY_BODY].rgba[4 * (y * w + x) + k];
}

static void draw_triangle(const FunkyData *d, const FunkyVertex *v[3], const Vec at[3], int size, float *depth, float (*color)[3]) {
    float area = (at[1].x - at[0].x) * (at[2].y - at[0].y) - (at[2].x - at[0].x) * (at[1].y - at[0].y);
    if (fabsf(area) < 1e-9f) return;
    int x0 = (int)fmaxf(0, fminf(at[0].x, fminf(at[1].x, at[2].x))), x1 = (int)fminf((float)size - 1, fmaxf(at[0].x, fmaxf(at[1].x, at[2].x)));
    int y0 = (int)fmaxf(0, fminf(at[0].y, fminf(at[1].y, at[2].y))), y1 = (int)fminf((float)size - 1, fmaxf(at[0].y, fmaxf(at[1].y, at[2].y)));
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            float px = (float)x + 0.5f, py = (float)y + 0.5f, w[3];
            w[1] = ((px - at[0].x) * (at[2].y - at[0].y) - (at[2].x - at[0].x) * (py - at[0].y)) / area;
            w[2] = ((at[1].x - at[0].x) * (py - at[0].y) - (px - at[0].x) * (at[1].y - at[0].y)) / area;
            w[0] = 1 - w[1] - w[2];
            if (w[0] < 0 || w[1] < 0 || w[2] < 0) continue;
            float z = w[0] * at[0].z + w[1] * at[1].z + w[2] * at[2].z, uv[2] = {0, 0};
            if (z >= depth[y * size + x]) continue;
            depth[y * size + x] = z;
            Vec n = {0, 0, 0};
            for (int k = 0; k < 3; k++) {
                uv[0] += w[k] * v[k]->uv[0], uv[1] += w[k] * v[k]->uv[1];
                n = v_add(n, v_scale((Vec){v[k]->normal[0], v[k]->normal[1], v[k]->normal[2]}, w[k]));
            }
            float light = 0.72f + 0.38f * fmaxf(0, v_dot(n, (Vec){0.35f, 0.6f, -0.72f})), *to = color[y * size + x];
            sample(d, uv[0], uv[1], to);
            for (int k = 0; k < 3; k++) to[k] = fminf(255, to[k] * light);
        }
    }
}

// A dark line around the picture, as the game's own heads have.
static void outline(uint8_t *rgba, int size) {
    int wide = size / 50;
    uint8_t *was = malloc((size_t)size * (size_t)size);
    if (!was) return;
    for (int i = 0; i < size * size; i++) was[i] = rgba[4 * i + 3];
    for (int i = 0; i < size * size; i++) {
        int near = 0, x = i % size, y = i / size;
        for (int v = y - wide; v <= y + wide; v++) {
            for (int u = x - wide; u <= x + wide; u++) {
                if (u < 0 || v < 0 || u >= size || v >= size || (u - x) * (u - x) + (v - y) * (v - y) > wide * wide) continue;
                if (was[v * size + u] > near) near = was[v * size + u];
            }
        }
        static const uint8_t dark[3] = {24, 10, 6};
        for (int k = 0; k < 3; k++) rgba[4 * i + k] = (uint8_t)((rgba[4 * i + k] * was[i] + dark[k] * (255 - was[i])) / 255);
        rgba[4 * i + 3] = (uint8_t)near;
    }
    free(was);
}

void funky_data_face(const FunkyData *d, int size, uint8_t *rgba) {
    enum { FINE = 4 };
    const float turn = 0.42f, across = 1.16f;   // his head turned aside, and the room it needs
    int big = size * FINE, head = funky_data_joint(d, "head_skin");
    float *depth = malloc(sizeof *depth * (size_t)big * (size_t)big), (*color)[3] = calloc((size_t)big * (size_t)big, sizeof *color);
    uint8_t under[256] = {0};
    memset(rgba, 0, (size_t)size * (size_t)size * 4);
    if (!depth || !color || head < 0) goto done;
    for (int i = 0; i < big * big; i++) depth[i] = INFINITY;
    for (int i = head; i < d->joints; i++) under[i] = i == head || (d->joint[i].parent >= 0 && under[d->joint[i].parent]);
    const FunkyVertex *v = d->surface[FUNKY_BODY].vertex;
    const uint16_t *t = d->surface[FUNKY_BODY].index;
    for (int i = 0; i + 2 < d->surface[FUNKY_BODY].indices; i += 3) {
        const FunkyVertex *of[3] = {&v[t[i]], &v[t[i + 1]], &v[t[i + 2]]};
        Vec at[3];
        int inside = 1;
        for (int k = 0; k < 3; k++) {
            float share = 0;
            for (int j = 0; j < 4; j++) share += under[of[k]->joint[j]] ? of[k]->weight[j] : 0;
            inside &= share > 0.5f;
            float x = of[k]->at[0], y = of[k]->at[1] - 1.88f, z = of[k]->at[2] + 0.4f;
            at[k] = (Vec){cosf(turn) * x + sinf(turn) * z, y, cosf(turn) * z - sinf(turn) * x};
            at[k].x = (0.58f - at[k].x / across) * (float)big, at[k].y = (0.5f - at[k].y / across) * (float)big;
        }
        if (inside) draw_triangle(d, of, at, big, depth, color);
    }
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            float sum[3] = {0}, n = 0;
            for (int i = 0; i < FINE * FINE; i++) {
                int from = (y * FINE + i / FINE) * big + x * FINE + i % FINE;
                if (depth[from] == INFINITY) continue;
                for (int k = 0; k < 3; k++) sum[k] += color[from][k];
                n++;
            }
            uint8_t *to = &rgba[4 * (y * size + x)];
            for (int k = 0; k < 3 && n > 0; k++) to[k] = (uint8_t)(sum[k] / n);
            to[3] = (uint8_t)(n * 255 / (FINE * FINE));
        }
    }
    outline(rgba, size);
done:
    free(depth);
    free(color);
}
