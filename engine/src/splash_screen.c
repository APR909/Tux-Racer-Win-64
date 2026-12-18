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
#include "audio.h"
#include "menu_music.h"
#include "keyboard.h"
#include "gl_util.h"
#include "fps.h"
#include "loop.h"
#include "render_util.h"
#include "textures.h"
#include "multiplayer.h"
#include "ui_mgr.h"
#include "ui_snow.h"
#include "ui_theme.h"
#include "menu_background.h"
#include "fonts.h"
#include "arena_intro_logic.h"

static scalar_t splash_elapsed = 0;
static scalar_t arena_intro_started = 0;
static bool_t arena_intro_skipped = False;

static bool_t arena_intro_running(void)
{
    return !arena_intro_skipped && arena_intro_active(get_clock_time() - arena_intro_started);
}

#define COORD_OFFSET_AMT -0.5
static const colour_t background_colour = { 0.48, 0.63, 0.90, 1.0 };
static char *logo_bindings[4] = { "splash_screen_tl",
				  "splash_screen_bl",
				  "splash_screen_tr",
				  "splash_screen_br" };

static void goto_next_mode()
{
    int i;
    set_game_mode( GAME_TYPE_SELECT );

    /* 
     * Free textures
     */
    for (i=0; i<sizeof(logo_bindings)/sizeof(logo_bindings[0]); i++) {
	unbind_texture( logo_bindings[i] );
    }
    flush_textures();
    winsys_post_redisplay();
}

static void splash_screen_mouse_func( int button, int state, int x, int y )
{
    if (state != WS_MOUSE_DOWN) return;
    if (arena_intro_running()) arena_intro_skipped = True;
    else goto_next_mode();
}

void splash_screen_init(void) 
{
    init_ui_snow();
    splash_elapsed = 0;
    arena_intro_skipped = False;
    arena_intro_started = get_clock_time();
    menu_background_reset();

    winsys_set_display_func( main_loop );
    winsys_set_idle_func( main_loop );
    winsys_set_reshape_func( reshape );
    winsys_set_mouse_func( splash_screen_mouse_func );
    winsys_set_motion_func( ui_event_motion_func );
    winsys_set_passive_motion_func( ui_event_motion_func );

    play_menu_music();

    reshape( getparam_x_resolution(), getparam_y_resolution() );
}


static void draw_logo()
{
    GLuint texid[4];
    int xoffsets[4] = { -1, -1, 0, 0 };
    int yoffsets[4] = { 0, -1, 0, -1 };
    point2d_t ll, ur;
    GLint w, h;
    int i;

    glEnable( GL_TEXTURE_2D );

    for (i=0; i<4; i++) {
	if ( ! get_texture_binding( logo_bindings[i], &texid[i] ) ) {
	    return;
	}
    }

    glColor4f( 1.0, 1.0, 1.0, 1.0 );

    for (i=0; i<4; i++) {
	glBindTexture( GL_TEXTURE_2D, texid[i] );

	glGetTexLevelParameteriv( GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &w );
	glGetTexLevelParameteriv( GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &h );

	ll.x = getparam_x_resolution()/2 + xoffsets[i]*w;
	ll.y = getparam_y_resolution()/2 + yoffsets[i]*h;
	ur.x = ll.x + w;
	ur.y = ll.y + h;


	glBegin( GL_QUADS );
	{
	    glTexCoord2f( 0.0, 0.0 );
	    glVertex2f( ll.x, ll.y );
	    glTexCoord2f( 1.0, 0.0 );
	    glVertex2f( ur.x, ll.y );
	    glTexCoord2f( 1.0, 1.0 );
	    glVertex2f( ur.x, ur.y );
	    glTexCoord2f( 0.0, 1.0 );
	    glVertex2f( ll.x, ur.y );
	}
	glEnd();
    }
}


