// Country-Box: which connected gamepad is whose. Alone, the one used last is player 1's. Start on another one joins as player 2,
// who leaves by holding Start; an unplugged one's place is kept for a while. Used: a button or the left stick is pressed on it,
// so a handheld's own controls or a wheel lying idle is nobody's. SDL's gamepads are up to date and one lock is held around
// every call.
#pragma once
#include <SDL3/SDL.h>
#include <stdint.h>

void pad_players_update(uint64_t now_ms);
SDL_Gamepad *pad_player(int player);   // 0 or 1; NULL without one; valid until the next update
