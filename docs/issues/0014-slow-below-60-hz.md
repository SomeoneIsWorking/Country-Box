---
id: 0014
title: Both games run slow on a display below 60 Hz with VSync On
status: resolved
symptom: on a 50 Hz display with VSync On the game runs at 50 of its 60 steps a second, 83% speed
state_items: [S002]
tags: [presentation, vsync, steam-deck]
created: 2026-12-31
updated: 2026-12-31
---

Looked for on 2026-12-31 after a Steam Deck player's report on another port: Gaming Mode at 50 Hz slowed that game. A hidden Gamescope at
50 Hz on the Ally: on the title screen, with VSync on Fast (the default) both games keep 60 frames a second and the sound has no gaps; with On,
they fall to 49.8 and 49.7. The Ally lacks Gaming Mode's own Vulkan
layer, so Returns HD's title screen was run once more with it on the PC, at 50 Hz: 58.4 frames a second with Fast in 1.0.12.6, and with the fix 58.5
(Fast) and 58.1 (On), each over 42 seconds with the loading in them; the sound had no gaps.

**Cause:** `gfx_window.c:present_image` waited up to a second for a swapchain image, and the game waits for the present.

**Fix:** `present_image` waits a quarter of a frame and then leaves that picture out, so the display shows fewer pictures and the game keeps
its speed. The same runs with VSync On: 60.0 (Returns HD) and 59.9 (Tropical Freeze).
In a level at 50 Hz with VSync On (`l02_beach`, `l03_mangrove_cranky`; the last 44 seconds of a run on the Ally): 60.0 in both. How a
level ran before the fix was not measured.
