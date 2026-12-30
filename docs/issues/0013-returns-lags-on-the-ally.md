---
id: 0013
title: Returns HD lags on the Ally
status: open
symptom: 46 frames a second instead of 60, one frame in four late, on the ROG Ally in balanced mode
state_items: [S002]
tags: [performance, returns, ally]
created: 2026-12-30
updated: 2026-12-30
---

Noticed by the user while playing on the Ally on 2026-12-30 (1.0.12.5, 13 to 15 W). That session's log: the last minutes have a mean
of 46.5 fps, 1% low 32, 755 of 2790 frames over 25 ms, and the parts of a frame that the log lists explain almost none of them.

**Cause:** `render_size.c` with the resolution on Auto drew at the window's full 3840x2160, because the Ally was on a 4K
television, and its integrated GPU cannot draw that 60 times a second at 13 W: most of the worst frames were spent waiting to
present, and the rate fell from 59 to 44-48 fps when the power limit came down after two minutes.

**Fix:** the FSR setting's new default, Auto, has an integrated GPU draw 1080 lines and scales them up (plan 0003). Checked by
`runtime_checks.py size`. Open until it has been seen on the Ally on that television.
