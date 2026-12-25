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

static PlatOnce once = PLAT_ONCE_INIT;
static SwitchPackage *package;   // NULL: an extracted folder
static char problem[512];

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

static void open_packages(const char *text) {
    char game[2048], update[2048], keys[2048];
    if (!line_value(text, "game", game, sizeof game) || !line_value(text, "update", update, sizeof update) ||
        !line_value(text, "keys", keys, sizeof keys)) {
        snprintf(problem, sizeof problem, "packages.txt does not name the game, its update and the key file.");
        return;
    }
    SwitchPackagePaths paths = {.game = game, .update = update, .keys = keys};
    package = switch_package_open(&paths, problem, sizeof problem);
    if (package) rt_log("RomFS: read in place from %s%s%s", game, *update ? " and " : "", update);
}

static void init_once(void) {
    const char *dir = rt_config()->romfs;
    char list[2100];
    struct stat st;
    if (!dir || stat(dir, &st) || !S_ISDIR(st.st_mode)) {
        snprintf(problem, sizeof problem, "The RomFS folder %s is missing; pass --romfs or set MP4_ROMFS.", dir ? dir : "");
        return;
    }
    if (snprintf(list, sizeof list, "%s/packages.txt", dir) >= (int)sizeof list || !plat_file_exists(list)) return;
    uint64_t n = 0;
    char *raw = plat_file_read(list, &n), *text = raw ? malloc((size_t)n + 1) : NULL;
    if (text) {
        memcpy(text, raw, (size_t)n);
        text[n] = 0;
        open_packages(text);
    } else {
        snprintf(problem, sizeof problem, "%s cannot be read.", list);
    }
    free(text);
    free(raw);
}

int rom_files_ready(const char **why) {
    plat_once(&once, init_once);
    if (why) *why = problem;
    return !*problem;
}

static int host_path(char *out, size_t cap, const char *path) {
    return snprintf(out, cap, "%s/%s", rt_config()->romfs, path) < (int)cap;
}

int rom_file_open(const char *path, RomFile *f) {
    if (!rom_files_ready(NULL)) return 0;
    if (package) {
        SwitchPackageEntry e;
        if (!switch_package_find(package, path, &e) || e.is_folder) return 0;
        *f = (RomFile){ROM_IN_PACKAGE, e.offset, e.size};
        return 1;
    }
    char full[4200];
    struct stat st;
    int fd = host_path(full, sizeof full, path) ? open(full, O_RDONLY | O_CLOEXEC | O_BINARY) : -1;
    if (fd < 0) return 0;
    if (fstat(fd, &st) || !S_ISREG(st.st_mode)) {
        close(fd);
        return 0;
    }
    *f = (RomFile){fd, 0, (uint64_t)st.st_size};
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

int64_t rom_package_read(void *buf, uint32_t n, uint64_t off) { return switch_package_read(package, buf, n, off); }

int64_t rom_file_read(const RomFile *f, void *buf, uint64_t n, uint64_t off) {
    if (off >= f->size) return 0;
    if (n > f->size - off) n = f->size - off;
    for (uint64_t done = 0; done < n;) {
        uint32_t want = n - done > (64u << 20) ? 64u << 20 : (uint32_t)(n - done);
        uint8_t *to = (uint8_t *)buf + done;
        int64_t got = f->fd == ROM_IN_PACKAGE ? rom_package_read(to, want, f->at + off + done)
                                              : pread(f->fd, to, want, (off_t)(f->at + off + done));
        if (got < 0 && f->fd >= 0 && errno == EINTR) continue;
        if (got <= 0) return -1;
        done += (uint64_t)got;
    }
    return (int64_t)n;
}

int rom_files_list(const char *folder, RomEntryFn each, void *ctx) {
    if (!rom_files_ready(NULL)) return 0;
    if (package) {
        SwitchPackageEntry at, e;
        SwitchPackageCursor c = {0};
        if (!switch_package_find(package, folder, &at) || !at.is_folder) return 0;
        while (switch_package_list(package, at.id, &c, &e)) {
            char name[1024];
            if (snprintf(name, sizeof name, "%.*s", (int)e.name_length, e.name) < (int)sizeof name)
                each(ctx, name, e.is_folder, e.size);
        }
        return 1;
    }
    char full[4200], file[8400];
    DIR *d = host_path(full, sizeof full, folder) ? opendir(full) : NULL;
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
