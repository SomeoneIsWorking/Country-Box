---
id: 0009
title: Funky Kong and Cranky Kong playable in Returns HD
status: in-progress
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

- The models in a level (read from the game's files, 2026-12-31): the Kongs' are stored without a bone hierarchy; what an animation moves is
  a flat list of joints under the model (`o/m/f`, names such as `Dixie:l_knee_jnt`). Dixie's list has 55: spine 1 to 4, collars, shoulders,
  elbows, wrists, fingers, knees, ankles, balls of the feet, head, jaw, pupils; only the hips are missing. Diddy's 38 lack collars,
  ankles and most fingers.
- Cranky (`level3`, the one skinned mesh there with 51 bones) keeps a full hierarchy from `Skeleton_Root` through `rocker_jnt`, with
  `staff_jnt` for the cane, a beard of three joints and `eyeglasses_jnt`.
- The game still has the Unity calls this needs: `SceneManager.LoadSceneAsync`, `Object.Instantiate`, `DontDestroyOnLoad`, `Transform.Find`,
  and a transform's rotation and position, read and set. `SkinnedMeshRenderer.bones` is gone, so joints are found by name.
- Rest poses (`level3`, `level11`): both are T-poses with the same joints. Cranky faces -z and Dixie +z; his shoulders are at a height of 1.22
  and hers at 0.84; he is hunched. A level holds several copies of Dixie's model, all in the same rest pose.

## Design

- One joint: with `d` hers and `d0` her rest, `c0` his rest and `y` the half turn about the up axis, all in the model's space, his rotation
  is `y (d d0^-1) y^-1 c0`. His model is scaled to her height and turned by `y`.

- Cranky stands in Dixie's place and follows Dixie's skeleton: each joint turns by what hers has turned from its rest pose; a hip points at her
  knee; the beard, glasses and cane keep their rest pose. Dixie's own meshes are hidden.

- Cranky needs no Tropical Freeze copy.
- Funky's model comes from the player's own Tropical Freeze copy, read at start. Without that copy he is not offered.
- Nothing of either game is shipped.

## How it works (1.1.0; 1.0.0 has no Dixie, so nobody can stand in for her there)

- `core/runtime/dkcr_second_kong.c`: the choice. To the game and in the save file both are Dixie; the setting `SECOND_KONG` (`cranky`,
  `funky`) says who she is. The character screen gets one more entry for each, the island map's switch goes Diddy, Dixie, Cranky, Funky.
  Cranky's head icon is `cranky_head_*` from the title's pictures, Funky's is drawn from his model. The game itself cannot load a level
  with type 7: Cranky gets no model there.
- `core/runtime/dkcr_dixie.c`: every model of Dixie, seen through `mrModelObject.CustomAwake`, and each frame her joints' turns from the rest
  pose, handed to the body that stands in for her.
- `core/runtime/dkcr_cranky_model.c`: his body. The shop's node `f` is copied on the map and kept (`DontDestroyOnLoad`) without the chair;
  each Dixie in a level gets a copy below her own `f`. His back is straightened by 0.7 of the angle to hers, or he looks at the ground.
- `core/runtime/dktf_funky_data.c`: Funky as Tropical Freeze stores him (`PreLoadPak.pak`, read by `retro_pack.c`): 16490 vertices, 188 joints,
  two pictures, his board. The parts of the model are in groups the game shows by need: 0 body, 1 and 3 bananas, 2 snorkel, 4 board, 5 teeth.
  The launcher names the folder of the player's copy (`--freeze-romfs`); without it he is not offered.
- `core/runtime/dkcr_funky_model.c`: his body in Returns. It is skinned on the CPU each frame and drawn by a mesh renderer of the game with a copy
  of Dixie's material and his picture. His second jump is her hair spin (`CPlayerModuleFlutterJump`) with 1.6 units of height added at its
  start. The board is out while he glides, and while it takes damage of the type "hazard" (`Player_CanAvoidDamage`) that he meets
  standing or falling.
- The game switches her renderers on again by a way no hook sees, so they go to layer 3, which no camera draws; `Renderer.get_enabled` still
  tells whether the game wants her seen (in a barrel she is not).
- The pogo cane is `CPlayerModulePogoStick`, which every second Kong has. Its two questions ask the player's type, so that reads 7 while they
  run, for him alone and when Donkey Kong carries him. `JumpHeldByPogoStickController` is called without a valid `this`.
- Known limits: both speak with Dixie's voice, their faces do not move, Funky's fur is flat, and the game's text says that player 2 can choose Diddy or Dixie.

## Progress

- [x] Cranky: his model, Dixie's movements, the pogo cane (seen in `l02_beach` with two players, 2026-12-31)
- [x] Choosing him on the character screen and the map, his head and name
- [ ] Not seen yet: the cane while Donkey Kong carries him, spikes and enemies under it, barrels, other levels
- [x] Funky: his model, Dixie's movements, the glide on his board (seen in `l02_beach` with two players, 2026-12-31)
- [x] Choosing him on the character screen and the map, his head and name
- [ ] Not seen yet: Funky on spikes, the height of his second jump in play, Donkey Kong carrying him, other levels
