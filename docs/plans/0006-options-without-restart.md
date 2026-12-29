---
id: 0006
title: Every option takes effect at once
status: done
created: 2026-12-29
---

Asked for by the user on 2026-12-29 (Fedora), on seeing the restart notes: no option may need the game to be started again.
Release 1.0.12.2 waits for it.

- Resolution, Anisotropic filtering and Tropical Freeze's Aspect ratio change while the game runs, between two frames.
- The restart notes go, and the game is not restarted by itself in their place.
- Where one cannot be done live, what stops it is written here first.
- Auto resolution (plan 0003) needs the same live resize and is done with it if that is shorter.

## How

- Resolution: the runtime tells the game what the console does when it is docked or taken out (`ov_operation_mode_follow`),
  and both games resize by themselves. The controller stays a full-key one in both, so a second player works at 720p too.
- Anisotropic filtering: the samplers are made again (`vk_sampler_anisotropy_follow`).
- Aspect ratio in Tropical Freeze: before a frame the game's own `SetupWindow` makes the window's textures in the new shape
  (`dktf_aspect.c`). Only moving the crop left ghost outlines: the game's smoothing pass samples the whole texture. The game
  also carries the last frame's aspect over, so 16:9 is given back explicitly.

## Seen on 2026-12-30 (`CB_OPTIONS_TOUR`, hidden run on the Ally, title screen)

Both games: 1080p to 720p and back, 16x filtering; Tropical Freeze: 16:9 to 16:10 and back, at both resolutions. Sizes, view
and edges right in every picture. Not seen: a change in the middle of a level, two controllers at 720p.
