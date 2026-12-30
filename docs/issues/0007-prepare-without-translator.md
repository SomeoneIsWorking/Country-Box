---
id: 0007
title: Prepare reports success when the shader translator is missing
status: resolved
symptom: the game starts with a black screen after a Prepare that said it was fine
state_items: [S008]
tags: [launcher, prepare]
created: 2026-12-30
updated: 2026-12-30
---

`launcher/src/prepare.cpp` copies `build/xlate/mp4_xlate` beside the game only if it is there and goes on without it; the
log has a warning, the result says ok. The released packages hold the translator, so players do not meet this; it was seen
with a hand-made source folder (2026-12-30). Prepare should stop and name the missing file.

**Fix (2026-12-30):** `PrepareJob::preflight` looks for the translator in the build kit before anything else and refuses a kit
without it, naming the file (`launcher/tests/prepare_test.py`).
