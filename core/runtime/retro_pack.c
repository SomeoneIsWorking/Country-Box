// See retro_pack.h.
#include "retro_pack.h"

#include <stdlib.h>
#include <string.h>
#include <zlib.h>

enum { FORM_HEAD = 32, CHUNK_HEAD = 24, DIR_ENTRY = 36, META_ENTRY = 20 };

struct RetroPack {
    RomFile file;
    uint8_t *toc;
    size_t toc_size;
    const uint8_t *dir, *meta, *names;   // the chunks' data in toc
    size_t dir_size, meta_size, names_size;
};

// ---- compression
typedef struct { const uint8_t *in; size_t n, at; } Bytes;
static int next_byte(Bytes *b) { return b->at < b->n ? b->in[b->at++] : (b->at++, 0); }

// Adaptive arithmetic coding (Witten, Neal and Cleary) of 256 symbols and an end mark.
enum { SYMBOLS = 257, TOP = 0xffff, HALF = 0x8000, QUARTER = 0x4000, MAX_TOTAL = 0x3fff };
typedef struct {
    Bytes in;
    int32_t code, low, high;
    int bits, byte;
    int32_t freq[SYMBOLS + 1], sum[SYMBOLS + 1];   // sum[i]: of every frequency after i
    uint8_t symbol[SYMBOLS + 1];                   // of an index
} Coder;

static int next_bit(Coder *a) {
    if (!a->bits) a->byte = next_byte(&a->in), a->bits = 8;
    int bit = a->byte & 1;
    a->byte >>= 1, a->bits--;
    return bit;
}

static void coder_start(Coder *a, const uint8_t *in, size_t n) {
    memset(a, 0, sizeof *a);
    a->in = (Bytes){in, n, 0};
    a->high = TOP;
    for (int i = 0; i <= SYMBOLS; i++) {
        a->freq[i] = i > 0;
        a->sum[i] = SYMBOLS - i;
        a->symbol[i] = (uint8_t)(i - 1);
    }
    for (int i = 0; i < 16; i++) a->code = a->code << 1 | next_bit(a);
}

static void learn(Coder *a, int i) {
    if (a->sum[0] >= MAX_TOTAL) {
        int32_t sum = 0;
        for (int k = SYMBOLS; k >= 0; k--) {
            a->freq[k] = (a->freq[k] + 1) / 2;
            a->sum[k] = sum;
            sum += a->freq[k];
        }
    }
    int to = i;
    while (to && a->freq[to] == a->freq[to - 1]) to--;
    if (to < i) {
        uint8_t s = a->symbol[to];
        a->symbol[to] = a->symbol[i], a->symbol[i] = s;
    }
    a->freq[to]++;
    while (to > 0) a->sum[--to]++;
}

static int coded_byte(Coder *a) {
    int32_t range = a->high - a->low + 1, at = ((a->code - a->low + 1) * a->sum[0] - 1) / range;
    int lo = 1, hi = SYMBOLS;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (a->sum[mid] > at) lo = mid + 1;
        else hi = mid;
    }
    a->high = a->low + a->sum[lo - 1] * range / a->sum[0] - 1;
    a->low += a->sum[lo] * range / a->sum[0];
    for (;;) {
        int32_t off;
        if (a->high < HALF) off = 0;
        else if (a->low >= HALF) off = HALF;
        else if (a->low >= QUARTER && a->high < HALF + QUARTER) off = QUARTER;
        else break;
        a->low = (a->low - off) * 2;
        a->high = (a->high - off) * 2 + 1;
        a->code = (a->code - off) * 2 | next_bit(a);
    }
    int s = lo == SYMBOLS ? 0 : a->symbol[lo];
    if (lo != SYMBOLS) learn(a, lo);
    return s;
}

typedef struct { Bytes plain; Coder *coder; } Source;
static int get(Source *s) { return s->coder ? coded_byte(s->coder) : next_byte(&s->plain); }

// word: 1, 2 or 4 bytes. A match is 2 bytes, or 3 with a longer length and distance.
static int lzss(Source *s, unsigned word, int three, uint8_t *out, size_t size) {
    unsigned more = word == 1 ? 3 : word == 2 ? 2 : 1;
    size_t at = 0;
    while (at < size) {
        for (int flags = get(s), k = 0; k < 8 && at < size; k++, flags <<= 1) {
            size_t length = word, back = 0;
            if (flags & 0x80) {
                int first = get(s);
                if (three) {
                    length = ((size_t)first + more) * word;
                    first = get(s);
                    back = (size_t)(first << 8 | get(s)) * word;
                } else {
                    length = ((size_t)(first >> 4) + more) * word;
                    back = (size_t)((first & 15) << 8 | get(s)) * word;
                }
                if (!back || back > at) return 0;
            }
            for (size_t i = 0; i < length; i++) {
                uint8_t b = back ? out[at - back] : (uint8_t)get(s);
                if (at < size) out[at++] = b;
            }
        }
        if (!s->coder && s->plain.at > s->plain.n) return 0;
    }
    return 1;
}

