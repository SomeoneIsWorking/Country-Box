---
id: 0017
title: Funky Kong as player 1 in Returns HD, in Donkey Kong's place
status: planned
created: 2027-01-02
---

Asked for by the user on 2027-01-02 (Fedora), as the immediate next work: Funky being only a second Kong, player 2 or the partner Donkey
Kong carries, makes little sense. He is to be playable as the first Kong, as in Tropical Freeze's Funky Mode.

## Where it stands

- Plan 0009 put him in Returns HD as a body over Dixie: his joints follow hers, his second jump is her hair spin, and the game and the save
  file take him for Dixie. None of that exists for Donkey Kong.
- His model and board are read from the player's Tropical Freeze (`dktf_funky_data.c`) and drawn by `dkcr_funky_model.c`.

## To find out first

- Donkey Kong's joints and rest pose, and whether the following of a skeleton in `dkcr_dixie.c` can serve any Kong instead of Dixie alone.
- How player 1's Kong is set, and where a choice for player 1 fits on the character screen and the island map, with one player too.
- Which of Donkey Kong's moves he keeps, and whether the second jump, the glide and the board on spikes can run on player 1.
- What a second Kong does beside him.

## Progress

- [ ] His body in Donkey Kong's place
- [ ] His moves as player 1
- [ ] Choosing him for player 1, his head and name
