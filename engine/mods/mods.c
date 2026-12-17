/*
 * Tux Racer Modern - mod registry and hook dispatch
 *
 * Deliberately tiny and dependency-free: it only needs Tcl (for the interp
 * type) and stdio. Everything the game itself does stays in src/.
 */
#include <stdio.h>
#include <string.h>

#include "tuxracer_mod.h"

#define TUXRACER_MAX_MODS 32

static const tuxracer_mod_t *mod_list[TUXRACER_MAX_MODS];
static int mod_count = 0;
static int initialized = 0;

void tuxracer_mod_register( const tuxracer_mod_t *mod )
{
    if ( mod == NULL ) {
        return;
    }

    if ( mod_count >= TUXRACER_MAX_MODS ) {
        fprintf( stderr, "*** tuxracer mods: too many mods (max %d), '%s' ignored\n",
                 TUXRACER_MAX_MODS, mod->name ? mod->name : "(unnamed)" );
        return;
    }

    mod_list[mod_count++] = mod;
}

int tuxracer_mods_count( void )
{
    return mod_count;
}

const tuxracer_mod_t *tuxracer_mods_get( int index )
{
    if ( index < 0 || index >= mod_count ) {
        return NULL;
    }
    return mod_list[index];
}

/* --- Tcl command: tux_mod_list ----------------------------------------- */

static int tux_mod_list_cb( ClientData cd, Tcl_Interp *ip, int argc,
                            Tcl_Obj *const argv[] )
{
    Tcl_Obj *result = Tcl_NewListObj( 0, NULL );
    int i;

    for ( i = 0; i < mod_count; i++ ) {
        Tcl_Obj *item = Tcl_NewListObj( 0, NULL );

        Tcl_ListObjAppendElement( ip, item,
            Tcl_NewStringObj( mod_list[i]->name ? mod_list[i]->name : "?", -1 ) );
        Tcl_ListObjAppendElement( ip, item,
            Tcl_NewStringObj( mod_list[i]->version ? mod_list[i]->version : "-", -1 ) );
        Tcl_ListObjAppendElement( ip, item,
            Tcl_NewStringObj( mod_list[i]->description ? mod_list[i]->description : "", -1 ) );

        Tcl_ListObjAppendElement( ip, result, item );
    }

    Tcl_SetObjResult( ip, result );
    return TCL_OK;
}

/* --- hook dispatch ----------------------------------------------------- */

void tuxracer_mods_init( Tcl_Interp *ip )
{
    int i;

    if ( initialized ) {
        return;
    }
    initialized = 1;

    if ( ip != NULL ) {
        Tcl_CreateObjCommand( ip, "tux_mod_list", tux_mod_list_cb, 0, 0 );
    }

    if ( mod_count == 0 ) {
        fprintf( stderr, "tuxracer mods: none loaded\n" );
        return;
    }

    for ( i = 0; i < mod_count; i++ ) {
        fprintf( stderr, "tuxracer mods: loaded '%s' %s%s%s\n",
                 mod_list[i]->name ? mod_list[i]->name : "?",
                 mod_list[i]->version ? mod_list[i]->version : "",
                 mod_list[i]->description ? " - " : "",
                 mod_list[i]->description ? mod_list[i]->description : "" );

        if ( mod_list[i]->init ) {
            mod_list[i]->init( ip );
        }
    }
}

void tuxracer_mods_shutdown( void )
{
    int i;

    for ( i = mod_count - 1; i >= 0; i-- ) {
        if ( mod_list[i]->shutdown ) {
            mod_list[i]->shutdown();
        }
    }
    initialized = 0;
}

void tuxracer_mods_frame( double time_step )
{
    int i;

    for ( i = 0; i < mod_count; i++ ) {
        if ( mod_list[i]->frame ) {
            mod_list[i]->frame( time_step );
        }
    }
}

void tuxracer_mods_mode_changed( int new_mode )
{
    int i;

    for ( i = 0; i < mod_count; i++ ) {
        if ( mod_list[i]->mode_changed ) {
            mod_list[i]->mode_changed( (tuxracer_mod_mode_t) new_mode );
        }
    }
}
