# Modding: the `mods/` overlay

Goal: keep `src/` (1164 upstream files, GPL v2, Tux Racer 0.61 lineage) as close
to pristine as possible, and put **all our own code** in `mods/`, so that at any
time you can answer "what did we change?" with `git diff upstream` and a short
list.

```
src/     upstream game logic - untouched except 6 marked hook lines
mods/    our code: mod registry + one file per feature
docs/    MODIFICATIONS.md is the ordered log of every deviation from upstream
```

## How it fits together

```
              src/main.c   --- tuxracer_mods_init(interp)     (once, at startup)
              src/loop.c   --- tuxracer_mods_frame(dt)        (every frame)
              src/loop.c   --- tuxracer_mods_mode_changed(m)  (on game mode switch)
              src/main.c   --- tuxracer_mods_shutdown()       (on exit)
                    |
                    v
              mods/mods.c  --- registry + dispatch (32 mods max)
                    |
        +-----------+-----------+
        v                       v
  mods/example_mod.c      mods/<your_mod>.c
```

Everything under `mods/*.c` is compiled into the executable automatically
(`file(GLOB ...)` in `CMakeLists.txt`), so adding a feature never means editing
the build system.

## The hook points in `src/`

Grep for `[MOD HOOK]` — there are six hits, all one-liners in just two files:

| File | Hook | When |
|---|---|---|
| `src/main.c` | `#include "tuxracer_mod.h"` | compile time |
| `src/main.c` | `tuxracer_mods_init( g_game.tcl_interp )` | after Tcl, textures, fonts, audio and all Tcl callbacks exist; before the first frame |
| `src/main.c` | `tuxracer_mods_shutdown()` | in `cleanup()`, before config/audio/window teardown |
| `src/loop.c` | `#include "tuxracer_mod.h"` | compile time |
| `src/loop.c` | `tuxracer_mods_mode_changed( g_game.mode )` | inside `main_loop()` when the mode actually changes |
| `src/loop.c` | `tuxracer_mods_frame( g_game.time_step )` | every frame, before the current mode's own logic |

`docs/MODIFICATIONS.md` records these lines with dates, so they stay auditable.

## Writing a mod

`mods/example_mod.c` is a working template. Minimal version:

```c
#include "tuxracer_mod.h"

static void my_mode_changed( tuxracer_mod_mode_t mode )
{
    if ( mode == TUXRACER_MODE_RACING ) {
        /* the race just started - do something */
    }
}

static const tuxracer_mod_t my_mod = {
    "mymod",                 /* name       */
    "0.1",                   /* version    */
    "What it does",          /* description*/
    NULL,                    /* init       */
    NULL,                    /* shutdown   */
    NULL,                    /* frame      */
    my_mode_changed          /* mode_changed */
};

TUXRACER_REGISTER_MOD( my_mod );
```

Then rebuild. You should see, on `stderr`:

```
tuxracer mods: loaded 'mymod' 0.1 - What it does
```

Drop the file in `mods/`, and (optionally) add a line to
`docs/MODIFICATIONS.md` so the change is logged.

### Callbacks

| Field | Signature | Used for |
|---|---|---|
| `init` | `void (*)( Tcl_Interp * )` | one-time setup, registering Tcl commands |
| `shutdown` | `void (*)( void )` | release resources, flush files |
| `frame` | `void (*)( double dt )` | per-frame logic (dt in seconds) |
| `mode_changed` | `void (*)( tuxracer_mod_mode_t )` | react to menu → race → pause transitions |

Modes: `TUXRACER_MODE_SPLASH`, `_START`, `_INTRO`, `_RACING`, `_GAME_OVER`,
`_PAUSED`, `_RESET`.

### Registration caveat

`TUXRACER_REGISTER_MOD()` uses a GCC/Clang constructor, which is what the
supported toolchains (GCC on MSYS2, clang on macOS/Linux) provide. If a mod ever
has to be built with MSVC, list it explicitly in `mods/mods.c` instead.

## Two ways to reach into the game

**1. Through the game's Tcl API (safe, scriptable, hot-editable).**
The whole game is driven from Tcl (`data/*.tcl`), and `src/main.c` registers
callbacks for config, courses, textures, fonts, sounds, particles, lights, fog
and keyframes. A mod can call them:

```c
static void my_init( Tcl_Interp *ip )
{
    Tcl_Eval( ip, "tux_load_texture my_tex \"misc/my_texture.rgb\" 256 256" );
}
```

Useful commands to explore: `tux_bind_sounds`, `tux_load_sound`,
`tux_course_load` (see `register_*_callbacks()` in `src/main.c` for the full
list). Add `Tcl_CreateObjCommand()` in a mod to expose your own.

**2. Through the C API (direct, faster, no script step).**
Include the core headers and call the game directly — see `docs/CODE-MAP.md` for
what lives where:

```c
#include "tuxracer.h"      /* pulls in GL, SDL, game state and the game API */

static void my_mode_changed( tuxracer_mod_mode_t mode )
{
    if ( mode == TUXRACER_MODE_RACING ) {
        g_game.difficulty = DIFFICULTY_LEVEL_HARD;   /* example */
    }
}
```

Prefer the Tcl route for data-ish changes (courses, textures, sounds, UI text)
and the C route for physics/rendering/game-state changes.

## Debugging a mod

* Build with `-DTUXRACER_WINDOWS_CONSOLE=ON` on Windows to see `stderr`.
* `fprintf( stderr, ... )` from hooks is the quickest way to confirm ordering:
  `init` runs once, `mode_changed(RACING)` when a race starts, `frame` every
  frame, `shutdown` at exit.
* The `tux_mod_list` Tcl command returns `{name version description}` for every
  loaded mod — handy to confirm what a build actually contains.

## Turning the overlay off

```sh
cmake --preset windows-msys2 -DTUXRACER_MODS=OFF
```

The hook calls stay in `src/`, and `mods/mods.c` is still compiled (it is what
the hooks link against) — but with no mods in the registry every hook returns
immediately, so you get upstream behaviour exactly. That makes a
vanilla-behaviour comparison build always one flag away:

```sh
cmake --preset windows-msys2 -DTUXRACER_MODS=OFF
```
