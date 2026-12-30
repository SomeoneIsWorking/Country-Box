---
id: 0004
title: Returns HD 1.0.0 with its co-op repaired by the port
status: in-progress
created: 2026-12-29
---

An idea of the user's from 2026-12-29 (Fedora), taken up on 2026-12-30: a player without the game's 1.1.0 update has working
co-op, because the port repairs it.

## What is broken, and what 1.1.0 changed

Two players who land on one enemy together: the first one beats it, and the second falls through instead of bouncing.
1.1.0 adds one branch to `Creature.ISOH_NotifyTouch`: a dead enemy still bounces a player who has not touched it, during the
first quarter second after its death. The rest of the contact code is the same in both versions.

## Design

- `core/runtime/dkcr_coop.c` does the same from hooks, on 1.0.0 only.
- `controls.two_players` ("Two players", off by default) lets a second controller join, at once. It was only the variable
  `MP4_COOP` before.
- PC OPTIONS works on 1.0.0: its two missing offsets are in `dkcr_offsets.h`. 1.0.0 stays at 1920x1080 (plan 0003).

## Progress

- [x] The repair, with a test of its rules on stand-ins for the game (`core/tests/runtime_checks.py coop`)
- [x] On the real 1.0.0: the game starts with it, PC OPTIONS and its pages open, a second player joins (hidden run, 2026-12-30)
- [ ] Two players bouncing off one enemy in a level: not seen
