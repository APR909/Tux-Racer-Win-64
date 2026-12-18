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
#include "game_type_select.h"
#include "ui_mgr.h"
#include "ui_theme.h"
#include "button.h"
#include "loop.h"
#include "render_util.h"
#include "audio.h"
#include "menu_music.h"
#include "gl_util.h"
#include "keyboard.h"
#include "multiplayer.h"
#include "ui_snow.h"
#include "joystick.h"
#include "fonts.h"
#include "options_logic.h"
#include "hier_util.h"
#include "menu_background.h"

static button_t *enter_event_btn = NULL;
static button_t *practice_btn = NULL;
static button_t *credits_btn = NULL;
static button_t *quit_btn = NULL;
static button_t *options_btn = NULL;
static button_t *music_btn = NULL, *sound_btn = NULL, *display_btn = NULL;
static button_t *resolution_btn = NULL, *options_back_btn = NULL, *menu_3d_btn = NULL, *title_motion_btn = NULL, *new_music_btn = NULL;
static button_t *snowfall_btn = NULL, *particles_btn = NULL, *menu_snow_btn = NULL;
static button_t *remaster_btn = NULL, *other_remaster_btn = NULL, *models_btn = NULL;
static bool_t options_visible = False;
static scalar_t title_elapsed = 0;
static int requested_options_view = -1;
static bool_t display_pending = False;
static bool_t pending_fullscreen;
static int pending_width, pending_height;
static char music_label[64], sound_label[64], display_label[64], resolution_label[64], menu_3d_label[64], title_motion_label[64], new_music_label[64];
static char snowfall_label[64], particles_label[64], menu_snow_label[64];
static char remaster_label[64], other_remaster_label[64], models_label[64];

/* Keep pending display settings separate from the active window's dimensions:
 * reshape() updates the active values every frame. They are saved at exit and
 * applied on the next launch, avoiding a risky OpenGL context recreation. */
void options_apply_pending_display_settings(void)
{
    if (display_pending) {
        setparam_fullscreen(pending_fullscreen);
        setparam_x_resolution(pending_width);
        setparam_y_resolution(pending_height);
    }
}

static void update_option_labels(void)
{
    snprintf(music_label, sizeof(music_label), "Music: %d%%", options_volume_percent(getparam_music_enabled() ? getparam_music_volume() : 0));
    snprintf(sound_label, sizeof(sound_label), "Sound: %d%%", options_volume_percent(getparam_sound_enabled() ? getparam_sound_volume() : 0));
    snprintf(display_label, sizeof(display_label), "Display: %s*", pending_fullscreen ? "Fullscreen" : "Windowed");
    snprintf(resolution_label, sizeof(resolution_label), "Window: %d x %d*", pending_width, pending_height);
    button_set_label(music_btn, music_label);
    button_set_label(sound_btn, sound_label);
    button_set_label(display_btn, display_label);
    button_set_label(resolution_btn, resolution_label);
    snprintf(menu_3d_label, sizeof(menu_3d_label), "3D menu: %s", getparam_menu_3d_background() ? "On" : "Off");
    button_set_label(menu_3d_btn, menu_3d_label);
    snprintf(title_motion_label, sizeof(title_motion_label), "Title motion: %s", getparam_menu_title_motion() ? "On" : "Off");
    button_set_label(title_motion_btn, title_motion_label);
    snprintf(new_music_label, sizeof(new_music_label), "New music: %s", getparam_new_race_music() ? "On" : "Off");
    button_set_label(new_music_btn, new_music_label);
    snprintf(snowfall_label, sizeof(snowfall_label), "Race snow: %s", getparam_bunny_snowfall() ? "On" : "Off");
    snprintf(particles_label, sizeof(particles_label), "Snow spray: %s", getparam_draw_particles() ? "On" : "Off");
    snprintf(menu_snow_label, sizeof(menu_snow_label), "Menu snow: %s", getparam_ui_snow() ? "On" : "Off");
    snprintf(remaster_label, sizeof(remaster_label), "Bunny remaster: %s*", getparam_bunny_hill_remaster() ? "On" : "Off");
    snprintf(other_remaster_label, sizeof(other_remaster_label), "Other maps: %s*", getparam_other_courses_remaster() ? "On" : "Off");
    snprintf(models_label, sizeof(models_label), "Models: %s*", getparam_realistic_models() ? "On" : "Off");
    button_set_label(snowfall_btn, snowfall_label);
    button_set_label(particles_btn, particles_label);
    button_set_label(menu_snow_btn, menu_snow_label);
    button_set_label(remaster_btn, remaster_label);
    button_set_label(other_remaster_btn, other_remaster_label);
    button_set_label(models_btn, models_label);
}

