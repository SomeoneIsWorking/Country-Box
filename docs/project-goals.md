# Project goals

The fork SomeoneIsWorking/Country-Box of zWalt01/Country-Box: Donkey Kong Country Returns HD and Tropical Freeze,
running natively on Linux and Windows from the player's own copy.

## G001 Both games play from the player's own package

- Success: the launcher takes an NSP or XCI and reads it in place; nothing is extracted.
- Constraint: no game files, keys or disassembler output in git.

## G002 The port's options are part of each game

- Success: a player with only a controller changes every option of the port from the game's own pause or Options menu, in
  the game's own look, with the button pictures of the controller in hand.
- Success: the launcher and the game change the same settings, and each option says whether it needs a restart.
- Non-goal: a second overlay menu that is not part of the game's own menus.
