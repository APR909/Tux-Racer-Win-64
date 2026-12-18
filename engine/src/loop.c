/* 
 * Tux Racer 
 * Copyright (C) 1999-2001 Jasmin F. Patry
 * 
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 * 
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * 
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
 */

#include "tuxracer.h"
#include "loop.h"
#include "ui_mgr.h"
#include "performance_stats.h"

/* [MOD HOOK] mod overlay API - see mods/tuxracer_mod.h and docs/MODDING.md */
#include "tuxracer_mod.h"

#if defined( HAVE_SDL )
#   include "SDL.h"
#endif /* defined( HAVE_SDL ) */


/*
 * Types
 */

typedef struct {
    mode_init_func_ptr_t init_func;
    mode_loop_func_ptr_t loop_func;
    mode_term_func_ptr_t term_func;
} mode_funcs_t;


/*
 * Static Variables
 */

static scalar_t clock_time;
static mode_funcs_t mode_funcs[ NUM_GAME_MODES ] = 
{ 
    { NULL, NULL, NULL },   /* SPLASH */
    { NULL, NULL, NULL },   /* START */
    { NULL, NULL, NULL },   /* INTRO */
    { NULL, NULL, NULL },   /* RACING */
    { NULL, NULL, NULL },   /* GAME_OVER */
    { NULL, NULL, NULL },   /* PAUSED */
    { NULL, NULL, NULL }    /* RESET */
};

static game_mode_t new_mode = NO_MODE;

static perf_stats_t perf_frames;
static bool_t perf_reported = False;
static const char *perf_mode_name(game_mode_t mode)
{
    static const char *const names[] = {"splash", "main_menu", "event_select",
        "race_select", "loading", "intro", "racing", "game_over", "paused", "reset", "credits"};
    return mode >= 0 && mode < NUM_GAME_MODES ? names[mode] : "none";
}
static void perf_report_frames(game_mode_t mode)
{
    if (getparam_write_diagnostic_log() && perf_frames.frames && !perf_reported) {
        fprintf(stderr, "PERF frames mode=%s count=%u avg_wall_ms=%.2f max_wall_ms=%.2f over_50ms=%u\n",
                perf_mode_name(mode), perf_frames.frames,
                perf_frames.total_ms/perf_frames.frames, perf_frames.max_ms, perf_frames.slow);
        perf_reported = True;
    }
}


/*
 * Function definitions
 */

void register_loop_funcs( game_mode_t mode, 
			  mode_init_func_ptr_t init_func,
			  mode_loop_func_ptr_t loop_func,
			  mode_term_func_ptr_t term_func )
{
    check_assertion( mode >= 0 && mode < NUM_GAME_MODES,
		     "invalid game mode" );
    mode_funcs[ mode ].init_func = init_func;
    mode_funcs[ mode ].loop_func = loop_func;
    mode_funcs[ mode ].term_func = term_func;
}

scalar_t get_clock_time()
{
#if defined( HAVE_GETTIMEOFDAY )

    struct timeval tv;
    gettimeofday( &tv, NULL );

    return (scalar_t) tv.tv_sec + (scalar_t) tv.tv_usec * 1.e-6;

#elif defined( HAVE_SDL ) 

    return SDL_GetTicks() * 1.e-3;

#else

#   error "We have no way to determine the time on this system."

#endif /* defined( HAVE_GETTIMEOFDAY ) */
} 

void reset_time_step_clock()
{
    clock_time = get_clock_time( );
} 

static scalar_t calc_time_step()
{
    scalar_t cur_time, time_step;

    cur_time = get_clock_time( );
    time_step = cur_time - clock_time;
    if (time_step < EPS ) {
        time_step = EPS;
    }  
    clock_time = cur_time;
    return time_step;
} 

void set_game_mode( game_mode_t mode ) 
{
    new_mode = mode;
}

/* This is the main loop of the game.  It dispatches into the loop
   functions of the various game modes.  */
void main_loop()
{
    double perf_frame_start = 0;
    if ( getparam_capture_mouse() ) {
	int w = getparam_x_resolution();
	int h = getparam_y_resolution();
	point2d_t pos;

	pos = ui_get_mouse_position();

	/* Flip y coordinates */
	pos.y = h - pos.y;

	if ( pos.x < 0 ) {
	    pos.x = 0;
	}
	if ( pos.x > w-1 ) {
	    pos.x = w-1;
	}
	if ( pos.y < 0 ) {
	    pos.y = 0;
	}
	if ( pos.y > h-1 ) {
	    pos.y = h-1;
	}

	winsys_warp_pointer( pos.x, pos.y );
    }

    if ( g_game.mode != new_mode ) {
        perf_report_frames(g_game.mode);
        memset(&perf_frames, 0, sizeof(perf_frames));
        perf_reported = False;

	if ( g_game.mode >= 0 && 
	     mode_funcs[ g_game.mode ].term_func != NULL ) 
	{
	    ( mode_funcs[ g_game.mode ].term_func )( );
	}

	g_game.prev_mode = g_game.mode;

	g_game.mode = new_mode;

	/* [MOD HOOK] notify mods of the mode switch (menu -> race, pause, ...) */
	tuxracer_mods_mode_changed( (int) g_game.mode );
	
	if ( mode_funcs[ g_game.mode ].init_func != NULL ) {
            double init_started = getparam_write_diagnostic_log() ? get_clock_time() : 0;
	    ( mode_funcs[ g_game.mode ].init_func )( );
            if (getparam_write_diagnostic_log())
                fprintf(stderr, "PERF mode_init mode=%s wall_ms=%.1f\n",
                        perf_mode_name(g_game.mode), (get_clock_time()-init_started)*1000.0);

	    /* Reset time step clock so that there isn't a sudden
	       jump when we start the new mode */
            reset_time_step_clock();
	}
    }

    g_game.time_step = calc_time_step();
    g_game.secs_since_start += g_game.time_step;

    if (getparam_write_diagnostic_log() && !perf_reported) perf_frame_start = get_clock_time();

    /* [MOD HOOK] per-frame callback, before the current mode's own logic */
    tuxracer_mods_frame( g_game.time_step );

    if ( mode_funcs[ g_game.mode ].loop_func != NULL ) {
	( mode_funcs[ g_game.mode ].loop_func )( g_game.time_step );
    }
    if (getparam_write_diagnostic_log() && !perf_reported) {
        perf_stats_add(&perf_frames, get_clock_time() - perf_frame_start);
        if (perf_frames.frames == PERF_SAMPLE_LIMIT) perf_report_frames(g_game.mode);
    }
}


/*---------------------------------------------------------------------------*/
/*! 
  Returns true iff a mode change will occur the next time main_loop() runs.

  \author  jfpatry
*/
bool_t is_mode_change_pending()
{
    return g_game.mode != new_mode;
}
