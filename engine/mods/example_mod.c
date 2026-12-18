/*
 * Tux Racer Modern - example mod
 *
 * This is a template and a live demonstration that the overlay works: it logs
 * when the game reaches a race, counts frames, and adds a Tcl command that the
 * game's own Tcl scripts (or the console) can call.
 *
 * Copy this file, rename the tuxracer_mod_t, and delete what you do not need.
 * Nothing in src/ has to change.
 */
#include <stdio.h>
#include <string.h>

#include "tuxracer_mod.h"

/* Tcl_GetVersion() writes the numbers through pointers; wrap it. */
static const char *example_tcl_version( void )
{
    static char buff[32];
    int major = 0, minor = 0, patchlevel = 0, type = 0;

    Tcl_GetVersion( &major, &minor, &patchlevel, &type );
    snprintf( buff, sizeof( buff ), "%d.%d.%d", major, minor, patchlevel );
    return buff;
}

/* Number of slow-frame warnings emitted so far. */
static int slow_frames = 0;
static int frame_counter = 0;

/* Tcl:  tux_example_status  ->  "<frames> <slow_frames>"  */
static int example_status_cb( ClientData cd, Tcl_Interp *ip, int argc,
                              Tcl_Obj *const argv[] )
{
    char buff[64];

    snprintf( buff, sizeof( buff ), "%d %d", frame_counter, slow_frames );
    Tcl_SetObjResult( ip, Tcl_NewStringObj( buff, -1 ) );
    return TCL_OK;
}

/* Tcl:  tux_example_tcl_version  ->  the interpreter's Tcl version */
static int example_tcl_version_cb( ClientData cd, Tcl_Interp *ip, int argc,
                                   Tcl_Obj *const argv[] )
{
    Tcl_SetObjResult( ip, Tcl_NewStringObj( example_tcl_version(), -1 ) );
    return TCL_OK;
}

static void example_init( Tcl_Interp *ip )
{
    fprintf( stderr, "[mod:example] init (Tcl %s)\n",
             ip ? example_tcl_version() : "unavailable" );

    if ( ip != NULL ) {
        Tcl_CreateObjCommand( ip, "tux_example_status", example_status_cb, 0, 0 );
        Tcl_CreateObjCommand( ip, "tux_example_tcl_version",
                              example_tcl_version_cb, 0, 0 );

        /* Mods may also drive the game through its own Tcl API, e.g.:
         *     Tcl_Eval( ip, "tux_load_texture ..." );
         * Everything registered by register_*_callbacks() in src/main.c is
         * available here.
         */
    }
}

static void example_shutdown( void )
{
    fprintf( stderr, "[mod:example] shutdown after %d frames (%d slow)\n",
             frame_counter, slow_frames );
}

static void example_frame( double time_step )
{
    frame_counter++;

    /* A deliberately trivial "mod behaviour": notice long frames (loading,
       level changes, stalls) and report them once in a while. */
    if ( time_step > 0.5 ) {
        slow_frames++;
        if ( slow_frames <= 5 ) {
            fprintf( stderr, "[mod:example] slow frame: %.2f s\n", time_step );
        }
    }
}

static void example_mode_changed( tuxracer_mod_mode_t new_mode )
{
    if ( new_mode == TUXRACER_MODE_RACING ) {
        fprintf( stderr, "[mod:example] race started\n" );
    }
}

static const tuxracer_mod_t example_mod = {
    "example",
    "0.1",
    "Template mod: logs race start, counts frames, adds Tcl commands",
    example_init,
    example_shutdown,
    example_frame,
    example_mode_changed
};

TUXRACER_REGISTER_MOD( example_mod );

/*
 * Where to go next
 * ---------------
 * To touch real game state, include the core headers and call their functions
 * from a hook, e.g.:
 *
 *     #include "tuxracer.h"       // pulls in the whole game API, GL and SDL
 *     #include "game_config.h"
 *
 *     static void my_mode_changed( tuxracer_mod_mode_t mode )
 *     {
 *         if ( mode == TUXRACER_MODE_RACING ) {
 *             setparam_forward_clipping( 0 );   // example: disable clipping
 *         }
 *     }
 *
 * docs/MODDING.md lists the hook points, the build switches and the places in
 * src/ that are most useful to call into.
 */
