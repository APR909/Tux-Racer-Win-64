/* Visual-only, bounded snowfall for the Bunny Hill pilot. */
#include "tuxracer.h"
#include "snowfall.h"
#include "snowfall_logic.h"
#include "fish_effects_logic.h"
#include "weather_effects_logic.h"
#include "remaster_visual_logic.h"
#include "phys_sim.h"

void draw_bunny_snowfall(player_data_t *player, scalar_t elapsed)
{
    unsigned int i;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT |
                 GL_POINT_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glEnable(GL_POINT_SMOOTH);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glPointSize(2.5f);
    glColor4f(0.94f, 0.97f, 1.0f, 0.8f);
    glBegin(GL_POINTS);
    for (i = 0; i < REMASTER_SNOWFLAKE_COUNT; ++i) {
        snowfall_point p = snowfall_position(i, elapsed, player->view.pos.x,
                                             player->view.pos.y, player->view.pos.z);
        glVertex3f((GLfloat)p.x, (GLfloat)p.y, (GLfloat)p.z);
    }
    glEnd();
    glPopAttrib();
}

/* Camera-local rain streaks; no friction, collision or gameplay changes. */
void draw_rainfall(player_data_t *player, scalar_t elapsed, bool_t storm)
{
    unsigned int i, count = (unsigned int)weather_rain_count(1, storm);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT |
                 GL_LINE_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glLineWidth(1.0f);
    glColor4f(0.74f, 0.84f, 0.93f, storm ? 0.52f : 0.36f);
    glBegin(GL_LINES);
    for (i=0; i<count; ++i) {
        snowfall_point p = snowfall_position(i, weather_rain_time(elapsed),
            player->view.pos.x, player->view.pos.y, player->view.pos.z);
        glVertex3f((GLfloat)p.x, (GLfloat)p.y, (GLfloat)p.z);
        glVertex3f((GLfloat)(p.x - .10), (GLfloat)(p.y - .85), (GLfloat)p.z);
    }
    glEnd();
    glPopAttrib();
}

/* A small deterministic plume behind the player, separate from physics RNG. */
void draw_remaster_spray(player_data_t *player, scalar_t elapsed)
{
    scalar_t terrain[NumTerrains], ground = find_y_coord(player->pos.x, player->pos.z);
    double vx = player->vel.x, vz = player->vel.z;
    double speed = sqrt(vx*vx + vz*vz), forward_x, forward_z;
    unsigned int i;
    int count;
    get_surface_type(player->pos.x, player->pos.z, terrain);
    count = remaster_spray_count(speed, player->pos.y <= ground + .65, terrain[Snow], terrain[Ice]);
    if (!count || speed <= 0) return;
    forward_x = vx / speed; forward_z = vz / speed;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_POINT_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_TEXTURE_2D); glDisable(GL_LIGHTING); glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND); glEnable(GL_POINT_SMOOTH);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    glPointSize(terrain[Ice] > terrain[Snow] ? 2.0f : 3.0f);
    glColor4f(.87f, .95f, 1.0f, .68f);
    glBegin(GL_POINTS);
    for (i = 0; i < (unsigned)count; ++i) {
        double phase = snowfall_wrap(elapsed * (1.1 + snowfall_fraction(i+91)*.5) + snowfall_fraction(i+11), 1.0);
        double lateral = (snowfall_fraction(i*3U+12U) - .5) * (0.65 + phase);
        double distance = .25 + phase * 2.5;
        double px = player->pos.x - forward_x*distance - forward_z*lateral;
        double pz = player->pos.z - forward_z*distance + forward_x*lateral;
        double py = ground + .10 + phase*(1.1-phase*.5) * (0.6 + snowfall_fraction(i+40));
        glVertex3f((GLfloat)px, (GLfloat)py, (GLfloat)pz);
    }
    glEnd(); glPopAttrib();
}
