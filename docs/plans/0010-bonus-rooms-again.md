---
id: 0010
title: A lost bonus room can be entered again
status: done
created: 2026-12-30
---

Asked for by the user on 2026-12-30, while playing Returns HD: after a bonus room is lost, its entrance should work again
instead of staying shut for the rest of the try.

## Found so far (2026-12-30)

- Neither game's bonus room object closes its entrance (`dk3ds.BonusRoom`, `CBonusRoomGOC::OnAction_EnterBonusRoom` and
  `OnAction_ExitBonusRoom`): they only send script messages. The entrance is shut by the level's own script objects that listen.
- Both know whether the room's puzzle piece was won: `BonusRoom` +0x37, `CBonusRoomGOC` +0xe3 and +0xe5.

- Tropical Freeze, read from the levels' script data (all 45 levels with bonus rooms are built from one template): the entrance trigger asks a
  switch (`T.BREnterExit - C=EnterOnce_O=Alternate`) that lets the first visit in and then stays open. Many entrances also have a
  one-shot barrel whose EXPLODE relay turns the barrel and itself off. The room's own relays, timers and pickups are used up too,
  so opening the entrance alone gives a room that cannot be won or left.
- After a death the game deletes the script layers of the checkpoint's reload sets and loads them again
  (`CPlayerRespawnGOC::BeginFrameNotifyHandler`: `CGameArea::UnloadReloadSets`, then `LoadReloadSets`, which end in
  `CLayerManager` calls that take a list of layers). One reload set holds all of a level's gameplay, but the layers of a bonus room and its
  entrance are layers of their own.
- Returns HD judges a visit by the puzzle piece's message to the room (`IM13`, sent when it is taken); `BonusRoom` +0x37 also stays set
  from earlier visits.

## How it works

`gameplay.bonus_retry` (launcher, F1 menu), on by default, live. A room that was won stays shut, so its reward comes once. A death
starts the whole level over and drops what was remembered.

Tropical Freeze (`dktf_bonus_rooms.c`): on entering, the script layers of the room are found: everything its messages reach, of that the
unbroken run of layers around its own, plus the layer that leads into the run with the three after it (entrance, exit barrel, system),
plus the layer of a barrel fired up to 360 frames before. After a lost visit, once the exit sequence removes its
`CPlayerActionHintGOC` (`IA04` in `AcceptScriptMsg`; the compiler inlined the handler) and no barrel of the room holds anyone, those layers alone go through `UnloadReloadSets` and `LoadReloadSets`.

Returns HD (`dkcr_bonus_rooms.c`): a level's layers hold far too much, so the room is a set of script objects: all whose messages lead to
the `BonusRoom`, and all those reach, within its own layer (the shared cameras are in another). `INCR` enters, `DECR` leaves. After a
lost visit, a second after the exit barrel let go, those objects get what `ScriptModule.ReInitLayers` gives every object after a death:
`ReInit`, the module's object lists, the messages `RNT1` and `RNT2`, component message 5. `ReInit` also puts the exit barrel back into
the room, from where the level moves it to the entrance once, at its start (by what is not known); so the room's barrels get the place
they had when the visit began.

Shown on 2026-12-31 with three lost visits in a row in `l03_mangrove_cranky` (Tropical Freeze) and `l02_beach` (Returns HD 1.1.0). Not run:
Returns HD 1.0.0, other levels, two players.
