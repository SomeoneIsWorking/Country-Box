---
id: 0011
title: Middle planks of PC OPTIONS look like the last or the first one
status: open
symptom: in Returns HD some planks in the middle of the added menus have the straight lower edge of a menu's last plank
state_items: [S003]
tags: [options, returns]
created: 2026-12-30
updated: 2026-12-30
---

Reported by the user on 2026-12-30. The game has a first, a middle and a last plank picture. `dkcr_options.c:build` adds planks
as clones of the last or the first one, so Vibration, "Controls" under PC OPTIONS and rows 2 to 4 of each page have the wrong one.
