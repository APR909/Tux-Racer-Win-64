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
#include "fish_model.h"
#include "fish_model_logic.h"
#include "fish_effects_logic.h"
#include "hier_util.h"

static fish_model_point_t fish_point(double x, double y, double z)
{
    fish_model_point_t point;
    point.x = x; point.y = y; point.z = z;
    return point;
}

static void emit_fish_triangle(fish_model_point_t a, fish_model_point_t b,
                               fish_model_point_t c, GLfloat red,
                               GLfloat green, GLfloat blue)
{
    double abx = b.x - a.x, aby = b.y - a.y, abz = b.z - a.z;
    double acx = c.x - a.x, acy = c.y - a.y, acz = c.z - a.z;
    double nx = aby * acz - abz * acy;
    double ny = abz * acx - abx * acz;
    double nz = abx * acy - aby * acx;
    double length = sqrt(nx * nx + ny * ny + nz * nz);
    if (length <= 1e-12) return;
    nx /= length; ny /= length; nz /= length;
    glColor3f(red, green, blue);
    glNormal3d(nx, ny, nz);
    glVertex3d(a.x, a.y, a.z);
    glVertex3d(b.x, b.y, b.z);
    glVertex3d(c.x, c.y, c.z);
    /* Thin fins are rendered on both sides with a correctly-facing normal. */
    glNormal3d(-nx, -ny, -nz);
    glVertex3d(a.x, a.y, a.z);
    glVertex3d(c.x, c.y, c.z);
    glVertex3d(b.x, b.y, b.z);
}

static void fish_body_colour(double theta, GLfloat *red,
                             GLfloat *green, GLfloat *blue)
{
    double upper = cos(theta), blend;
    double r = 0.70, g = 0.84, b = 0.87;
    if (upper > 0.20) {
        blend = (upper - 0.20) / 0.80;
        if (blend > 1.0) blend = 1.0;
        r += blend * (0.055 - r);
        g += blend * (0.31 - g);
        b += blend * (0.40 - b);
    } else if (upper < -0.25) {
        blend = (-upper - 0.25) / 0.75;
        if (blend > 1.0) blend = 1.0;
        r += blend * (0.88 - r);
        g += blend * (0.91 - g);
        b += blend * (0.82 - b);
    }
    /* A subtle iridescent lateral stripe gives the smooth body a scale cue. */
    blend = 1.0 - fabs(upper - 0.10) / 0.35;
    if (blend > 0.0) {
        blend *= 0.30;
        r += blend * (0.76 - r);
        g += blend * (0.98 - g);
        b += blend * (0.92 - b);
    }
    *red = (GLfloat)r; *green = (GLfloat)g; *blue = (GLfloat)b;
}

static void draw_fish_body(double diameter, double height)
{
    int ring, side, edge;
    for (ring = 0; ring < FISH_MODEL_RING_COUNT - 1; ++ring) {
        glBegin(GL_TRIANGLE_STRIP);
        for (side = 0; side <= FISH_MODEL_SIDE_COUNT; ++side) {
            int wrapped_side = side % FISH_MODEL_SIDE_COUNT;
            for (edge = 0; edge < 2; ++edge) {
                int current_ring = ring + edge;
                double theta = (double)wrapped_side *
                               (2.0 * FISH_MODEL_PI / FISH_MODEL_SIDE_COUNT);
                fish_model_point_t point = fish_model_body_point(
                    current_ring, wrapped_side, diameter, height);
                fish_model_point_t normal = fish_model_body_normal(
                    current_ring, wrapped_side, diameter, height);
                GLfloat red, green, blue;
                fish_body_colour(theta, &red, &green, &blue);
                glColor3f(red, green, blue);
                glNormal3d(normal.x, normal.y, normal.z);
                glVertex3d(point.x, point.y, point.z);
            }
        }
        glEnd();
    }
}

