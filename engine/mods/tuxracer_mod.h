/*
 * Tux Racer Modern - mod overlay API
 *
 * The upstream game sources in src/ stay as close to the original as possible.
 * Everything *we* add lives in mods/ and attaches to the core through a small
 * number of documented hook points (grep for "[MOD HOOK]" in src/).
 *
 * To write a mod:
 *   1. create mods/my_mod.c
 *   2. fill in a static const tuxracer_mod_t
 *   3. register it with TUXRACER_REGISTER_MOD( my_mod )
 *   4. rebuild - it is picked up automatically (mods/*.c is globbed by CMake)
 *
 * All callbacks are optional; leave a field NULL if you do not need it.
 *
 * This file is part of Tux Racer Modern and is licensed under the GNU GPL v2,
 * like the rest of the game.
 */
#ifndef TUXRACER_MOD_H
#define TUXRACER_MOD_H

#include <tcl.h>

/* Game modes, mirrored from tuxracer.h's game_mode_t so mods do not have to
   include the whole game header (and pull in GL/SDL just to read a mode). */
typedef enum {
    TUXRACER_MODE_SPLASH = 0,
    TUXRACER_MODE_START,
    TUXRACER_MODE_INTRO,
    TUXRACER_MODE_RACING,
    TUXRACER_MODE_GAME_OVER,
    TUXRACER_MODE_PAUSED,
    TUXRACER_MODE_RESET,
    TUXRACER_MODE_COUNT
} tuxracer_mod_mode_t;

typedef struct tuxracer_mod {
    const char *name;        /* short id, e.g. "example"           */
    const char *version;     /* e.g. "0.1"                         */
    const char *description; /* one line, shown by tux_mod_list    */

    /* Called once at startup, after the Tcl interpreter and all game data are
       initialised but before the first frame. Register Tcl commands here. */
    void (*init)( Tcl_Interp *ip );

    /* Called once during shutdown / cleanup. */
    void (*shutdown)( void );

    /* Called every frame with the elapsed time in seconds. */
    void (*frame)( double time_step );

    /* Called whenever the game changes mode (menus -> race, race -> pause...). */
    void (*mode_changed)( tuxracer_mod_mode_t new_mode );
} tuxracer_mod_t;

/* --- used by the registry (mods/mods.c) --------------------------------- */

/* Call from a mod file to publish it. Expands to a constructor function, which
   works with GCC/Clang on every platform this project supports (Linux, macOS,
   MinGW/MSYS2). MSVC users must list their mod in mods/mods.c instead. */
#define TUXRACER_REGISTER_MOD( mod_var )                                     \
    static void tuxracer_mod_register_##mod_var( void ) __attribute__(       \
        ( constructor ) );                                                   \
    static void tuxracer_mod_register_##mod_var( void )                      \
    {                                                                       \
        tuxracer_mod_register( &( mod_var ) );                              \
    }

/* --- used by the core game (src/) --------------------------------------- */

void tuxracer_mod_register( const tuxracer_mod_t *mod );

/* Entry points called from the "[MOD HOOK]" sites in src/. */
void tuxracer_mods_init( Tcl_Interp *ip );
void tuxracer_mods_shutdown( void );
void tuxracer_mods_frame( double time_step );
void tuxracer_mods_mode_changed( int new_mode );

/* Introspection, also exposed to Tcl as tux_mod_list. */
int tuxracer_mods_count( void );
const tuxracer_mod_t *tuxracer_mods_get( int index );

#endif /* TUXRACER_MOD_H */
