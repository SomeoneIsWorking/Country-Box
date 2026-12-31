// Country-Box: assets of Tropical Freeze's packs (*.pak). A pack is a big-endian RFRM/PACK file: a table of contents with each
// asset's type, id, place and size, and for some a record that says how its data are compressed. After the format description
// of kinnay's Nintendo-File-Formats; the arithmetic coder and the 3-byte matches are read from the game's own code.
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "rom_files.h"

#define RETRO_ID 16   // bytes of an asset id

typedef struct RetroPack RetroPack;

// NULL when the file is missing or no pack.
RetroPack *retro_pack_open(const RomFolder *from, const char *path);
void retro_pack_close(RetroPack *p);
// The id of the asset with this name and type ("CHAR"); 0 when the pack has none.
int retro_pack_find(const RetroPack *p, const char *type, const char *name, uint8_t id[RETRO_ID]);
// The asset's file, to be freed; its size in *n and its compression record (owned by the pack) in *meta. NULL on failure.
uint8_t *retro_pack_read(const RetroPack *p, const uint8_t id[RETRO_ID], size_t *n, const uint8_t **meta, size_t *meta_size);
// One compressed buffer (its first byte names the method) into out, all of size bytes. 0 on failure.
int retro_unpack(const uint8_t *in, size_t n, uint8_t *out, size_t size);
// The chunk of a form's file: its bytes and size, NULL when absent.
const uint8_t *retro_chunk(const uint8_t *file, size_t n, const char *tag, size_t *size);

static inline uint32_t retro_u32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static inline uint16_t retro_u16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static inline uint64_t retro_u64(const uint8_t *p) { return (uint64_t)retro_u32(p) << 32 | retro_u32(p + 4); }
