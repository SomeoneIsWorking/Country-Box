// The files of the player's RomFS by their path in it, from rt_config()->romfs: an extracted folder, or a folder whose
// packages.txt names the player's packages (XCI or NSP) and key file, which are then read where they are.
//
// packages.txt, written by the launcher (launcher/src/packages.cpp), has one "game=", "update=" and "keys=" line each
// with an absolute path; "update=" is empty for a game without one. Opened at the first use; any thread may call.
#pragma once
#include <stddef.h>
#include <stdint.h>

#define ROM_IN_PACKAGE (-2)

// The bytes [at, at + size) of the descriptor fd, or of the image of package when fd is ROM_IN_PACKAGE.
typedef struct { int fd; uint64_t at, size; void *package; } RomFile;

// 1 when the folder or the packages can be read, else 0 and why (never NULL) says what is wrong.
int rom_files_ready(const char **why);
int rom_file_exists(const char *path);
int rom_file_open(const char *path, RomFile *f);
// Bytes read at off, fewer than n only at the file's end, -1 on an error.
int64_t rom_file_read(const RomFile *f, void *buf, uint64_t n, uint64_t off);
void rom_file_close(RomFile *f);
// The same for another game's RomFS folder. NULL, and why says what is wrong, when it cannot be read.
typedef struct RomFolder RomFolder;
RomFolder *rom_folder_open(const char *dir, char *why, size_t cap);
int rom_folder_open_file(const RomFolder *from, const char *path, RomFile *f);
void rom_folder_close(RomFolder *from);
// One read of the packages' image, as pread answers it.
int64_t rom_package_read(void *buf, uint32_t n, uint64_t off);
// each gets every entry of a folder ("" is the root), in no particular order. 0 when there is no such folder.
typedef void (*RomEntryFn)(void *ctx, const char *name, int is_folder, uint64_t size);
int rom_files_list(const char *folder, RomEntryFn each, void *ctx);