static void show_options(bool_t visible)
{
    button_t *main_buttons[] = {enter_event_btn, practice_btn, options_btn, credits_btn, quit_btn};
    button_t *option_buttons[] = {music_btn, sound_btn, display_btn, resolution_btn, menu_3d_btn, title_motion_btn, new_music_btn,
                                   snowfall_btn, particles_btn, menu_snow_btn,
                                   remaster_btn, other_remaster_btn, models_btn, options_back_btn};
    unsigned int i;
    options_visible = visible;
    if (visible) {
        if (!display_pending) {
            pending_fullscreen = getparam_fullscreen();
            pending_width = getparam_x_resolution();
            pending_height = getparam_y_resolution();
        }
        update_option_labels();
    }
    for (i = 0; i < sizeof(main_buttons)/sizeof(main_buttons[0]); ++i)
        button_set_visible(main_buttons[i], !visible);
    for (i = 0; i < sizeof(option_buttons)/sizeof(option_buttons[0]); ++i)
        button_set_visible(option_buttons[i], visible);
    ui_set_dirty();
}

static void options_click_cb(button_t *button, void *userdata) { (void)button; (void)userdata; requested_options_view = 1; ui_set_dirty(); }
static void options_back_cb(button_t *button, void *userdata) { (void)button; (void)userdata; requested_options_view = 0; ui_set_dirty(); }
static void music_click_cb(button_t *button, void *userdata)
{
    (void)button; (void)userdata;
    setparam_music_volume(options_next_volume(getparam_music_enabled() ? getparam_music_volume() : 0));
    setparam_music_enabled(True);
    if (!is_music_playing()) play_menu_music();
    update_option_labels();
}
static void sound_click_cb(button_t *button, void *userdata)
{
    (void)button; (void)userdata;
    setparam_sound_volume(options_next_volume(getparam_sound_enabled() ? getparam_sound_volume() : 0));
    setparam_sound_enabled(True);
    update_option_labels();
}
static void display_click_cb(button_t *button, void *userdata)
{
    (void)button; (void)userdata;
    pending_fullscreen = !pending_fullscreen;
    display_pending = True;
    update_option_labels();
}
static void resolution_click_cb(button_t *button, void *userdata)
{
    (void)button; (void)userdata;
    options_next_resolution(&pending_width, &pending_height);
    display_pending = True;
    update_option_labels();
}



static void menu_3d_click_cb(button_t *button, void *userdata)
{
    (void)button; (void)userdata;
    setparam_menu_3d_background(!getparam_menu_3d_background());
    update_option_labels();
}
static void title_motion_click_cb(button_t *button, void *userdata)
{
    (void)button; (void)userdata;
    setparam_menu_title_motion(!getparam_menu_title_motion());
    update_option_labels();
}
static void new_music_click_cb(button_t *button, void *userdata)
{
    (void)button; (void)userdata;
    setparam_new_race_music(!getparam_new_race_music());
    play_menu_music();
    update_option_labels();
}
static void snowfall_click_cb(button_t *button, void *userdata)
{
    (void)button; (void)userdata;
    setparam_bunny_snowfall(!getparam_bunny_snowfall());
    update_option_labels();
}
static void particles_click_cb(button_t *button, void *userdata)
{
    (void)button; (void)userdata;
    setparam_draw_particles(!getparam_draw_particles());
    update_option_labels();
}
static void menu_snow_click_cb(button_t *button, void *userdata)
{
    (void)button; (void)userdata;
    setparam_ui_snow(!getparam_ui_snow());
    update_option_labels();
}
static void remaster_click_cb(button_t *button, void *userdata)
{
    (void)button; (void)userdata;
    setparam_bunny_hill_remaster(!getparam_bunny_hill_remaster());
    update_option_labels();
}
static void other_remaster_click_cb(button_t *button, void *userdata)
{
    (void)button; (void)userdata;
    setparam_other_courses_remaster(!getparam_other_courses_remaster());
    update_option_labels();
}
static void models_click_cb(button_t *button, void *userdata)
{
    (void)button; (void)userdata;
    setparam_realistic_models(!getparam_realistic_models());
    update_option_labels();
}

void enter_event_click_cb( button_t* button, void *userdata )
{
    check_assertion( userdata == NULL, "userdata is not null" );

    g_game.current_event = NULL;
    g_game.current_cup = NULL;
    g_game.current_race = -1;
    g_game.practicing = False;

    set_game_mode( EVENT_SELECT );

    ui_set_dirty();
}