static void draw_fish_tail(double diameter, double height,
                           double elapsed, unsigned index)
{
    double center = 0.52 * height;
    fish_model_point_t root = fish_point(-0.36 * diameter, center, 0.0);
    fish_model_point_t upper = fish_point(-0.50 * diameter, center + 0.22 * height, 0.0);
    fish_model_point_t notch = fish_point(-0.46 * diameter, center, 0.0);
    fish_model_point_t lower = fish_point(-0.50 * diameter, center - 0.20 * height, 0.0);

    glPushMatrix();
    glTranslatef((GLfloat)root.x, (GLfloat)root.y, (GLfloat)root.z);
    glRotatef((GLfloat)fish_model_tail_wag(elapsed, index), 0.0f, 1.0f, 0.0f);
    glTranslatef((GLfloat)-root.x, (GLfloat)-root.y, (GLfloat)-root.z);
    glBegin(GL_TRIANGLES);
    emit_fish_triangle(root, upper, notch, 0.045f, 0.33f, 0.41f);
    emit_fish_triangle(root, notch, lower, 0.055f, 0.43f, 0.49f);
    glEnd();

    glLineWidth(1.0f);
    glColor3f(0.30f, 0.69f, 0.70f);
    glBegin(GL_LINES);
    {
        int side;
        for (side = -1; side <= 1; side += 2) {
            double zside = (double)side * 0.002 * diameter;
            glNormal3f(0.0f, 0.0f, (GLfloat)side);
            glVertex3d(root.x, root.y, zside);
            glVertex3d(upper.x, upper.y, zside);
            glVertex3d(root.x, root.y, zside);
            glVertex3d(lower.x, lower.y, zside);
        }
    }
    glEnd();
    glPopMatrix();
}

static void draw_fish_fins(double diameter, double height)
{
    double center = 0.52 * height;
    int side;
    glBegin(GL_TRIANGLES);
    /* Dorsal and anal fins sit in the fish's side silhouette. */
    emit_fish_triangle(fish_point(-0.22*diameter, center + 0.15*height, 0.0),
                       fish_point( 0.08*diameter, center + 0.15*height, 0.0),
                       fish_point(-0.05*diameter, center + 0.35*height, 0.0),
                       0.035f, 0.30f, 0.37f);
    emit_fish_triangle(fish_point(-0.18*diameter, center - 0.14*height, 0.0),
                       fish_point( 0.08*diameter, center - 0.12*height, 0.0),
                       fish_point(-0.05*diameter, center - 0.25*height, 0.0),
                       0.10f, 0.48f, 0.51f);

    for (side = -1; side <= 1; side += 2) {
        double zside = (double)side;
        /* Broad pectoral fin; mirrored on each flank and double-sided. */
        emit_fish_triangle(fish_point( 0.08*diameter, center - 0.02*height, zside*0.105*diameter),
                           fish_point(-0.14*diameter, center - 0.20*height, zside*0.25*diameter),
                           fish_point( 0.16*diameter, center - 0.15*height, zside*0.18*diameter),
                           0.075f, 0.42f, 0.49f);
        /* Small pelvic fin adds a visible underside silhouette. */
        emit_fish_triangle(fish_point(-0.18*diameter, center - 0.14*height, zside*0.075*diameter),
                           fish_point(-0.28*diameter, center - 0.27*height, zside*0.15*diameter),
                           fish_point(-0.05*diameter, center - 0.20*height, zside*0.12*diameter),
                           0.10f, 0.48f, 0.51f);
    }
    glEnd();
}

static void draw_fish_eye(double diameter, double height, int side)
{
    double center = 0.52 * height;
    double zside = (double)side;
    glPushMatrix();
    glTranslatef((GLfloat)(0.325 * diameter), (GLfloat)(center + 0.075 * height),
                 (GLfloat)(zside * 0.073 * diameter));
    glColor3f(0.91f, 0.98f, 0.96f);
    glPushMatrix();
    glScalef((GLfloat)(0.037 * diameter), (GLfloat)(0.037 * diameter),
             (GLfloat)(0.037 * diameter));
    draw_sphere(3);
    glPopMatrix();

    glTranslatef((GLfloat)(0.009 * diameter), (GLfloat)(0.002 * height),
                 (GLfloat)(zside * 0.027 * diameter));
    glColor3f(0.015f, 0.055f, 0.070f);
    glPushMatrix();
    glScalef((GLfloat)(0.020 * diameter), (GLfloat)(0.020 * diameter),
             (GLfloat)(0.020 * diameter));
    draw_sphere(3);
    glPopMatrix();

    glTranslatef((GLfloat)(0.004 * diameter), (GLfloat)(0.010 * height),
                 (GLfloat)(zside * 0.014 * diameter));
    glColor3f(1.0f, 1.0f, 0.94f);
    glPushMatrix();
    glScalef((GLfloat)(0.006 * diameter), (GLfloat)(0.006 * diameter),
             (GLfloat)(0.006 * diameter));
    draw_sphere(2);
    glPopMatrix();
    glPopMatrix();
}

