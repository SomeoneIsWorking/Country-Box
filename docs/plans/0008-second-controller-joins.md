---
id: 0008
title: Which controller plays for which player
status: in-progress
created: 2026-12-30
---

Decided by the user on 2026-12-30 (the Ally, through openSU's agent): two players are no setting, and the "Two players" option made
the same day goes. Later that day: a second controller that always joins contradicts changing controllers in the middle of a game.
Super Mario Sunshine's port solves that well and is the example. There is also to be a menu that says which device plays for which
player, made once for all the ports, since many of them need it.

## Design

- Alone, any controller can be picked up: the one used last is player 1's.
- Start on a controller that is not player 1's joins as player 2. Player 2 holds Start to leave.
- Player 2's controller drops out: the place is kept for half a minute, for that controller or another one.
- An idle controller, a handheld's own controls or a wheel is nobody's. One controller that shows up twice (itself and Steam's copy
  of it) is one player: its buttons go down together.
- The menu: PC OPTIONS, DEVICES in both games (`core/runtime/options_pages.c`) lists the keyboard and each controller with Player 1,
  Player 2 or Nobody. A change counts at once; what it takes the place of goes where the device came from. It is not saved, since a
  controller has no name that lasts, and so the launcher, which runs before the game, has no such page.
- The rule for who holds what is Lucent's `player_devices` (submodule `core/runtime/third_party/lucent`), as in Borderlands 2 (its
  plan 0051), X-Men Legends II (0266) and Super Mario Sunshine (0033). What a press means is this port's own.
- Player 2's controller vibrates once when it becomes theirs.

Owner: `core/runtime/pad_players.cpp`.

## Progress

- [x] The rule in a test (`core/tests/runtime_checks.py pads`)
- [ ] Seen by the user with two controllers
- [x] Released as 1.0.12.5 and installed on the PC and the Ally, 2026-12-30; the stopgap line `coop = 1` in the Ally's `mp4.ini` removed
- [ ] The menu
