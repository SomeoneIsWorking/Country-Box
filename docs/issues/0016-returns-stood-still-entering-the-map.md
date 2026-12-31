---
id: 0016
title: Returns HD stood still while the island map loaded, once
status: open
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

Next: the same start with all cores busy and those two variables set, which write down where each thread is.
