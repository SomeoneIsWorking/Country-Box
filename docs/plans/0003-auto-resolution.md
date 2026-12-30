---
id: 0003
title: The resolution is Auto by default and follows the window
status: done
created: 2026-12-29
---

A rule for all ports, passed on by the coordinator on 2026-12-29 (`game-port-structure`, Product shape).

- "Auto" is the default of the resolution setting; the label is just that word, with nothing in brackets (the user,
  2026-12-29). It follows the window's real pixel size live: resizing, fullscreen,
  another display, display scaling.
- With FSR on, the output is the window's size and the game renders at that size divided by the quality's factor; with it
  off, the game renders at the window's size.
- A fixed choice the player made stays.

## Design

- `core/runtime/render_size.c` answers "what size does the game draw at": the window's pixels fitted to the picture's shape,
  or the fixed size of `video.render_resolution`, divided by FSR's factor (Quality 1.5, Balanced 1.7, Performance 2), its
  height between 360 and 2160. A window that is being resized is followed once its size has held for 300 ms.
- `video.upscaler` ("AMD FSR 1") is Auto, Off, Native, Quality, Balanced or Performance; Native only sharpens when the
  picture has the window's size. Auto, the default, is Native, except on an integrated GPU with the resolution on Auto and a
  window higher than 1080 lines: the game then draws 1080 lines (issue 0013).
- An older settings file's `operation_mode` becomes the fixed size it stood for.
- Tropical Freeze (`dktf_aspect.c`): its size getters answer with that size and its graphics are told to make their targets
  again, as for 16:10.
- Returns HD 1.1.0 (`dkcr_screen.c`): Unity's screen manager asks for its size again when the performance-mode message is
  pushed; the function that sets it is kept from cutting the size to 1920x1080. The window's three images,
  and the game's own description of them, are made at 3840x2160 at start (about 100 MB of video memory). 1.0.0 stays at 1920x1080.

## Progress

- [x] How each game takes another size at start, and while it runs
- [x] Auto in both games, FSR with a quality choice: both pictured at 1280x720, 2560x1440, 3840x2160, Auto and FSR
  Performance, changed while running (hidden run on the Ally, 2026-12-30)
- [x] A window that is resized: the size follows a real hidden window once it rests, and the game is told
  (`core/tests/runtime_checks.py size`, 2026-12-30). Dragging the window of a running game is left for the user's look (S007).
