// Country-Box: who gets which controller, through the shipping runtime/pad_players.cpp and SDL's own virtual gamepads, which
// exist inside this program only. Run by tests/runtime_checks.py.
#include <stdarg.h>
#include <stdio.h>

#include "pad_players.h"

static uint64_t g_ms = 1000;
static int g_failed, g_checks;

void rt_log(const char *fmt, ...) { (void)fmt; }

typedef struct { SDL_JoystickID id; SDL_Joystick *j; } Pad;

static void frames(int ms) {
    for (uint64_t end = g_ms + (uint64_t)ms; g_ms < end; g_ms += 4) SDL_UpdateGamepads(), pad_players_update(g_ms);
}

static Pad connect_pad(void) {
    SDL_VirtualJoystickDesc d;
    SDL_INIT_INTERFACE(&d);
    d.type = SDL_JOYSTICK_TYPE_GAMEPAD, d.vendor_id = 0x1209, d.product_id = 0xc0b0, d.name = "check";
    d.naxes = SDL_GAMEPAD_AXIS_COUNT, d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    Pad p = {SDL_AttachVirtualJoystick(&d), NULL};
    p.j = SDL_OpenJoystick(p.id);
    for (int a = SDL_GAMEPAD_AXIS_LEFT_TRIGGER; a <= SDL_GAMEPAD_AXIS_RIGHT_TRIGGER; a++) SDL_SetJoystickVirtualAxis(p.j, a, -32768);
    frames(1100);
    return p;
}

static void disconnect_pad(Pad *p) {
    SDL_CloseJoystick(p->j);
    SDL_DetachVirtualJoystick(p->id);
    frames(100);
}

static void hold(Pad *p, int button, int down) { SDL_SetJoystickVirtualButton(p->j, button, down); }

static void press(Pad *p, int button) {
    hold(p, button, 1), frames(100);
    hold(p, button, 0), frames(100);
}

static void check(const Pad *one, const Pad *two, const char *what) {
    SDL_JoystickID a = pad_player(0) ? SDL_GetGamepadID(pad_player(0)) : 0, b = pad_player(1) ? SDL_GetGamepadID(pad_player(1)) : 0;
    g_checks++;
    if (a != (one ? one->id : 0) || b != (two ? two->id : 0)) g_failed++, printf("FAILED: %s\n", what);
}

int main(void) {
    enum { A = SDL_GAMEPAD_BUTTON_SOUTH, B = SDL_GAMEPAD_BUTTON_EAST, START = SDL_GAMEPAD_BUTTON_START, GUIDE = SDL_GAMEPAD_BUTTON_GUIDE };
    SDL_SetHint(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT, "0x1209/0xc0b0");   // no controller of the machine
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (!SDL_Init(SDL_INIT_GAMEPAD)) return printf("no gamepads: %s\n", SDL_GetError()), 2;

    Pad own = connect_pad(), a = connect_pad();
    check(&own, NULL, "the first controller is player 1's, a second one lying idle nobody's");
    press(&a, GUIDE);
    check(&own, NULL, "waking a controller up is no joining");
    press(&a, A);
    check(&a, NULL, "the first controller used is player 1's, not a handheld's own idle controls");
    Pad b = connect_pad();
    check(&a, NULL, "a connected controller does not join by itself");
    press(&b, A);
    check(&b, NULL, "a player alone picks up another controller");
    hold(&b, B, 1), frames(100), press(&a, A);
    check(&b, NULL, "nobody takes the game from someone playing");
    hold(&b, B, 0), frames(100), press(&a, A);
    check(&a, NULL, "and back to the first one");
    press(&b, START);
    check(&a, &b, "Start on another controller joins as player 2");
    press(&b, START);
    check(&a, &b, "a short Start is player 2's pause");
    hold(&b, START, 1), frames(2000);
    check(&a, NULL, "holding Start leaves");
    frames(500), hold(&b, START, 0), frames(100);
    check(&a, NULL, "and does not join again by itself");
    press(&b, START);
    check(&a, &b, "joining again");
    press(&own, A);
    check(&a, &b, "a third one changes nothing");

    disconnect_pad(&b);
    check(&a, NULL, "player 2's controller drops out");
    b = connect_pad();
    press(&b, B);
    check(&a, &b, "and comes back as player 2's with any button");

    disconnect_pad(&a);
    check(&own, &b, "player 1's drops out: player 2 stays player 2");
    a = connect_pad();
    press(&a, A);
    check(&a, &b, "player 1's comes back as player 1's");

    disconnect_pad(&b), frames(31000);
    b = connect_pad();
    pad_players_wait_for_second(1);
    press(&b, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
    check(&a, NULL, "the game waits for player 2: L alone takes nothing from player 1");
    hold(&b, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, 1), frames(100), press(&b, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    hold(&b, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, 0), frames(100);
    check(&a, &b, "L and R together join as player 2");
    pad_players_wait_for_second(0);

    disconnect_pad(&b), frames(31000);
    b = connect_pad();
    press(&b, A);
    check(&b, NULL, "long after player 2 went, a controller is player 1's again");
    press(&a, A);
    hold(&b, A, 1), frames(20), hold(&a, A, 1), frames(200), hold(&b, A, 0), frames(20), hold(&a, A, 0), frames(200);
    hold(&a, B, 1), frames(20), hold(&b, B, 1), frames(200), hold(&a, B, 0), frames(20), hold(&b, B, 0), frames(200);
    check(&a, NULL, "one controller seen twice stays one player");
    press(&b, START);
    check(&a, &b, "joined again");
    player_device_give(b.id, 0);
    check(&b, &a, "the devices page swaps two controllers");
    player_device_give(a.id, PLAYER_NOBODY);
    check(&b, NULL, "and takes player 2's away");
    player_device_give(b.id, 1);
    frames(20);
    check(&own, &b, "player 1's own controller goes to player 2 and an idle one takes its place");
    player_device_give(0, 1);
    g_checks++;
    if (keyboard_player() != 1 || pad_player(1)) g_failed++, printf("FAILED: player 2 plays with the keyboard\n");
    press(&a, START);
    g_checks++;
    if (keyboard_player() != 1 || pad_player(1)) g_failed++, printf("FAILED: Start does not take player 2's place from the keyboard\n");
    player_device_give(0, 0);
    disconnect_pad(&own), disconnect_pad(&b), disconnect_pad(&a);
    check(NULL, NULL, "none is left");
    a = connect_pad();
    check(&a, NULL, "a controller connected later is player 1's at once");
    printf("pads: %d checks, %d failed\n", g_checks, g_failed);
    SDL_Quit();
    return g_failed != 0;
}
