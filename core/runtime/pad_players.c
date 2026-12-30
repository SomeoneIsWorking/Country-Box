#include "pad_players.h"

#include <stdlib.h>
#include <string.h>

#include "host.h"

enum { PADS_MAX = 8, LOOK_MS = 1000, TRIGGER_DOWN = 16384, STICK_PUSHED = 20000 };
// One controller seen twice (itself and Steam's copy) presses both a moment apart; a press counts once it is held so long.
enum { HELD_MS = 50 };
enum { LEAVE_MS = 1500, KEPT_MS = 30000 };
enum { START = 1u << SDL_GAMEPAD_BUTTON_START };

typedef struct {
    SDL_Gamepad *pad;
    uint32_t was_up;       // buttons seen released: one that is down from the start (a wheel's gear) is no press
    uint32_t pressed;      // held now, and not by a player's pad since the press began
    uint64_t pressed_at;
} Waiting;

static SDL_Gamepad *g_player[2];
static int g_used;   // player 1 has pressed something
static Waiting g_waiting[PADS_MAX];
static int g_count;
static uint64_t g_next_look;
static uint64_t g_kept_until;    // player 2's gamepad went: the next one used is theirs
static uint64_t g_start_since;   // player 2 holds Start, 0 if not

SDL_Gamepad *pad_player(int player) { return g_player[player]; }

// Every button but Guide, which wakes a controller up, the two triggers and the left stick.
static uint32_t held(SDL_Gamepad *g) {
    uint32_t b = 0;
    if (!g) return 0;
    for (int i = SDL_GAMEPAD_BUTTON_SOUTH; i <= SDL_GAMEPAD_BUTTON_DPAD_RIGHT; i++)
        if (i != SDL_GAMEPAD_BUTTON_GUIDE && SDL_GetGamepadButton(g, (SDL_GamepadButton)i)) b |= 1u << i;
    if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > TRIGGER_DOWN) b |= 1u << 30;
    if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > TRIGGER_DOWN) b |= 1u << 31;
    int x = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY);
    if (abs(x) > STICK_PUSHED || abs(y) > STICK_PUSHED) b |= 1u << 29;
    return b;
}

static void wait_for_press(SDL_Gamepad *g) { g_waiting[g_count++] = (Waiting){.pad = g}; }

static SDL_Gamepad *take(int i) {
    SDL_Gamepad *g = g_waiting[i].pad;
    memmove(&g_waiting[i], &g_waiting[i + 1], (size_t)(--g_count - i) * sizeof *g_waiting);
    return g;
}

static int known(SDL_JoystickID id) {
    for (int p = 0; p < 2; p++)
        if (g_player[p] && SDL_GetGamepadID(g_player[p]) == id) return 1;
    for (int i = 0; i < g_count; i++)
        if (SDL_GetGamepadID(g_waiting[i].pad) == id) return 1;
    return 0;
}

static void drop_disconnected(uint64_t now_ms) {
    for (int p = 0; p < 2; p++) {
        if (!g_player[p] || SDL_GamepadConnected(g_player[p])) continue;
        SDL_CloseGamepad(g_player[p]);
        g_player[p] = NULL;
        g_next_look = 0;
        if (p == 1) g_kept_until = now_ms + KEPT_MS;
        rt_log("input: player %d's gamepad disconnected", p + 1);
    }
    for (int i = g_count - 1; i >= 0; i--)
        if (!SDL_GamepadConnected(g_waiting[i].pad)) SDL_CloseGamepad(take(i));
}

static void look_for_new(void) {
    int n = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&n);
    for (int i = 0; ids && i < n && g_count < PADS_MAX; i++) {
        SDL_Gamepad *g = known(ids[i]) ? NULL : SDL_OpenGamepad(ids[i]);
        if (g) wait_for_press(g);
    }
    SDL_free(ids);
}

static void give(int player, int i) {
    SDL_Gamepad *g = take(i), *before = g_player[player];
    if (before) wait_for_press(before);
    g_player[player] = g;
    if (player) g_kept_until = 0, g_start_since = 0;
    rt_log("input: player %d has \"%s\"", player + 1, SDL_GetGamepadName(g));
}

static void leave_on_held_start(uint64_t now_ms) {
    if (!(held(g_player[1]) & START)) {
        g_start_since = 0;
        return;
    }
    if (!g_start_since) g_start_since = now_ms;
    if (now_ms - g_start_since < LEAVE_MS || g_count == PADS_MAX) return;
    wait_for_press(g_player[1]);
    g_player[1] = NULL;
    g_start_since = 0;
    rt_log("input: player 2 left");
}

// Whose the gamepad becomes on which `pressed` went down, or -1.
static int player_for(uint32_t pressed, uint64_t now_ms) {
    if (!g_used) return 0;
    if (g_player[1]) return -1;
    if ((pressed & START) || now_ms < g_kept_until) return 1;
    return held(g_player[0]) ? -1 : 0;   // not out of the hands of someone playing
}

void pad_players_update(uint64_t now_ms) {
    drop_disconnected(now_ms);
    leave_on_held_start(now_ms);
    if (now_ms >= g_next_look) g_next_look = now_ms + LOOK_MS, look_for_new();
    if (!g_player[0]) {
        g_used = 0;
        if (g_count) give(0, 0);
    }
    uint32_t players = held(g_player[0]) | held(g_player[1]);
    if (held(g_player[0])) g_used = 1;
    for (int i = 0; i < g_count; i++) {
        Waiting *w = &g_waiting[i];
        uint32_t now = held(w->pad), before = w->pressed;
        w->pressed = now & w->was_up & ~players;
        w->was_up |= ~now;
        if (players & now) w->was_up &= ~(players & now);   // a player's own press, seen a second time
        if (!w->pressed || !before) {
            w->pressed_at = now_ms;
            continue;
        }
        int player = now_ms - w->pressed_at < HELD_MS ? -1 : player_for(w->pressed, now_ms);
        if (player < 0) continue;
        give(player, i);
        g_used = 1;
        return;
    }
}
