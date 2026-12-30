---
id: 0002
title: On the Ally only Returns HD starts through Country-Box
status: investigating
symptom: openSU's Country-Box tile goes straight into Returns HD; Tropical Freeze's tile offers only the emulator
state_items: [S006]
tags: [install, opensu]
created: 2026-12-29
updated: 2026-12-30
---

Reported by the user on 2026-12-29 (Ally, in openSU). Expected: each game's own tile starts that game through Country-Box.

- The Ally's two shortcuts and openSU's own two entries hold the right commands (`--freeze`, `--returns`).
- Tropical Freeze's own command starts it on the Ally: title screen and attract demos for 150 s (hidden run, 2026-12-29).
- Returns HD's own command starts it too (same check).
- So the fault was in how openSU offers its entries. openSU 0.7.2-1093, installed on this PC and the Ally, offers
  Country-Box beside Eden for both games (seen in this PC's library). Open until seen on the Ally's own screen.
- 2026-12-30: the Ally runs openSU 0.7.2-1196; both menu entries there have the right names and commands, and openSU's list of
  ports holds both games. What the Play menu shows there is not seen yet; if it is only the emulator, the fault is openSU's.
- Waits only for the user's look at Tropical Freeze's page on the Ally; the coordinator asked on 2026-12-30.
