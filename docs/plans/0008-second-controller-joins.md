---
id: 0008
title: A second controller simply joins
status: in-progress
created: 2026-12-30
---

Decided by the user on 2026-12-30 (the Ally, through openSU's agent): two players are no setting. A second controller joins by
itself, and the "Two players" option made the same day goes.

## Design

- `core/runtime/pad_players.c` decides which controller is whose. The first one used is player 1, the next one used is player 2.
- Used means a button is held: a handheld's own controls, a wheel or a pad that lies idle never makes a game two-player.
- One controller that shows up twice (itself and Steam's copy of it) is one player: its buttons go down together.
- A player keeps the controller until it disconnects. Player 1's comes back as player 1's, also when another idle one filled in.

## Progress

- [ ] Joining, leaving and coming back in a test (`core/tests/runtime_checks.py pads`)
- [ ] Seen once in the game
- [ ] Released and installed on the PC and the Ally; the stopgap line `coop = 1` in the Ally's `mp4.ini` removed
