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
#include "fonts.h"
#include "menu_title_logic.h"
#include "menu_title_mesh.h"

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

/* A real extruded silhouette: its sides follow the alpha boundary of the
 * original artwork, while the textured front preserves the original lettering. */
static void draw_title_sides(menu_title_pose_t pose)
{
    unsigned int i;
    float sx = (float)(pose.width / 256.0), sy = (float)(pose.height / 128.0);
    float back = (float)(-pose.depth / 2), front = (float)(pose.depth / 2);
    glDisable(GL_TEXTURE_2D);
    glBegin(GL_QUADS);
    for (i = 0; i < sizeof(title_edges)/sizeof(title_edges[0]); ++i) {
        const title_edge_t *e = &title_edges[i];
        float light = 0.68f + 0.18f * e->ny - 0.12f * e->nx;
        float x1 = (e->x1 - 128) * sx, x2 = (e->x2 - 128) * sx;
        float y1 = (e->y1 - 64) * sy, y2 = (e->y2 - 64) * sy;
        glColor4f(0.12f * light, 0.39f * light, 0.66f * light, 1);
        glVertex3f(x1, y1, back); glVertex3f(x2, y2, back);
        glColor4f(0.28f * light, 0.65f * light, 0.91f * light, 1);
        glVertex3f(x2, y2, front); glVertex3f(x1, y1, front);
    }
    glEnd();
    glEnable(GL_TEXTURE_2D);
}

static void draw_title_sparkle(float x, float y, float size, float alpha)
{
    glDisable(GL_TEXTURE_2D);
    glColor4f(0.65f, 0.9f, 1.0f, alpha);
    glBegin(GL_TRIANGLES);
    glVertex3f(x, y + size, 0); glVertex3f(x - size*.18f, y, 0); glVertex3f(x, y - size, 0);
    glVertex3f(x, y + size, 0); glVertex3f(x, y - size, 0); glVertex3f(x + size*.18f, y, 0);
    glVertex3f(x - size, y, 0); glVertex3f(x, y + size*.18f, 0); glVertex3f(x + size, y, 0);
    glVertex3f(x - size, y, 0); glVertex3f(x + size, y, 0); glVertex3f(x, y - size*.18f, 0);
    glEnd();
    glEnable(GL_TEXTURE_2D);
}

static void draw_title_3d(GLuint texobj, menu_title_pose_t pose,
                          int w, int h, scalar_t center_x, scalar_t center_y,
                          scalar_t elapsed, bool_t motion)
{
    /* GUI's usual -1..1 depth range clips a rotated 3D logo. Use a
     * temporary depth range, preserving both matrices and GL state. */
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT |
             GL_TEXTURE_BIT | GL_DEPTH_BUFFER_BIT | GL_TRANSFORM_BIT);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, w, 0, h, -1000, 1000);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LEQUAL);
    glClear(GL_DEPTH_BUFFER_BIT);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glBindTexture(GL_TEXTURE_2D, texobj);
    glTranslatef((GLfloat)center_x, (GLfloat)center_y, 0);
    glRotatef((GLfloat)pose.roll, 0, 0, 1);
    glRotatef((GLfloat)pose.yaw, 0, 1, 0);
    glRotatef((GLfloat)pose.pitch, 1, 0, 0);
    draw_title_sides(pose);
    glTranslatef(0, 0, (GLfloat)(pose.depth / 2));
    /* Discard transparent texels so the quad does not hide the sides. */
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.02f);
    glColor4f(1, 1, 1, 1);
    draw_quad(-(int)(pose.width/2), -(int)(pose.height/2), (int)pose.width, (int)pose.height);
    glDisable(GL_ALPHA_TEST);
    if (motion) {
        glDepthMask(GL_FALSE);
        glTranslatef(0, 0, 0.5f);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glColor4f(0.48f, 0.8f, 1.0f, (GLfloat)pose.glow);
        draw_quad(-(int)(pose.width/2), -(int)(pose.height/2), (int)pose.width, (int)pose.height);
        draw_title_sparkle((float)(pose.width * (0.25 * sin(elapsed * 0.9))),
                   (float)(pose.height * 0.08), (float)(pose.width * 0.035),
                   (float)(0.35 + 0.35 * (0.5 + 0.5*sin(elapsed*2.0))));
    }
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glPopAttrib();
}

static void draw_menu_decorations(bool_t main_menu, scalar_t elapsed, bool_t motion, bool_t subtitle)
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
        menu_title_pose_t pose = menu_title_main_pose(w, h, elapsed, motion);
        if (!get_texture_binding("menu_title_hd", &texobj) &&
            !get_texture_binding(title, &texobj)) texobj = 0;
        draw_title_3d(texobj, pose, w, h, w/2.0,
                      h - pose.height/2.0 - 20.0, elapsed, motion);
        if (subtitle) ui_draw_revamp_subtitle(menu_title_subtitle_y(h, pose));
    } else {
        if (!get_texture_binding(title, &texobj)) texobj = 0;
        glBindTexture(GL_TEXTURE_2D, texobj);
        draw_quad(w/2-128, h-128, 256, 128);
    }
}

void ui_draw_revamp_subtitle(scalar_t baseline)
{
    font_t *font;
    char label[] = "Revamp";
    int width, ascent, descent;
    if (!get_font_binding("options_label", &font)) return;
    get_font_metrics(font, label, &width, &ascent, &descent);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    bind_font_texture(font);
    glPushMatrix();
    glTranslatef((getparam_x_resolution() - width)/2.0, baseline, 0);
    draw_string(font, label);
    glPopMatrix();
    glPopAttrib();
}

void ui_draw_splash_title(scalar_t elapsed, bool_t motion)
{
    GLuint texobj;
    int w = getparam_x_resolution(), h = getparam_y_resolution();
    menu_title_pose_t pose = menu_title_pose(w, h, elapsed, motion);
    if (!get_texture_binding("menu_title_hd", &texobj) &&
        !get_texture_binding("menu_title", &texobj)) texobj = 0;
    draw_title_3d(texobj, pose, w, h, w/2.0, h/2.0 + 20.0, elapsed, motion);
    ui_draw_revamp_subtitle(splash_title_subtitle_y(h, pose));
}

void ui_draw_menu_decorations(void)
{
    draw_menu_decorations(False, 0, False, False);
}

void ui_draw_main_menu_decorations(scalar_t elapsed, bool_t motion, bool_t subtitle)
{
    draw_menu_decorations(True, elapsed, motion, subtitle);
}
/* EOF */
