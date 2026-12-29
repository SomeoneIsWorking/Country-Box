---
id: 0003
title: The resolution is Auto by default and follows the window
status: planned
created: 2026-12-29
---

A rule for all ports, passed on by the coordinator on 2026-12-29 (`game-port-structure`, Product shape).

- "Auto" is the default of the resolution setting; the label is just that word, with nothing in brackets (the user,
  2026-12-29). It follows the window's real pixel size live: resizing, fullscreen,
  another display, display scaling.
- With FSR on, the output is the window's size and the game renders at that size divided by the quality's factor; with it
  off, the game renders at the window's size.
- A fixed choice the player made stays.

## What is there now

Both games draw at the console's two sizes, 1920x1080 or 1280x720, read at start (`video.render_resolution`); FSR 1 then
scales that picture to the window. Tropical Freeze's sizes come from small getters the port already answers for 16:10
(`dktf_aspect.c`); Returns HD asks for the display's size (`ov_mp4.c`).

## Design (from reading the code, 2026-12-29; nothing of it is built)

- One owner answers "what size does the game draw at": the window's pixel size, or a fixed choice, divided by the FSR
  quality's factor. `ov_mp4.c` (Returns HD's `GetDefaultDisplayResolution`) and `dktf_aspect.c` (Tropical Freeze's six
  size getters) ask it. Both hold fixed numbers today.
- The setting stops being the console's docked or handheld mode: `ov_input.c` also takes the controller style from that
  mode, so a size must not go through it.
- At start first. Then live: Returns HD has the console's own way (`GetDefaultDisplayResolutionChangeEvent` and the
  operation-mode message), which the port hands out but never signals. Tropical Freeze reads its getters while it builds
  its graphics context; whether it can build it again while running is not known.

To find out before building: whether Returns HD follows the event with any size, or only with 1080p and 720p, and which
of its render targets have sizes of their own.

## Progress

- [ ] How each game takes another size at start, and while it runs
- [ ] Auto in both games, FSR with a quality choice
