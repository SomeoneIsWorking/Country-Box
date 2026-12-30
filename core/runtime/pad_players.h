// Country-Box: which device plays for which player. Who holds what is Lucent's rule (lucent/player_devices.h); this says what
// a press means. Player 1 has the keyboard and, alone, the gamepad used last. Start on another gamepad joins as player 2, who
// leaves by holding Start; an unplugged one's place is kept for a while. Used: a button or the left stick is pressed on it, so
// a handheld's own controls or a wheel lying idle is nobody's. SDL's gamepads are up to date and one lock is held around
// every call.
#pragma once
#include <SDL3/SDL.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { PLAYER_NOBODY = -1, PLAYER_DEVICES_MAX = 9 };

typedef struct {
    SDL_JoystickID id;   // 0: the keyboard
    int player;          // 0, 1 or PLAYER_NOBODY
    char name[64];
} PlayerDevice;

void pad_players_update(uint64_t now_ms);
SDL_Gamepad *pad_player(int player);   // 0 or 1; NULL without one; valid until the next update
int keyboard_player(void);
// While the game asks player 2 for L + R, the gamepad that presses both joins. Any thread, no lock needed.
void pad_players_wait_for_second(int waiting);

// The keyboard and the gamepads connected, in the order they came.
int player_devices(PlayerDevice out[PLAYER_DEVICES_MAX]);
// Gives a device to a player or to nobody; what it takes the place of goes where it came from. 0: player 1 would have nothing.
int player_device_give(SDL_JoystickID id, int player);
// Changes with every change of player_devices.
unsigned player_devices_version(void);

#ifdef __cplusplus
}
#endif
