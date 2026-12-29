---
id: 0001
title: The port's options inside both games' own menus
status: in-progress
created: 2026-12-29
---

Asked for by the user on 2026-12-29 (Fedora): the options of the port can so far be reached only from the launcher, and
they are wanted inside both games.

- They belong in the game's own pause or Options menu, look like it, and work with the controller.
- Button pictures are the right ones for the controller, from the shared `port-assets` set.
- No convoluted overlay menu and no separate menu beside the game's own. If a game's menu cannot hold them, the reason
  is shown with evidence and the simplest menu opens from the pause screen.
- The launcher and the game share one owner of the settings.
- It is plain which options apply at once and which need a restart.
- What Gears of War (COGBox) and Wind Waker HD can use as well is shared, not written three times.

- Only what a PC game offers, in the games and in the launcher (rule for all ports, 2026-12-29): the renderer's own
  switches are not shown and the port picks their values.
- Reported by the user on 2026-12-29 from a picture of Returns HD's Display page: the window size is wider than its place
  and runs through both arrows and the label. Every value has to fit between its arrows, and the pages as a whole have to be
  roomier (same day).
- The user on 2026-12-29: nobody should be playing Returns HD 1.0.0, its co-op is broken. So the page is made for 1.1.0
  only, though the 1.0.0 base package (separate from the update's) is there to read if that ever changes.
- Reported by the user on 2026-12-29 from a picture of Returns HD's PC OPTIONS: the menu lies over the title's logo and its
  "Press L + R". The picture came from `CB_OPTIONS_TOUR`, which opens the Options without leaving the title; from the pause
  menu the level is darkened behind it. The tour has to open them where a player does.
- Every label is in the words PC games use (rule for all ports, 2026-12-29).

## Design

`core/runtime/settings.c` stays the one owner of the options. `dkcr_options.c` and `dktf_options.c` add one plank to each
game's Options screen, which opens pages cloned from the game's own.

## Written, not built or seen (2026-12-29)

- Returns HD: wider rows with whole words, four pages, the empty place of the MORE page hidden.
- Tropical Freeze: six planks on the map by shrinking the page as a whole; pages follow the game each frame, not only
  after a button.
- Both: `CB_OPTIONS_TOUR=<folder>` opens every page by itself and saves its picture.
- To look at: whether every page is roomy, whether the focus passes the hidden place in Returns HD, whether MORE is there.

## Progress

- [ ] Returns HD: every option reachable, on by default
- [ ] Tropical Freeze: every option reachable, on by default
- [ ] Restart shown on each option
- [ ] Button pictures
- [ ] Released, both installs updated
