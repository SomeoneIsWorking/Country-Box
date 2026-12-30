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

- Cranky needs no Tropical Freeze copy: `level3`, his shop's scene, is the world map, which is open before every level. His model is
  cloned there and kept (`DontDestroyOnLoad`), so no extra scene is loaded. It moves with the second Kong's
  skeleton, bone by bone from the difference to each rest pose; the pogo module is his move.
- Funky's model comes from the player's own Tropical Freeze copy, read at start. Without that copy he is not offered.
- Nothing of either game is shipped.

## Progress

- [x] His model from the map in a level (a prototype outside the repository, `l02_beach` on 1.1.0, 2026-12-31): `mrModelObject.CustomAwake` sees
  every model of a scene; the node `f` is cloned with `Object.Instantiate`, kept with `DontDestroyOnLoad` and hung below the Kong's `f`. On the
  map his 27 renderers are off and have to be switched on. Textures, fur and lighting are right.
- [ ] His rocking chair hidden (it is part of the same model)
- [ ] His joints follow Dixie's, her meshes hidden
- [ ] The pogo module on the player
- [ ] Choosing him: the character menus, his icons and name
- [ ] 1.0.0

## To find out

- What the pogo module needs from the player's data.
- Funky's second jump, glide and surfboard that stands on spikes.
