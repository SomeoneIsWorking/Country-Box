---
id: 0017
title: Funky Kong as player 1 in Returns HD, in Donkey Kong's place
status: planned
created: 2027-01-02
---

Asked for by the user on 2027-01-02 (Fedora), as the immediate next work: Funky being only a second Kong, player 2 or the partner Donkey
Kong carries, makes little sense. He is to be playable as the first Kong, as in Tropical Freeze's Funky Mode.

He is to be a real character (the user, the same day): his own animations, moves and voice, not a model laid over another Kong whose
movements it follows. The port controls the whole running game, so whatever Returns HD lacks for him is built.

## Where it stands

- Plan 0009 put him in Returns HD as a body over Dixie: his joints follow hers, his second jump is her hair spin, and the game and the save
  file take him for Dixie. None of that exists for Donkey Kong.
- His model and board are read from the player's Tropical Freeze (`dktf_funky_data.c`) and drawn by `dkcr_funky_model.c`.

## To find out first

- Funky's own animations and voice in the player's Tropical Freeze: where they are, their format, and how to play them in Returns HD.
- How the game can hold a Kong of his own type: it has `kCharacterType_Funky`, but loads no level with an unknown second Kong (plan 0009).
- How player 1's Kong is set, and where a choice for player 1 fits on the character screen and the island map, with one player too.
- His moves in Tropical Freeze (second jump, glide, board on spikes, and the rest), and how each runs on player 1.
- What a second Kong does beside him.

## Progress

What makes him possible comes first, the character after it.

- [ ] Returns HD loads and runs a level with a Kong of Funky's own type
- [ ] His animations and sounds are read from Tropical Freeze and play in Returns HD
- [ ] His body with his own animations
- [ ] His own moves as player 1
- [ ] His own voice
- [ ] Choosing him for player 1, his head and name