void practice_click_cb( button_t *button, void *userdata )
{
    check_assertion( userdata == NULL, "userdata is not null" );

    g_game.current_event = NULL;
    g_game.current_cup = NULL;
    g_game.current_race = -1;
    g_game.practicing = True;

    set_game_mode( RACE_SELECT );

    ui_set_dirty();
}

void credits_click_cb( button_t *button, void *userdata )
{
    check_assertion( userdata == NULL, "userdata is not null" );

    set_game_mode( CREDITS );

    ui_set_dirty();
}

void quit_click_cb( button_t *button, void *userdata )
{
    check_assertion( userdata == NULL, "userdata is not null" );

    winsys_exit( 0 );
}

static void set_widget_positions()
{
    button_t **main_buttons[] = { &enter_event_btn, &practice_btn, &options_btn,
                                  &credits_btn, &quit_btn };
    button_t ***button_list = main_buttons;
    int w = getparam_x_resolution();
    int h = getparam_y_resolution();
    int box_height;
    int box_max_y;
    int top_y;
    int bottom_y;
    int num_buttons = 5;
    int i;
    int tot_button_height = 0;
    int button_sep =0;
    int cur_y_pos;

    box_height = 230;
    box_max_y = h - 128;

    bottom_y = 0.4*h - box_height/2;

    if ( bottom_y + box_height > box_max_y ) {
	bottom_y = box_max_y - box_height;
    }

    top_y = bottom_y + box_height;

    if (options_visible) {
        button_t *game[] = {music_btn, sound_btn, display_btn, resolution_btn, menu_3d_btn, title_motion_btn, new_music_btn};
        button_t *effects[] = {snowfall_btn, particles_btn, menu_snow_btn, remaster_btn, other_remaster_btn, models_btn};
        int left_x = (w - 512) / 2;
        for (i = 0; i < 7; ++i)
            button_set_position(game[i], make_point2d(left_x, top_y - 32 - 33*i));
        for (i = 0; i < 6; ++i)
            button_set_position(effects[i], make_point2d(left_x + 262, top_y - 32 - 33*i));
        button_set_position(options_back_btn, make_point2d((w - 250)/2.0, top_y - 32 - 33*7));
        return;
    }

    for (i=0; i<num_buttons; i++) {
	tot_button_height += button_get_height( *button_list[i] );
    }

    if ( num_buttons > 1 ) {
	button_sep = ( top_y - bottom_y - tot_button_height ) / 
	    ( num_buttons - 1 );
	button_sep = max( 0, button_sep );
    }

    cur_y_pos = top_y;
    for (i=0; i<num_buttons; i++) {
	cur_y_pos -= button_get_height( *button_list[i] );
	button_set_position( 
	    *button_list[i],
	    make_point2d( w/2.0 - button_get_width( *button_list[i] )/2.0,
			  cur_y_pos ) );
	cur_y_pos -= button_sep;
    }
}

