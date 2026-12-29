---
id: 0003
title: The resolution is Auto by default and follows the window
status: planned
created: 2026-12-29
---

A rule for all ports, passed on by the coordinator on 2026-12-29 (`game-port-structure`, Product shape).

- "Auto" is the default of the resolution setting. It follows the window's real pixel size live: resizing, fullscreen,
  another display, display scaling.
- With FSR on, the output is the window's size and the game renders at that size divided by the quality's factor; with it
  off, the game renders at the window's size.
- A fixed choice the player made stays.

## What is there now

Both games draw at the console's two sizes, 1920x1080 or 1280x720, read at start (`video.render_resolution`); FSR 1 then
scales that picture to the window. Tropical Freeze's sizes come from small getters the port already answers for 16:10
(`dktf_aspect.c`); Returns HD asks for the display's size (`ov_mp4.c`).

## Progress

- [ ] How each game takes another size at start, and while it runs
- [ ] Auto in both games, FSR with a quality choice
