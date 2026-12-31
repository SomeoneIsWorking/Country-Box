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

## How Cranky works (1.1.0; 1.0.0 has no Dixie, so he cannot stand in for her there)

- `core/runtime/dkcr_cranky.c`: the choice. To the game and in the save file he is Dixie; the setting `CRANKY` says that she is him. The
  character screen gets one more entry, the island map's switch goes Diddy, Dixie, Cranky, and the head icons take `cranky_head_*`
  from the title's pictures. The game itself cannot load a level with type 7: he gets no model there.
- `core/runtime/dkcr_cranky_model.c`: the body. `mrModelObject.CustomAwake` sees every model of a scene. The shop's node `f` is copied
  on the map and kept (`DontDestroyOnLoad`) without the chair; each Dixie in a level gets a copy below her own `f`, turned by the
  rule above. His back is straightened by 0.7 of the angle to hers, or he looks at the ground.
- The game switches her renderers on again by a way no hook sees, so they go to layer 3, which no camera draws; `Renderer.get_enabled` still
  tells whether the game wants her seen (in a barrel she is not).
- The pogo cane is `CPlayerModulePogoStick`, which every second Kong has. Its two questions ask the player's type, so that reads 7 while they
  run, for him alone and when Donkey Kong carries him. `JumpHeldByPogoStickController` is called without a valid `this`.
- Known limits: he speaks with Dixie's voice, his face and beard do not move, and the game's text says that player 2 can choose Diddy or Dixie.

## Progress

- [x] Cranky: his model, Dixie's movements, the pogo cane (seen in `l02_beach` with two players, 2026-12-31)
- [x] Choosing him on the character screen and the map, his head and name
- [ ] Not seen yet: the cane while Donkey Kong carries him, spikes and enemies under it, barrels, other levels
- [ ] Funky

## To find out

- Funky's second jump, glide and surfboard that stands on spikes.
