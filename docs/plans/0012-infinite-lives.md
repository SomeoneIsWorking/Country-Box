---
id: 0012
title: Infinite lives, for players who want them
status: in-progress
created: 2026-12-30
---

Asked for by the user on 2026-12-30: an option that keeps the lives from running out. Off by default, takes effect at once, in the
launcher and in PC OPTIONS of both games. Together with plan 0010 it may need a page of its own for how the game plays.

## Design

- `gameplay.infinite_lives` (`MP4_INFINITE_LIVES`), on the MORE page. Owner: `core/runtime/infinite_lives.c`.
- The count stays as it is; a lost life still restarts from the checkpoint. A player who turns it on with no life left has one.
- Returns HD takes lives in `Checkpoint.ISC_SpawnPlayer` and, for a second player who floats back in, in
  `CPlayerModuleRiseFromTheGrave.multiplayer_post_think` (item 11 of `CPlayerState`; 1.0.0 has the subtraction inlined, so the count
  is put back after both). `PlayerRespawn.Update` ends the game when none is left.
- Tropical Freeze takes them all through `CPlayerState::RemoveFromInventory` (item 8), which is passed over for lives.
  `CPlayerRespawnGOC::Think` finds none left.

## Progress

- [x] Both games, the launcher's setting
- [ ] Seen while playing: lives lost alone and with two players
