#include "options_pages.h"

#include <stdio.h>
#include <string.h>

#include "input.h"
#include "settings.h"
#include "ui_text.h"

static const struct { const char *title, *keys[OPTIONS_ROWS]; } pages[OPTIONS_PAGES] = {
    {"DISPLAY", {"video.display_mode", "video.window_size", "video.vsync", "video.perf_overlay"}},
    {"GRAPHICS", {"video.render_resolution", "video.upscaler", "video.sharpness", "video.aspect"}},
    {"CONTROLS", {"controls.pad_layout", "controls.button_pictures", "controls.rumble_strength", "controls.rumble_triggers"}},
    {"DEVICES", {NULL}},
    {"MORE", {"video.anisotropy", "sound.volume", "controls.stick_deadzone", "gameplay.infinite_lives"}},
};

static int is_devices(int page) { return !pages[page].keys[0]; }

// ---- the devices page
// The devices that play for someone first, when there are more than rows.
static int devices(PlayerDevice out[OPTIONS_ROWS]) {
    PlayerDevice all[PLAYER_DEVICES_MAX];
    int n = input_devices(all), spare = OPTIONS_ROWS, k = 0;
    for (int i = 0; i < n; i++) spare -= all[i].player != PLAYER_NOBODY;
    for (int i = 0; i < n && k < OPTIONS_ROWS; i++)
        if (all[i].player != PLAYER_NOBODY || spare-- > 0) out[k++] = all[i];
    return k;
}

// "Xbox 360 Controller" is "Xbox 360" here, and a second one "Xbox 360 2".
static void device_name(const PlayerDevice *all, int i, size_t letters, char *out, size_t cap) {
    static const char *const endings[] = {" (", " Wireless Controller", " Controller", " Gamepad"};
    const char *name = all[i].name;
    int same = 1;
    if (!strncmp(name, "Nintendo ", 9)) name += 9;
    size_t n = strlen(name);
    for (size_t k = 0; k < sizeof endings / sizeof *endings; k++) {
        const char *at = strstr(name, endings[k]);
        if (at && at > name && (size_t)(at - name) < n) n = (size_t)(at - name);
    }
    for (int k = 0; k < i; k++) same += !strcmp(all[k].name, all[i].name);
    if (same > 1) letters -= 2;
    if (n > letters) n = letters;
    while (n && (name[n] & 0xC0) == 0x80) n--;   // not inside a letter
    if (same > 1) snprintf(out, cap, "%.*s %d", (int)n, name, same);
    else snprintf(out, cap, "%.*s", (int)n, name);
}

static int next_player(int player, int dir) {   // player 1, player 2, nobody
    int at = (player == PLAYER_NOBODY ? 2 : player) + dir;
    return at < 0 || at > 2 ? -2 : at == 2 ? PLAYER_NOBODY : at;
}

// ---- both kinds
static const SettingRow *setting(int page, int i) { return pages[page].keys[i] ? settings_find(pages[page].keys[i]) : NULL; }

const char *options_page_title(int page) { return pages[page].title; }

int options_page_rows(int page) {
    PlayerDevice d[OPTIONS_ROWS];
    if (is_devices(page)) return devices(d);
    int n = 0;
    while (n < OPTIONS_ROWS && setting(page, n)) n++;
    return n;
}

unsigned options_page_version(int page) { return is_devices(page) ? input_devices_version() : 0; }

void options_row_label(int page, int i, size_t letters, char *out, size_t cap) {
    PlayerDevice d[OPTIONS_ROWS];
    out[0] = 0;
    if (is_devices(page)) {
        if (i < devices(d)) device_name(d, i, letters, out, cap);
        return;
    }
    const SettingRow *r = setting(page, i);
    if (!r) return;
    const char *whole = ui_text_in("en", r->label);
    snprintf(out, cap, "%s", strlen(whole) > letters ? settings_short_label(r) : whole);
}

void options_row_value(int page, int i, size_t letters, char *out, size_t cap) {
    PlayerDevice d[OPTIONS_ROWS];
    out[0] = 0;
    if (is_devices(page)) {
        if (i >= devices(d)) return;
        if (d[i].player == PLAYER_NOBODY) snprintf(out, cap, "Nobody");
        else snprintf(out, cap, "Player %d", d[i].player + 1);
        return;
    }
    const SettingRow *r = setting(page, i);
    if (r) settings_plank_value(r, letters, out, cap);
}

int options_row_can_step(int page, int i, int dir) {
    PlayerDevice d[OPTIONS_ROWS];
    if (is_devices(page)) return i < devices(d) && next_player(d[i].player, dir) != -2;
    const SettingRow *r = setting(page, i);
    return r && settings_can_step(r, dir);
}

int options_row_step(int page, int i, int dir) {
    PlayerDevice d[OPTIONS_ROWS];
    if (is_devices(page)) {
        if (i >= devices(d)) return 0;
        int to = next_player(d[i].player, dir);
        return to != -2 && input_device_give(d[i].id, to);
    }
    const SettingRow *r = setting(page, i);
    return r && settings_step(r, dir);
}
