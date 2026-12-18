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
#include "ui_theme.h"
#include "textures.h"
#include "menu_title_logic.h"

colour_t ui_background_colour = { 0.48, 0.63, 0.90, 1.0 };
colour_t ui_foreground_colour = { 1.0, 1.0, 1.0, 1.0 }; 
colour_t ui_highlight_colour = { 1.0, 0.89, 0.01, 1.0 };
colour_t ui_disabled_colour = { 1.0, 1.0, 1.0, 0.6 };

static void draw_quad(int x, int y, int w, int h)
{
    glPushMatrix();
    {
	glTranslatef( x, y, 0 );
	glBegin( GL_QUADS );
	{
	    glTexCoord2f( 0, 0 );
	    glVertex2f( 0, 0 );
	    
	    glTexCoord2f( 1, 0 );
	    glVertex2f( w, 0 );
	    
	    glTexCoord2f( 1, 1 );
	    glVertex2f( w, h );
	    
	    glTexCoord2f( 0, 1 );
	    glVertex2f( 0, h );
	}
	glEnd();
    }
    glPopMatrix();
}

static void draw_menu_decorations(bool_t main_menu, scalar_t elapsed, bool_t motion)
{
    GLuint texobj;
    char *bl = "menu_bottom_left";
    char *br = "menu_bottom_right";
    char *tl = "menu_top_left";
    char *tr = "menu_top_right";
    char *title = "menu_title";
    int w = getparam_x_resolution();
    int h = getparam_y_resolution();

    glEnable( GL_TEXTURE_2D );
    glColor4f( 1., 1., 1., 1. );

    /* bottom left */
    if ( !get_texture_binding( bl, &texobj ) ) {
	texobj = 0;
    }

    glBindTexture( GL_TEXTURE_2D, texobj );
    draw_quad( 0, 0, 256, 256 );

    /* bottom right */
    if ( !get_texture_binding( br, &texobj ) ) {
	texobj = 0;
    }

    glBindTexture( GL_TEXTURE_2D, texobj );
    draw_quad( w-256, 0, 256, 256 );

    /* top left */
    if ( !get_texture_binding( tl, &texobj ) ) {
	texobj = 0;
    }

    glBindTexture( GL_TEXTURE_2D, texobj );
    draw_quad( 0, h-256, 256, 256 );

    /* top right */
    if ( !get_texture_binding( tr, &texobj ) ) {
	texobj = 0;
    }

    glBindTexture( GL_TEXTURE_2D, texobj );
    draw_quad( w-256, h-256, 256, 256 );

    /* Only the main menu uses the larger logo and optional motion. Other
     * screens retain the original binding, size, position and appearance. */
    if (main_menu) {
        menu_title_pose_t pose = menu_title_pose(w, h, elapsed, motion);
        if (!get_texture_binding("menu_title_hd", &texobj) &&
            !get_texture_binding(title, &texobj)) texobj = 0;
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_TEXTURE_BIT);
        glEnable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        glBindTexture(GL_TEXTURE_2D, texobj);
        glPushMatrix();
        glTranslatef(w/2.0, h - pose.height/2.0 - 8.0, 0);
        glRotatef((GLfloat)pose.angle, 0, 0, 1);
        glScalef((GLfloat)pose.scale, (GLfloat)pose.scale, 1);
        glColor4f(1, 1, 1, 1);
        draw_quad(-(int)(pose.width/2), -(int)(pose.height/2), (int)pose.width, (int)pose.height);
        if (motion) {
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glColor4f(0.45f, 0.75f, 1.0f, (GLfloat)pose.glow);
            draw_quad(-(int)(pose.width/2), -(int)(pose.height/2), (int)pose.width, (int)pose.height);
        }
        glPopMatrix();
        glPopAttrib();
    } else {
        if (!get_texture_binding(title, &texobj)) texobj = 0;
        glBindTexture(GL_TEXTURE_2D, texobj);
        draw_quad(w/2-128, h-128, 256, 128);
    }
}

void ui_draw_menu_decorations(void)
{
    draw_menu_decorations(False, 0, False);
}

void ui_draw_main_menu_decorations(scalar_t elapsed, bool_t motion)
{
    draw_menu_decorations(True, elapsed, motion);
}
/* EOF */