static void draw_fish_gills_and_line(double diameter, double height)
{
    int side, i;
    double center = 0.52 * height;
    glLineWidth(1.0f);
    for (side = -1; side <= 1; side += 2) {
        double zside = (double)side;
        glColor3f(0.20f, 0.48f, 0.53f);
        glNormal3f(0.0f, 0.0f, (GLfloat)side);
        glBegin(GL_LINE_STRIP);
        for (i = 0; i <= 8; ++i) {
            double t = -0.92 + 1.84 * (double)i / 8.0;
            double along = 0.245 + 0.020 * sin(t);
            fish_model_profile_t profile = fish_model_profile_at(along);
            double yoffset = profile.half_height * 0.78 * cos(t);
            double fraction = yoffset / profile.half_height;
            double depth = profile.half_depth * sqrt(1.0 - fraction*fraction);
            glVertex3d(along * diameter, center + yoffset * height,
                       zside * (depth + 0.003) * diameter);
        }
        glEnd();

        glColor3f(0.54f, 0.88f, 0.83f);
        glNormal3f(0.0f, 0.0f, (GLfloat)side);
        glBegin(GL_LINE_STRIP);
        for (i = 0; i <= 12; ++i) {
            double along = -0.25 + 0.44 * (double)i / 12.0;
            fish_model_profile_t profile = fish_model_profile_at(along);
            double theta = 1.46;
            glVertex3d(along * diameter,
                       center + profile.half_height * cos(theta) * height,
                       zside * (profile.half_depth * sin(theta) + 0.003) * diameter);
        }
        glEnd();
    }
}

static void draw_fish_mouth(double diameter, double height, int open)
{
    int side;
    double center = 0.52 * height;
    for (side = -1; side <= 1; side += 2) {
        double zside = (double)side;
        if (open) {
            fish_model_profile_t profile = fish_model_profile_at(0.43);
            double upper_y = 0.018, lower_y = -0.020;
            double upper_z = profile.half_depth *
                sqrt(1.0 - (upper_y/profile.half_height) * (upper_y/profile.half_height));
            double lower_z = profile.half_depth *
                sqrt(1.0 - (lower_y/profile.half_height) * (lower_y/profile.half_height));
            glBegin(GL_TRIANGLES);
            emit_fish_triangle(
                fish_point(0.425*diameter, center + upper_y*height, zside*(upper_z+0.002)*diameter),
                fish_point(0.490*diameter, center, zside*0.006*diameter),
                fish_point(0.425*diameter, center + lower_y*height, zside*(lower_z+0.002)*diameter),
                0.025f, 0.055f, 0.065f);
            glEnd();
        } else {
            glColor3f(0.045f, 0.095f, 0.11f);
            glNormal3f(0.0f, 0.0f, (GLfloat)side);
            glBegin(GL_LINES);
            glVertex3d(0.435*diameter, center - 0.006*height, zside*0.030*diameter);
            glVertex3d(0.472*diameter, center - 0.006*height, zside*0.014*diameter);
            glEnd();
        }
    }
}

void draw_herring_model(double diameter, double height,
                               double elapsed, unsigned index)
{
    static const GLfloat specular[4] = {0.32f, 0.42f, 0.45f, 1.0f};
    if (diameter <= 0.0 || height <= 0.0) return;

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT |
                 GL_TEXTURE_BIT | GL_LINE_BIT);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 24.0f);

    glPushMatrix();
    glTranslatef(0.0f, (GLfloat)fish_model_bob(elapsed, index, height), 0.0f);
    glRotatef((GLfloat)fish_spin_angle(elapsed, index), 0.0f, 1.0f, 0.0f);
    draw_fish_body(diameter, height);
    draw_fish_fins(diameter, height);
    draw_fish_tail(diameter, height, elapsed, index);
    draw_fish_gills_and_line(diameter, height);
    draw_fish_mouth(diameter, height, fish_mouth_open(elapsed, index));
    draw_fish_eye(diameter, height, -1);
    draw_fish_eye(diameter, height, 1);
    glPopMatrix();
    glPopAttrib();
}
