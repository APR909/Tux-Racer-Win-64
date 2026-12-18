/* Visual-only, bounded snowfall for the Bunny Hill pilot. */
#include "tuxracer.h"
#include "snowfall.h"
#include "snowfall_logic.h"
#include "fish_effects_logic.h"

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