static void game_type_select_init(void)
{
    point2d_t dummy_pos = {0, 0};

    winsys_set_display_func( main_loop );
    winsys_set_idle_func( main_loop );
    winsys_set_reshape_func( reshape );
    winsys_set_mouse_func( ui_event_mouse_func );
    winsys_set_motion_func( ui_event_motion_func );
    winsys_set_passive_motion_func( ui_event_motion_func );

    enter_event_btn = button_create( dummy_pos,
				     300, 40, 
				     "button_label", 
				     "Enter an event" );
    button_set_hilit_font_binding( enter_event_btn, "button_label_hilit" );
    button_set_visible( enter_event_btn, True );
    button_set_click_event_cb( enter_event_btn, enter_event_click_cb, NULL );

    practice_btn = button_create( dummy_pos,
				  300, 40,
				  "button_label",
				  "Practice" );
    button_set_hilit_font_binding( practice_btn, "button_label_hilit" );
    button_set_visible( practice_btn, True );
    button_set_click_event_cb( practice_btn, practice_click_cb, NULL );

    credits_btn = button_create( dummy_pos,
				  300, 40,
				  "button_label",
				  "Credits" );
    button_set_hilit_font_binding( credits_btn, "button_label_hilit" );
    button_set_visible( credits_btn, True );
    button_set_click_event_cb( credits_btn, credits_click_cb, NULL );

    quit_btn = button_create( dummy_pos,
			      300, 40,
			      "button_label",
			      "Quit" );
    button_set_hilit_font_binding( quit_btn, "button_label_hilit" );
    button_set_visible( quit_btn, True );
    button_set_click_event_cb( quit_btn, quit_click_cb, NULL );

    options_btn = button_create(dummy_pos, 300, 40, "button_label", "Options");
    music_btn = button_create(dummy_pos, 250, 32, "options_label", music_label);
    sound_btn = button_create(dummy_pos, 250, 32, "options_label", sound_label);
    display_btn = button_create(dummy_pos, 250, 32, "options_label", display_label);
    resolution_btn = button_create(dummy_pos, 250, 32, "options_label", resolution_label);
    menu_3d_btn = button_create(dummy_pos, 250, 32, "options_label", menu_3d_label);
    title_motion_btn = button_create(dummy_pos, 250, 32, "options_label", title_motion_label);
    new_music_btn = button_create(dummy_pos, 250, 32, "options_label", new_music_label);
    snowfall_btn = button_create(dummy_pos, 250, 32, "options_label", snowfall_label);
    particles_btn = button_create(dummy_pos, 250, 32, "options_label", particles_label);
    menu_snow_btn = button_create(dummy_pos, 250, 32, "options_label", menu_snow_label);
    remaster_btn = button_create(dummy_pos, 250, 32, "options_label", remaster_label);
    other_remaster_btn = button_create(dummy_pos, 250, 32, "options_label", other_remaster_label);
    models_btn = button_create(dummy_pos, 250, 32, "options_label", models_label);
    options_back_btn = button_create(dummy_pos, 250, 32, "options_label", "Back");
    {
        button_t *all[] = {music_btn, sound_btn, display_btn, resolution_btn, menu_3d_btn, title_motion_btn, new_music_btn,
                           snowfall_btn, particles_btn, menu_snow_btn, remaster_btn, other_remaster_btn, models_btn, options_back_btn};
        unsigned int i;
        for (i = 0; i < sizeof(all)/sizeof(all[0]); ++i)
            button_set_hilit_font_binding(all[i], "options_label_hilit");
    }
    button_set_hilit_font_binding(options_btn, "button_label_hilit");
    button_set_click_event_cb(options_btn, options_click_cb, NULL);
    button_set_click_event_cb(music_btn, music_click_cb, NULL);
    button_set_click_event_cb(sound_btn, sound_click_cb, NULL);
    button_set_click_event_cb(display_btn, display_click_cb, NULL);
    button_set_click_event_cb(resolution_btn, resolution_click_cb, NULL);
    button_set_click_event_cb(menu_3d_btn, menu_3d_click_cb, NULL);
    button_set_click_event_cb(title_motion_btn, title_motion_click_cb, NULL);
    button_set_click_event_cb(new_music_btn, new_music_click_cb, NULL);
    button_set_click_event_cb(snowfall_btn, snowfall_click_cb, NULL);
    button_set_click_event_cb(particles_btn, particles_click_cb, NULL);
    button_set_click_event_cb(menu_snow_btn, menu_snow_click_cb, NULL);
    button_set_click_event_cb(remaster_btn, remaster_click_cb, NULL);
    button_set_click_event_cb(other_remaster_btn, other_remaster_click_cb, NULL);
    button_set_click_event_cb(models_btn, models_click_cb, NULL);
    button_set_click_event_cb(options_back_btn, options_back_cb, NULL);
    show_options(False);
    menu_background_enter_main(g_game.prev_mode == SPLASH);
    title_elapsed = 0;

    play_menu_music();
}

static void game_type_select_loop( scalar_t time_step )
{
    static bool_t spheres_preloaded = False;
    if (requested_options_view >= 0) {
        show_options(requested_options_view ? True : False);
        requested_options_view = -1;
    }
    check_gl_error();

    update_audio();

    set_gl_options( GUI );

    clear_rendering_context();

    set_widget_positions();

    menu_background_draw(time_step);
    set_gl_options(GUI);
    ui_setup_display();

    if (getparam_ui_snow()) {
	update_ui_snow( time_step, False );
	draw_ui_snow();
    }

    if (time_step > 0) title_elapsed += min(time_step, 0.1);
    ui_draw_main_menu_decorations(title_elapsed, getparam_menu_title_motion(), !options_visible);

    ui_draw();

    if (options_visible) {
        font_t *font;
        if (get_font_binding("race_requirements", &font)) {
            int w = getparam_x_resolution();
            int h = getparam_y_resolution();
            int top_y = min((int)(0.4*h - 115) + 230, h - 128);
            bind_font_texture(font);
            glPushMatrix();
            glTranslatef((w - 512)/2.0, top_y + 8, 0);
            draw_string(font, "Game");
            glPopMatrix();
            glPushMatrix();
            glTranslatef((w - 512)/2.0 + 262, top_y + 8, 0);
            draw_string(font, "Snow and effects");
            glPopMatrix();
            glPushMatrix();
            glTranslatef(w/2.0 - 160, 20, 0);
            draw_string(font, getparam_no_audio() ?
                "Audio disabled in config. * Restart required" :
                "* Restart required for marked changes");
            glPopMatrix();
        }
    }

    reshape( getparam_x_resolution(), getparam_y_resolution() );

    winsys_swap_buffers();
    menu_background_prepare();

    /* Show the menu first, then prepare Tux's display lists once while the
       existing GL context is current. No track or game state is changed. */
    if (!spheres_preloaded) {
        double started = getparam_write_diagnostic_log() ? get_clock_time() : 0;
        spheres_preloaded = True;
        preload_tux_sphere_lists();
        if (getparam_write_diagnostic_log())
            fprintf(stderr, "PERF tux_preload wall_ms=%.1f\n", (get_clock_time() - started)*1000.0);
    }
}

