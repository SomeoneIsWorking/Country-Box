# Project state

Current focus: S013

## Comparison baseline

The two games on the Switch, and upstream Country-Box 1.0.12.

| ID | Capability | State | Evidence or gap | Goals |
|---|---|---|---|---|
| S001 | Games read in place from NSP or XCI | verified | 1.0.12.1, both games loaded level 1-1 from the packages | G001 |
| S002 | One settings model for the launcher and the game | verified | `core/runtime/settings.c`; the launcher uses `--settings-dump` and `--settings-set` | G002 |
| S003 | Options inside Returns HD's own Options menu | partial | on by default, every option, 1.0.0 and 1.1.0; new pages not yet used with a real controller; plan 0001 | G002 |
| S004 | Options inside Tropical Freeze's own Options menu | partial | on by default, every option; new pages not yet used with a real controller; plan 0001, issue 0005 | G002 |
| S005 | Button pictures of the controller in hand | partial | Xbox and PlayStation pictures in both games, automatic or chosen; not yet seen with a real controller, none for a keyboard; plan 0001 | G002 |
| S006 | Each game starts from its own entry in the player's launcher | partial | the Ally: issue 0002; `--returns`, `--freeze` or `--title GAME` | G001 |
| S007 | Resolution follows the window (Auto) | partial | both games draw at the window's size, up to 4K, changed live; dragging a running game's window not yet seen, Returns HD 1.0.0 stays at 1080p; plan 0003 | G002 |
| S008 | Released packages | partial | Linux AppImage and tarball, 1.0.12.8 on 2026-12-31; no Windows package: it needs a Windows runner and this fork's Actions are off; docs/RELEASING.md | G001 |
| S010 | Two players: Start on a second controller joins, or L + R where Returns HD asks for it; Returns HD 1.0.0's co-op repaired | partial | joining and the repair pass their tests; two players on one enemy in 1.0.0 not seen; plans 0004, 0008, issue 0015 | G002 |
| S009 | Every option takes effect at once | verified | both games pictured after each change, hidden run on the Ally, 2026-12-30; plan 0006 | G002 |
| S011 | A lost bonus room can be entered again; infinite lives | partial | both games, three lost visits in a row in one level each; not seen on Returns HD 1.0.0 or with two players, infinite lives not seen in play; plans 0010, 0012 | G002 |
| S012 | Cranky and Funky as second Kongs in Returns HD | partial | both can be chosen and played on 1.1.0 (one level seen; Funky needs Tropical Freeze); spikes and being carried not seen; plan 0009 | G002 |
| S013 | Funky as player 1 in Returns HD, in Donkey Kong's place | missing | immediate next (the user, 2027-01-02); he is only a second Kong so far (S012); plan 0017 | G002 |
