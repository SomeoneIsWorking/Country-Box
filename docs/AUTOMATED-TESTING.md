# Warp and level measurement — Returns HD

A level can be loaded in place of the first one the map launches and measured in **milliseconds** (frame time and CPU per thread). Nothing here presses buttons or walks a level by script.

## Parts

| Part | What it does |
|---|---|
| `core/runtime/dkcr_tools.c` | Warp, level table, launch mode and per-level measurement (`CB_*` variables) |
| `core/runtime/rt_base.c` `rt_entry_hook_set` | Hooks at the entry of lifted functions (`FN_ENTER`); the hook can return through the function |
| `core/runtime/options_tour.c` | `CB_OPTIONS_TOUR=<folder>`: opens every page of PC OPTIONS from the title through the functions a button reaches, waits until each is up and still, saves its picture there and ends |

## How the game starts a level (*measured* on the code of `main`, v0)

The island map stores the target world's name hash in the game state; the scene loader then reads it, looks up the level and loads it after DK's barrel transition. The warp rewrites those two world ids at the entry of the scene loader, so the rest of the loading is the game's own path. The game's level table has 83 entries (`CB_WARP=list` prints it).

## Super Guide: the game plays itself

The game's Super Guide restart mode makes the level start with Super Kong, which runs through it using the game's own recording. `CB_LAUNCH_MODE=superguide` changes the mode the map launches the level with (also `timeattack` = 6 and `replay` = 7). *Measured* on 1-3: Super Kong finishes the level in ~120 s and the game shows LEVEL CLEAR.

## Measurement (per level, in ms)

- **Start**: first frame of 30 in a row in which the game clock advances ; during loading it does not advance (*measured*). Loading = from the warp to that frame.
- **End**: the LEVEL CLEAR / WORLD CLEAR summary screen (hooked), the state moves to another world (a boss may return to the map without a summary), or the `--seconds` limit. Measurement stops at LEVEL CLEAR; the capture `end.png` (`CB_END_SHOT`) shows the final screen. The game clock is **not** a valid end: it stops during the Mugly fight (*measured*), and during cutscenes.
- **Frame**: interval between presentations; mean, p50, p95, p99, max., frames > 16.9 and > 33.4 ms.
- **CPU**: ms of CPU per frame for each thread (`/proc/self/task`, utime+stime) and their sum. The game's threads are named `g<handle> p<priority>`; `guest-main` is the `nnMain` thread.
- **Replication / GPU / waits**: from the `MP4_TRACE=perf` lines inside the measured window.

Hooks have a per-address filter: `FN_ENTER` reads one byte of `g_fnhook` (index = constant address of the function) and only calls the host where there is a hook or a break. Without the filter, an active hook cost every lifted call (*measured*: 8.2 → 9.5 ms of CPU per frame on 1-3).

## Usage

```sh
# from the build folder; the level is the first one launched from the map
CB_WARP=l03_jungle_rambi CB_LAUNCH_MODE=superguide ./country-box --seconds 400
```

Variables: `CB_WARP=<WorldID|part of the name|list>`, `CB_LAUNCH_MODE`, `CB_WARP_EXIT=0` (continue after the level), `CB_WARP_TRACE=1` (game clock every second), `CB_INVINCIBLE=1` (no effect seen: the retail build does not read `CheatsData`), `CB_ALLOW_PTRACE=1` (allows `eu-stack -p` to sample threads).

## Finding from first use

Using `eu-stack` on the busiest thread: the guest's `SleepThread` with waits ≤ 60 µs was spinning in `kernel.c sleep_ns`. A Returns HD worker thread polls with short waits non-stop: 16.4 ms of CPU out of every 16.7. Now the guest's sleep never spins (`plat_sleep_lax_ns`): CPU for level 1-3 went from 24 → 8.5 ms per frame, with the same frame times (mean 16.67, p99 ≈ 18 ms).
