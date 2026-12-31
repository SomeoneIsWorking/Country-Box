---
id: 0016
title: Returns HD stood still while the island map loaded, once
status: investigating
symptom: after confirming two players on the title, the picture stayed and nothing more was presented; the sound threads ran on
state_items: [S012]
tags: [returns, freeze]
created: 2026-12-31
updated: 2026-12-31
---

Seen once in a hidden run on the ROG Ally on 2026-12-31 (game 1.1.0), at about 58 s, while other jobs used all its cores. The last lines of the
log are memory given back by the title's scene; the watchdog found no work pending on the GPU and wrote no threads down.

Looked at: 29 more starts through the same screens passed (`CB_WATCHDOG=2 CB_WATCHDOG_IDLE=1`, most with idle cores). The build was the
first with Cranky (plan 0009); of its code only the choice on the character screen had run by then, his model comes later. Whether an
earlier build does it too is not known.

Seen a second time on 2026-12-31, again in a hidden run on the busy Ally, without the two variables: on the way to the title's menu, at frame
507, right after memory given back by a scene. The build had Funky (plan 0009); of his code only the reading of his data had run.

The watchdog kept silent in this very case: with nothing pending on the GPU it took the window for hidden. Since 2026-12-31 it asks the window,
and a game that stands still on screen for 10 s writes down every thread with its call chain, in a player's log too (after 1.0.12.8).

Eight more starts held to three cores of the Ally, 70 s each, passed on 2026-12-31, so a lack of cores alone does not bring it on.

Next: read such a dump, from any later run or a player's log. No further starts are made only to look for it.
