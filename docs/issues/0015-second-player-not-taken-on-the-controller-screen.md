---
id: 0015
title: Returns HD's controller screen does not take the second player's L + R
status: resolved
symptom: "PLEASE CONNECT TWO CONTROLLERS": player 2 presses LB + RB as the screen says, and it keeps waiting
state_items: [S010]
tags: [co-op, controllers, returns]
created: 2026-12-31
updated: 2026-12-31
---

Found on 2026-12-31 in a test run with two virtual gamepads on the Ally (2 PLAYERS on the island map); 1.0.12.5 and 1.0.12.6 have it.

Cause: `core/runtime/pad_players.cpp:player_for` let only Start join. L + R on the second controller counted as the lone player
picking up another one, so that controller became player 1's and the game never saw a second one.

Fix: the game says when it waits and for how many (`FE.NXInput.mode` and `playersCount`, read by `dkcr_coop.c`). While it waits for two,
L + R together on another controller joins as player 2, and no other press takes player 1's place. Start joins as before.

The one hook more could reach the table's 32 on 1.0.0, so `rt_base.c` holds 64.

Checked by `core/tests/runtime_checks.py pads` and in the game: two virtual gamepads join on that screen and both play in a level.
Not looked at: whether Tropical Freeze has such a screen.
