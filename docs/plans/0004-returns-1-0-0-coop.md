---
id: 0004
title: Returns HD 1.0.0 with its co-op repaired by the port
status: planned
created: 2026-12-29
---

An idea of the user's from 2026-12-29 (Fedora), not to be started yet: they had meant to repair co-op by hand had the
game's 1.1.0 update not done it. The port could do that for 1.0.0, so that a player without the update has working co-op.

## To find out first

- What is broken in 1.0.0's co-op: not written down here yet, and to be reproduced on 1.0.0.
- What 1.1.0 changed there: both packages are at hand, so the two versions' code can be compared.

## Would come with it

- The in-game PC OPTIONS page on 1.0.0: it needs `RectTransform.get/set_sizeDelta_Injected` of that version in
  `dkcr_offsets.h`, read from the base package.
- The README's line that sends players to 1.1.0 goes.
