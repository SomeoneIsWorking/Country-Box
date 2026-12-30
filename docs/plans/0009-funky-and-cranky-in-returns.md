---
id: 0009
title: Funky Kong and Cranky Kong playable in Returns HD
status: planned
created: 2026-12-30
---

Asked for by the user on 2026-12-30: the Kong with the surfboard (Funky) and the grandpa (Cranky), as in
Tropical Freeze, in Returns HD too.

## Found (2026-12-30, game version 1.1.0)

- 1.1.0 is written for three second Kongs: character types Diddy, Dixie and Cranky, with Cranky's own cases for the head icons,
  the barrel item, the menus and the choice of character (`CharacterTypeSetter.SetForCranky`, `kCharacterType_Cranky`,
  `CrankyFixConfig`). Only the type `kCharacterType_Funky` exists of Funky.
- The menus go through a list of characters set in the scene (`ChooseCharacterWidgetController`), so a third entry fits.
- Dixie's hair spin is `CPlayerModuleFlutterJump`, made in `KONGPlayer.Init`. Beside it stands `CPlayerModulePogoStick`:
  finished code (its states, the time window for the jump button, a bounce that hits what is below) that nothing creates.
- Cranky's model is in the game, in the shop's scene: body, fur, eyes, glasses and cane, with a skeleton. His only animations are
  the shop's. He has no playable model or animations. Funky's model is not in Returns.

## Design

- Cranky needs no Tropical Freeze copy: his shop model is kept after the shop's scene is loaded and moves with the second Kong's
  skeleton, bone by bone from the difference to each rest pose; the pogo module is his move.
- Funky's model comes from the player's own Tropical Freeze copy, read at start. Without that copy he is not offered.
- Nothing of either game is shipped.

## To find out

- Which bones of Cranky and of Diddy or Dixie belong together, and what the pogo module needs from the player's data.
- Funky's second jump, glide and surfboard that stands on spikes.
