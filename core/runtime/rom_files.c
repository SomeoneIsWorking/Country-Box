// See rom_files.h.
#define _GNU_SOURCE
#include "rom_files.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "host.h"
#include "platform/platform.h"
#include "third_party/switch-package-reader/src/switch_package.h"

#ifndef O_BINARY
#define O_BINARY 0
#endif

struct RomFolder {
    const char *dir;
    SwitchPackage *package;   // NULL: an extracted folder
    char problem[512];
};

static PlatOnce once = PLAT_ONCE_INIT;
static RomFolder own;   // the game's own

// The value of the line "name=value" of text into out; 0 when there is no such line.
static int line_value(const char *text, const char *name, char *out, size_t cap) {
    size_t n = strlen(name);
    for (const char *line = text; line; line = strchr(line, '\n') ? strchr(line, '\n') + 1 : NULL) {
        if (strncmp(line, name, n) || line[n] != '=') continue;
        size_t len = strcspn(line + n + 1, "\r\n");
        if (len >= cap) return 0;
        memcpy(out, line + n + 1, len);
        out[len] = 0;
        return 1;
    }
    return 0;
}

static void open_packages(RomFolder *r, const char *text) {
    char game[2048], update[2048], keys[2048];
    if (!line_value(text, "game", game, sizeof game) || !line_value(text, "update", update, sizeof update) ||
        !line_value(text, "keys", keys, sizeof keys)) {
        snprintf(r->problem, sizeof r->problem, "packages.txt does not name the game, its update and the key file.");
        return;
    }
    SwitchPackagePaths paths = {.game = game, .update = update, .keys = keys};
    r->package = switch_package_open(&paths, r->problem, sizeof r->problem);
    if (r->package) rt_log("RomFS: read in place from %s%s%s", game, *update ? " and " : "", update);
}

static void open_folder(RomFolder *r, const char *dir) {
    char list[2100];
    struct stat st;
    r->dir = dir;
    if (!dir || stat(dir, &st) || !S_ISDIR(st.st_mode)) {
        snprintf(r->problem, sizeof r->problem, "The RomFS folder %s is missing; pass --romfs or set MP4_ROMFS.", dir ? dir : "");
        return;
    }
    if (snprintf(list, sizeof list, "%s/packages.txt", dir) >= (int)sizeof list || !plat_file_exists(list)) return;
    uint64_t n = 0;
    char *raw = plat_file_read(list, &n), *text = raw ? malloc((size_t)n + 1) : NULL;
    if (text) {
        memcpy(text, raw, (size_t)n);
        text[n] = 0;
        open_packages(r, text);
    } else {
        snprintf(r->problem, sizeof r->problem, "%s cannot be read.", list);
    }
    free(text);
    free(raw);
}

static void init_once(void) { open_folder(&own, rt_config()->romfs); }

int rom_files_ready(const char **why) {
    plat_once(&once, init_once);
    if (why) *why = own.problem;
    return !*own.problem;
}

RomFolder *rom_folder_open(const char *dir, char *why, size_t cap) {
    size_t n = strlen(dir) + 1;
    RomFolder *r = calloc(1, sizeof *r + n);
    if (!r) return NULL;
    open_folder(r, memcpy(r + 1, dir, n));
    snprintf(why, cap, "%s", r->problem);
    if (!*r->problem) return r;
    rom_folder_close(r);
    return NULL;
}

void rom_folder_close(RomFolder *from) {
    if (from && from->package) switch_package_close(from->package);
    free(from);
}

static int host_path(const RomFolder *from, char *out, size_t cap, const char *path) {
    return snprintf(out, cap, "%s/%s", from->dir, path) < (int)cap;
}

int rom_file_open(const char *path, RomFile *f) { return rom_files_ready(NULL) && rom_folder_open_file(&own, path, f); }

int rom_folder_open_file(const RomFolder *from, const char *path, RomFile *f) {
    if (from->package) {
        SwitchPackageEntry e;
        if (!switch_package_find(from->package, path, &e) || e.is_folder) return 0;
        *f = (RomFile){ROM_IN_PACKAGE, e.offset, e.size, from->package};
        return 1;
    }
    char full[4200];
    struct stat st;
    int fd = host_path(from, full, sizeof full, path) ? open(full, O_RDONLY | O_CLOEXEC | O_BINARY) : -1;
    if (fd < 0) return 0;
    if (fstat(fd, &st) || !S_ISREG(st.st_mode)) {
        close(fd);
        return 0;
    }
    *f = (RomFile){fd, 0, (uint64_t)st.st_size, NULL};
    return 1;
}

void rom_file_close(RomFile *f) {
    if (f->fd >= 0) close(f->fd);
    f->fd = -1;
}

int rom_file_exists(const char *path) {
    RomFile f;
    if (!rom_file_open(path, &f)) return 0;
    rom_file_close(&f);
    return 1;
}

int64_t rom_package_read(void *buf, uint32_t n, uint64_t off) { return switch_package_read(own.package, buf, n, off); }

int64_t rom_file_read(const RomFile *f, void *buf, uint64_t n, uint64_t off) {
    if (off >= f->size) return 0;
    if (n > f->size - off) n = f->size - off;
    for (uint64_t done = 0; done < n;) {
        uint32_t want = n - done > (64u << 20) ? 64u << 20 : (uint32_t)(n - done);
        uint8_t *to = (uint8_t *)buf + done;
        int64_t got = f->fd == ROM_IN_PACKAGE ? switch_package_read(f->package, to, want, f->at + off + done)
                                              : pread(f->fd, to, want, (off_t)(f->at + off + done));
        if (got < 0 && f->fd >= 0 && errno == EINTR) continue;
        if (got <= 0) return -1;
        done += (uint64_t)got;
    }
    return (int64_t)n;
}

int rom_files_list(const char *folder, RomEntryFn each, void *ctx) {
    if (!rom_files_ready(NULL)) return 0;
    if (own.package) {
        SwitchPackageEntry at, e;
        SwitchPackageCursor c = {0};
        if (!switch_package_find(own.package, folder, &at) || !at.is_folder) return 0;
        while (switch_package_list(own.package, at.id, &c, &e)) {
            char name[1024];
            if (snprintf(name, sizeof name, "%.*s", (int)e.name_length, e.name) < (int)sizeof name)
                each(ctx, name, e.is_folder, e.size);
        }
        return 1;
    }
    char full[4200], file[8400];
    DIR *d = host_path(&own, full, sizeof full, folder) ? opendir(full) : NULL;
    if (!d) return 0;
    for (struct dirent *e; (e = readdir(d));) {
        struct stat st;
        if (e->d_name[0] == '.' || snprintf(file, sizeof file, "%s/%s", full, e->d_name) >= (int)sizeof file ||
            stat(file, &st) || !(S_ISDIR(st.st_mode) || S_ISREG(st.st_mode)))
            continue;
        each(ctx, e->d_name, S_ISDIR(st.st_mode), S_ISDIR(st.st_mode) ? 0 : (uint64_t)st.st_size);
    }
    closedir(d);
    return 1;
}
