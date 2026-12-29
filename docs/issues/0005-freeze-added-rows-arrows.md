---
id: 0005
title: Tropical Freeze's PC OPTIONS pages draw the arrows of rows 3 and 4 further out
status: resolved
symptom: On every page the arrows of the third and fourth row stand about 32 pixels (at 1920x1080) further from the plank than those of the first two
state_items: [S004]
tags: [ui, tropical-freeze]
created: 2026-12-29
updated: 2026-12-30
---

Found on 2026-12-29 in the pictures of `CB_OPTIONS_TOUR` (Ally, hidden run). The options work; it is only the look.

Rows 1 and 2 are the Audio page's own `BaseToggle` clips, rows 3 and 4 are made by `add_clip` in `dktf_options.c`.

Ruled out:

- Place, size or frame of the clips: `x`, `width`, `scaleX` and `currentFrame` of the rows and their arrows read the same
  for all four (the highlighted row apart).
- The highlight: its frames only resize the arrow.
- The scale of the single rows: scaling the page as a whole instead gave the same picture.
- A nine-slice grid: `BaseToggle` and its arrows have none.

Cause: `utilities.BaseToggle` is defined by several movies. `add_clip` makes the one of `shell.PauseMenu`, the movie that loads
the Options (`JOOptions`), and that symbol has the pictures in its arrow clips at x 0 and -64 where the Options movie has -32
for both: 32 units further out on each side.

Fix: `place_arrows` in `dktf_options.c` puts them where the page's own rows have them. Seen on every page (Ally, hidden run,
2026-12-30).
