---
id: 0001
title: The port's options inside both games' own menus
status: done
created: 2026-12-29
---

Asked for by the user on 2026-12-29 (Fedora): the options of the port can so far be reached only from the launcher, and
they are wanted inside both games.

- They belong in the game's own pause or Options menu, look like it, and work with the controller.
- Button pictures are the right ones for the controller, from the shared `port-assets` set.
- No convoluted overlay menu and no separate menu beside the game's own. If a game's menu cannot hold them, the reason
  is shown with evidence and the simplest menu opens from the pause screen.
- The launcher and the game share one owner of the settings.
- Every option applies at once (plan 0006, which replaced the restart notes asked for at first).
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

## Seen on 2026-12-29 (pictures from `CB_OPTIONS_TOUR`, hidden run on the Ally)

- Returns HD: PC OPTIONS and its four pages, every word and value inside its place, no empty row on MORE.
- Tropical Freeze: four planks in a level, six on the map with room above BACK, and the four pages.
- The title's logo behind Returns HD's pictures belongs to the tour only: a player opens Options from the Start Game
  screen or the pause menu, where the logo is gone.
- Open for the user's look, kept in the state table (S003, S004, S005): both games' pages with a real controller.

## Progress

- [x] Returns HD: every option reachable, on by default
- [x] Tropical Freeze: every option reachable, on by default
- [x] Every option at once: plan 0006
- [x] Button pictures: `core/runtime/button_pictures.c` knows both games' button textures and draws the `port-assets` Xbox or
  PlayStation set into them, each place with the button its action is bound to. `controls.button_pictures` is Auto (the
  connected pad), Xbox, PlayStation or Nintendo (the games' own) and changes them at once. Seen in both games, hidden run,
  2026-12-30. The few pictures with no counterpart (SL, SR, the wiggled stick, the "/" and "+" between two buttons) stay the
  games' own, as do all of them with a keyboard.
- [x] The right set for each pad: Xbox 360, Xbox Series and Steam Input pads get Xbox, DualShock 4 and DualSense PlayStation, a
  Switch Pro pad the games' own (SDL's own test pads inside one program, 2026-12-30)
- [x] Released as 1.0.12.2 and, with the button pictures, 1.0.12.3 and 1.0.12.4 on 2026-12-30; installed on the PC and the Ally