int retro_unpack(const uint8_t *in, size_t n, uint8_t *out, size_t size) {
    if (n < 4) return 0;
    int method = in[0];
    in += 4, n -= 4;
    if (!method) return n >= size && memcpy(out, in, size);
    if (method == 13) {
        uLongf got = (uLongf)size;
        return uncompress(out, &got, in, (uLong)n) == Z_OK && got == size;
    }
    if (method > 13) return 0;
    method--;
    Source s = {{in, n, 0}, NULL};
    if (method / 3 & 1) {
        if (!(s.coder = malloc(sizeof *s.coder))) return 0;
        coder_start(s.coder, in, n);
    }
    int ok = lzss(&s, 1u << method % 3, method >= 6, out, size);
    free(s.coder);
    return ok;
}

// ---- packs
static const uint8_t *chunk_in(const uint8_t *p, size_t n, const char *tag, size_t *size) {
    for (size_t at = 0; at + CHUNK_HEAD <= n;) {
        uint64_t len = retro_u64(p + at + 4);
        if (len > n - at - CHUNK_HEAD) return NULL;
        if (!memcmp(p + at, tag, 4)) return *size = (size_t)len, p + at + CHUNK_HEAD;
        at += CHUNK_HEAD + (size_t)len;
    }
    return NULL;
}

const uint8_t *retro_chunk(const uint8_t *file, size_t n, const char *tag, size_t *size) {
    return n > FORM_HEAD ? chunk_in(file + FORM_HEAD, n - FORM_HEAD, tag, size) : NULL;
}

RetroPack *retro_pack_open(const RomFolder *from, const char *path) {
    uint8_t head[2 * FORM_HEAD];
    RetroPack *p = calloc(1, sizeof *p);
    if (!p) return NULL;
    if (!rom_folder_open_file(from, path, &p->file)) return free(p), NULL;
    if (rom_file_read(&p->file, head, sizeof head, 0) == sizeof head && !memcmp(head, "RFRM", 4) && !memcmp(head + 20, "PACK", 4) &&
        !memcmp(head + FORM_HEAD + 20, "TOCC", 4) && retro_u64(head + FORM_HEAD + 4) < 1u << 24) {
        p->toc_size = (size_t)retro_u64(head + FORM_HEAD + 4);
        p->toc = malloc(p->toc_size);
        if (p->toc && rom_file_read(&p->file, p->toc, p->toc_size, sizeof head) == (int64_t)p->toc_size) {
            p->dir = chunk_in(p->toc, p->toc_size, "ADIR", &p->dir_size);
            p->meta = chunk_in(p->toc, p->toc_size, "META", &p->meta_size);
            p->names = chunk_in(p->toc, p->toc_size, "STRG", &p->names_size);
        }
    }
    if (p->dir && p->dir_size >= 4) return p;
    retro_pack_close(p);
    return NULL;
}

void retro_pack_close(RetroPack *p) {
    if (!p) return;
    rom_file_close(&p->file);
    free(p->toc);
    free(p);
}

int retro_pack_find(const RetroPack *p, const char *type, const char *name, uint8_t id[RETRO_ID]) {
    size_t want = strlen(name);
    for (size_t at = 4; at + 24 <= p->names_size;) {
        const uint8_t *e = p->names + at;
        size_t len = retro_u32(e + 20);
        if (len > p->names_size - at - 24) return 0;
        if (len == want && !memcmp(e, type, 4) && !memcmp(e + 24, name, len)) return memcpy(id, e + 4, RETRO_ID), 1;
        at += 24 + len;
    }
    return 0;
}

// The index of the entry with this id in a table of entries sorted or not, -1 when absent.
static int64_t entry_of(const uint8_t *table, size_t size, size_t entry, size_t id_at, const uint8_t *id) {
    if (!table || size < 4) return -1;
    size_t count = retro_u32(table);
    if (count > (size - 4) / entry) return -1;
    for (size_t i = 0; i < count; i++)
        if (!memcmp(table + 4 + i * entry + id_at, id, RETRO_ID)) return (int64_t)i;
    return -1;
}

uint8_t *retro_pack_read(const RetroPack *p, const uint8_t id[RETRO_ID], size_t *n, const uint8_t **meta, size_t *meta_size) {
    int64_t i = entry_of(p->dir, p->dir_size, DIR_ENTRY, 4, id);
    if (i < 0) return NULL;
    const uint8_t *e = p->dir + 4 + (size_t)i * DIR_ENTRY;
    uint64_t at = retro_u64(e + 20), size = retro_u64(e + 28);
    if (size > 1u << 28) return NULL;
    if (meta) {
        *meta = NULL, *meta_size = 0;
        int64_t m = entry_of(p->meta, p->meta_size, META_ENTRY, 0, id);
        size_t off = m < 0 ? 0 : retro_u32(p->meta + 4 + (size_t)m * META_ENTRY + 16);
        if (off && off + 4 <= p->meta_size && retro_u32(p->meta + off) <= p->meta_size - off - 4)
            *meta = p->meta + off + 4, *meta_size = retro_u32(p->meta + off);
    }
    uint8_t *b = malloc((size_t)size + 1);
    if (!b || rom_file_read(&p->file, b, size, at) != (int64_t)size) return free(b), NULL;
    *n = (size_t)size;
    return b;
}