static void game_type_select_term(void)
{
    button_delete(options_btn); options_btn = NULL;
    button_delete(music_btn); music_btn = NULL;
    button_delete(sound_btn); sound_btn = NULL;
    button_delete(display_btn); display_btn = NULL;
    button_delete(resolution_btn); resolution_btn = NULL;
    button_delete(menu_3d_btn); menu_3d_btn = NULL;
    button_delete(title_motion_btn); title_motion_btn = NULL;
    button_delete(new_music_btn); new_music_btn = NULL;
    button_delete(options_back_btn); options_back_btn = NULL;
    button_delete(snowfall_btn); snowfall_btn = NULL;
    button_delete(particles_btn); particles_btn = NULL;
    button_delete(menu_snow_btn); menu_snow_btn = NULL;
    button_delete(remaster_btn); remaster_btn = NULL;
    button_delete(other_remaster_btn); other_remaster_btn = NULL;
    button_delete(models_btn); models_btn = NULL;
    options_visible = False;
    requested_options_view = -1;
    button_delete( enter_event_btn );
    enter_event_btn = NULL;

    button_delete( practice_btn );
    practice_btn = NULL;

    button_delete( credits_btn );
    credits_btn = NULL;

    button_delete( quit_btn );
    quit_btn = NULL;
}

START_KEYBOARD_CB( game_type_select_cb )
{
    if (release) return;
    if (options_visible) {
        if (!special) {
            switch (tolower((unsigned char)key)) {
            case 27: case 'b': requested_options_view = 0; break;
            case 'm': music_click_cb(NULL, NULL); break;
            case 's': sound_click_cb(NULL, NULL); break;
            case 'd': display_click_cb(NULL, NULL); break;
            case 'r': resolution_click_cb(NULL, NULL); break;
            case 'f': snowfall_click_cb(NULL, NULL); break;
            case 'p': particles_click_cb(NULL, NULL); break;
            case 'u': menu_snow_click_cb(NULL, NULL); break;
            case 'h': remaster_click_cb(NULL, NULL); break;
            case 't': models_click_cb(NULL, NULL); break;
            case 'o': other_remaster_click_cb(NULL, NULL); break;
            case 'v': menu_3d_click_cb(NULL, NULL); break;
            case 'a': title_motion_click_cb(NULL, NULL); break;
            case 'n': new_music_click_cb(NULL, NULL); break;
            }
        }
        winsys_post_redisplay();
        return;
    }

    if ( !special ) {
	key = (int) tolower( (char) key );

	switch( key ) {
	case 'q':
	case 27: /* Esc */
	    winsys_exit(0);
	    break;
	case 'e':
	case 13: /* Enter */
	    if ( enter_event_btn ) {
		button_simulate_mouse_click( enter_event_btn );
	    }
	    break;
	case 'p':
	    if ( practice_btn ) {
		button_simulate_mouse_click( practice_btn );
	    }
	    break;
	case 'o':
	    if (options_btn) button_simulate_mouse_click(options_btn);
	    break;
	case 'c':
	    if ( credits_btn ) {
		button_simulate_mouse_click( credits_btn );
	    }
	    break;
	}
    }

    winsys_post_redisplay();
}
END_KEYBOARD_CB

void game_type_select_register()
{
    int status = 0;

    status |=
	add_keymap_entry( GAME_TYPE_SELECT,
			  DEFAULT_CALLBACK, NULL, NULL, game_type_select_cb );
    register_loop_funcs( GAME_TYPE_SELECT, 
			 game_type_select_init,
			 game_type_select_loop,
			 game_type_select_term );

}


/* EOF */