static void draw_arena_intro(double elapsed)
{
    GLuint logo;
    font_t *font;
    int w = getparam_x_resolution(), h = getparam_y_resolution();
    double size = h * 0.75, alpha = arena_intro_opacity(elapsed);
    double progress = elapsed / ARENA_INTRO_DURATION;
    if (size > 384) size = 384;
    if (size > w * 0.8) size = w * 0.8;
    size *= 0.94 + 0.06 * progress;
    glClearColor(0, 0, 0, 1);
    glDepthMask(GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    set_gl_options(GUI);
    ui_setup_display();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    if (get_texture_binding("arena_intro", &logo)) {
        double x = (w - size)/2, y = h*0.55 - size/2;
        glBindTexture(GL_TEXTURE_2D, logo);
        glColor4f(1, 1, 1, 1);
        glBegin(GL_QUADS);
        glTexCoord2f(0,0); glVertex2f(x,y);
        glTexCoord2f(1,0); glVertex2f(x+size,y);
        glTexCoord2f(1,1); glVertex2f(x+size,y+size);
        glTexCoord2f(0,1); glVertex2f(x,y+size);
        glEnd();
    } else if (get_font_binding("menu_label", &font)) {
        char name[] = "Arena";
        int width, ascent, descent;
        get_font_metrics(font, name, &width, &ascent, &descent);
        bind_font_texture(font);
        glPushMatrix();
        glTranslatef((w-width)/2.0, h*0.58, 0);
        draw_string(font, name);
        glPopMatrix();
    }
    if (get_font_binding("menu_label", &font)) {
        char username[] = "APR909";
        int width, ascent, descent;
        get_font_metrics(font, username, &width, &ascent, &descent);
        bind_font_texture(font);
        glPushMatrix();
        glTranslatef((w-width)/2.0, h*0.55 - size*0.34, 0);
        draw_string(font, username);
        glPopMatrix();
    }
    /* Font rendering overrides glColor, so fade the entire presentation. */
    glDisable(GL_TEXTURE_2D);
    glColor4f(0, 0, 0, (GLfloat)(1-alpha));
    glBegin(GL_QUADS);
    glVertex2f(0,0); glVertex2f(w,0); glVertex2f(w,h); glVertex2f(0,h);
    glEnd();
    glEnable(GL_TEXTURE_2D);
    glColor4f(1,1,1,1);
}

void splash_screen_loop( scalar_t time_step )
{
    check_gl_error();

    update_audio();

    if (arena_intro_running()) {
        draw_arena_intro(get_clock_time() - arena_intro_started);
        winsys_swap_buffers();
        return;
    }

    clear_rendering_context();

    set_gl_options( GUI );

    menu_background_draw(time_step);
    set_gl_options(GUI);
    ui_setup_display();

    if (getparam_ui_snow()) {
	update_ui_snow( time_step, False );
	draw_ui_snow();
    }

    if (getparam_menu_3d_background()) {
        font_t *font;
        if (time_step > 0) splash_elapsed += min(time_step, 0.1);
        ui_draw_splash_title(splash_elapsed, getparam_menu_title_motion());
        if (get_font_binding("menu_label", &font)) {
            char message[] = "Press any key or click to continue";
            int width, ascent, descent;
            get_font_metrics(font, message, &width, &ascent, &descent);
            bind_font_texture(font);
            glColor4f(1, 1, 1, 1);
            glPushMatrix();
            glTranslatef((getparam_x_resolution() - width)/2.0,
                         getparam_y_resolution() * 0.24, 0);
            draw_string(font, message);
            glPopMatrix();
        }
    } else {
        /* Disabling 3D menu also restores the original splash artwork. */
        draw_logo();
        ui_draw_revamp_subtitle(getparam_y_resolution() * 0.08);
    }

    ui_draw();

    reshape( getparam_x_resolution(), getparam_y_resolution() );

    winsys_swap_buffers();
    /* Present one frame and allow input before the synchronous course load. */
    if (!is_mode_change_pending()) menu_background_prepare();
} 

START_KEYBOARD_CB( splash_screen_cb )
{
    if (release) return;
    if (arena_intro_running()) arena_intro_skipped = True;
    else goto_next_mode();
}
END_KEYBOARD_CB

START_KEYBOARD_CB( toggle_snow )
{
    if ( release ) return;

    setparam_ui_snow( (bool_t) !getparam_ui_snow() );
}
END_KEYBOARD_CB

void splash_screen_register()
{
    int status = 0;

    status |= add_keymap_entry( SPLASH, DEFAULT_CALLBACK, NULL, NULL, 
				splash_screen_cb );

    status |= add_keymap_entry( ALL_MODES, FIXED_KEY, "tab", NULL, 
				toggle_snow );

    check_assertion( status == 0, "out of keymap entries" );

    register_loop_funcs( SPLASH, splash_screen_init, splash_screen_loop, 
			 NULL );

}
