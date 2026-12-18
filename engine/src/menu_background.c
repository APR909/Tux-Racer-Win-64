/* Animated views of actual bundled courses. Never advances race physics. */
#include "tuxracer.h"
#include "menu_background.h"
#include "menu_background_logic.h"
#include "course_load.h"
#include "course_render.h"
#include "loading.h"
#include "phys_sim.h"
#include "render_util.h"
#include "view.h"
#include "viewfrustum.h"
#include "fog.h"
#include "gl_util.h"
#include "loop.h"
#include "ui_mgr.h"
#include "snowfall.h"
#include "winsys.h"

static const char *const menu_courses[MENU_VIEW_COUNT] = {
    "bunny_hill", "twisty_slope", "bumpy_ride", "frozen_river", "path_of_daggers"
};
static unsigned int current_course;
static double view_time;
static bool_t loaded;
static bool_t available = True;

void menu_background_reset(void)
{
    current_course = 0;
    view_time = 0;
    loaded = False;
    available = True;
}

void menu_background_enter_main(bool_t from_splash)
{
    if (!from_splash) menu_background_reset();
}

/* Called only after the menu has been presented. Course loading uses the
 * existing main-thread GL context. It is synchronous and can pause the menu. */
void menu_background_prepare(void)
{
    race_data_t saved_race;
    char path[BUFF_LEN];
    FILE *file;
    int written;
    double started = 0;
    if (!getparam_menu_3d_background() || loaded || !available) return;
    written = snprintf(path, sizeof(path), "%s/courses/%s/course.tcl",
                       getparam_data_dir(), menu_courses[current_course]);
    if (written < 0 || written >= (int)sizeof(path) || !(file = fopen(path, "rb"))) {
        print_warning(IMPORTANT_WARNING, "Menu background course unavailable; using classic background");
        available = False;
        return;
    }
    fclose(file);
    saved_race = g_game.race;
    /* Undo a mirrored previous course while its original dimensions still
     * exist, before load_course resets those dimensions. */
    set_course_mirroring(False);
    g_game.race.course = (char*)menu_courses[current_course];
    g_game.race.conditions = RACE_CONDITIONS_SUNNY;
    g_game.race.mirrored = False;
    if (getparam_write_diagnostic_log()) started = get_clock_time();
    load_course(g_game.race.course);
    if (getparam_write_diagnostic_log()) {
        fprintf(stderr, "PERF menu_course_load course=%s wall_ms=%.1f\n",
                menu_courses[current_course], (get_clock_time() - started) * 1000.0);
    }
    g_game.race = saved_race;
    /* The race loader's cached pointer no longer identifies the loaded data. */
    loading_invalidate_cached_course();
    view_time = 0;
    loaded = True;
    reset_time_step_clock();
}

void menu_background_draw(scalar_t time_step)
{
    player_data_t camera;
    race_data_t saved_race;
    scalar_t width, length;
    menu_camera_path_t path;
    point_t target;
    double fade;
    if (!getparam_menu_3d_background() || !loaded || !available) return;
    if (time_step > 0 && time_step < 0.25) view_time += time_step;
    else if (time_step >= 0.25) view_time += 0.25;
    if (view_time >= MENU_VIEW_SECONDS) {
        view_time = MENU_VIEW_SECONDS;
    }
    saved_race = g_game.race;
    g_game.race.course = (char*)menu_courses[current_course];
    g_game.race.conditions = RACE_CONDITIONS_SUNNY;
    g_game.race.mirrored = False;
    get_course_dimensions(&width, &length);
    path = menu_camera_path(width, length, view_time);
    memset(&camera, 0, sizeof(camera));
    camera.view.pos = make_point(path.x, find_y_coord(path.x, path.z) + 8.0, path.z);
    target = make_point(path.target_x, find_y_coord(path.target_x, path.target_z) + 3.0, path.target_z);
    camera.view.dir = subtract_points(target, camera.view.pos);
    normalize_vector(&camera.view.dir);
    camera.view.up = make_vector(0, 1, 0);

    reshape(getparam_x_resolution(), getparam_y_resolution());
    setup_fog();
    setup_view_matrix(&camera);
    setup_view_frustum(&camera, NEAR_CLIP_DIST, getparam_forward_clip_distance());
    draw_sky(camera.view.pos);
    draw_fog_plane();
    set_course_clipping(True);
    set_course_eye_point(camera.view.pos);
    setup_course_lighting();
    render_course();
    draw_trees();
    g_game.race = saved_race;

    /* Fade to dark between courses and shade the scene behind white text. */
    fade = menu_background_fade(view_time);
    set_gl_options(GUI);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glOrtho(0, getparam_x_resolution(), 0, getparam_y_resolution(), -1, 1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glDisable(GL_TEXTURE_2D);
    glColor4f(0.03f, 0.07f, 0.14f, (GLfloat)(0.42 + 0.58 * fade));
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(getparam_x_resolution(), 0);
    glVertex2f(getparam_x_resolution(), getparam_y_resolution());
    glVertex2f(0, getparam_y_resolution());
    glEnd();
    glEnable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glColor4f(1, 1, 1, 1);
    if (view_time >= MENU_VIEW_SECONDS) {
        current_course = (current_course + 1) % MENU_VIEW_COUNT;
        loaded = False;
    }
}

/* A separate selected-course background. A quiet period avoids loading every map
 * while scrolling; all GL/course work stays on the main thread after swap. */
static char preview_course[BUFF_LEN];
static race_conditions_t preview_conditions;
static bool_t preview_mirrored, preview_loaded, preview_attempted;
static double preview_wait, preview_time, preview_visibility;
static char preview_display_course[BUFF_LEN];
static race_conditions_t preview_display_conditions;
static bool_t preview_display_mirrored;

static bool_t preview_selection_is_displayed(void)
{
    return preview_loaded && !strcmp(preview_course, preview_display_course) &&
        preview_conditions == preview_display_conditions &&
        preview_mirrored == preview_display_mirrored;
}

void race_preview_reset(void)
{
    preview_course[0] = '\0';
    preview_loaded = preview_attempted = False;
    preview_display_course[0] = '\0';
    preview_wait = preview_time = preview_visibility = 0;
}

void race_preview_sync(scalar_t dt)
{
    const char *course = g_game.race.course;
    if (!getparam_menu_3d_background() || !course || strlen(course) >= sizeof(preview_course)) {
        race_preview_reset();
        return;
    }
    if (strcmp(preview_course, course) || preview_conditions != g_game.race.conditions ||
        preview_mirrored != g_game.race.mirrored) {
        strcpy(preview_course, course);
        preview_conditions = g_game.race.conditions;
        preview_mirrored = g_game.race.mirrored;
        preview_attempted = False;
        preview_wait = 0;
    } else if (dt > 0) {
        preview_wait += dt < 0.25 ? dt : 0.25;
    }
    /* Keep rendering the old course during fade-out. Reversing direction when
       the user returns to it prevents rapid scrolling from causing flashes. */
    preview_visibility = race_preview_fade_step(preview_visibility, dt, preview_selection_is_displayed());
}

void race_preview_prepare(void)
{
    char path[BUFF_LEN];
    int n;
    FILE *file;
    race_data_t saved;
    if (!getparam_menu_3d_background() || !preview_course[0] || preview_attempted || preview_wait < RACE_PREVIEW_SETTLE_SECONDS || preview_visibility > 0 || preview_selection_is_displayed()) return;
    preview_attempted = True;
    n = snprintf(path, sizeof(path), "%s/courses/%s/course.tcl", getparam_data_dir(), preview_course);
    if (n < 0 || n >= (int)sizeof(path) || !(file = fopen(path, "rb"))) return;
    fclose(file);
    saved = g_game.race;
    set_course_mirroring(False);
    g_game.race.course = preview_course;
    g_game.race.conditions = preview_conditions;
    g_game.race.mirrored = False;
    load_course(preview_course);
    set_course_mirroring(preview_mirrored);
    g_game.race = saved;
    loading_invalidate_cached_course();
    /* The main menu's previous cached scene no longer describes GL data. */
    menu_background_reset();
    preview_loaded = True;
    strcpy(preview_display_course, preview_course);
    preview_display_conditions = preview_conditions;
    preview_display_mirrored = preview_mirrored;
    preview_visibility = 0;
    preview_time = 0;
    reset_time_step_clock();
}

scalar_t race_preview_visibility(void) { return (scalar_t)preview_visibility; }

bool_t race_preview_draw(int x, int y, int width, int height, scalar_t dt)
{
    int dw, dh, vx, vy, vw, vh;
    int screen_w = getparam_x_resolution(), screen_h = getparam_y_resolution();
    scalar_t course_w, course_l;
    player_data_t camera;
    menu_camera_path_t path;
    point_t target;
    race_data_t saved_race;
    if (!getparam_menu_3d_background() || !preview_loaded || width <= 0 || height <= 0 || screen_w <= 0 || screen_h <= 0) return False;
    if (dt > 0) preview_time += dt < 0.25 ? dt : 0.25;
    if (preview_time >= MENU_VIEW_SECONDS) preview_time = fmod(preview_time, MENU_VIEW_SECONDS);
    get_course_dimensions(&course_w, &course_l);
    path = menu_camera_path(course_w, course_l, preview_time);
    memset(&camera, 0, sizeof(camera));
    camera.view.pos = make_point(path.x, find_y_coord(path.x, path.z) + 8.0, path.z);
    target = make_point(path.target_x, find_y_coord(path.target_x, path.target_z) + 3.0, path.target_z);
    camera.view.dir = subtract_points(target, camera.view.pos);
    normalize_vector(&camera.view.dir);
    camera.view.up = make_vector(0, 1, 0);
    winsys_get_drawable_size(&dw, &dh);
    vx = x * dw / screen_w; vy = y * dh / screen_h;
    vw = width * dw / screen_w; vh = height * dh / screen_h;
    if (vw <= 0 || vh <= 0) return False;
    glPushAttrib(GL_VIEWPORT_BIT | GL_SCISSOR_BIT | GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    glEnable(GL_SCISSOR_TEST); glScissor(vx, vy, vw, vh);
    glViewport(vx, vy, vw, vh);
    glDepthMask(GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    gluPerspective(getparam_fov(), (scalar_t)width / height, NEAR_CLIP_DIST,
                   getparam_forward_clip_distance() + 5.0);
    glMatrixMode(GL_MODELVIEW); glPushMatrix();
    saved_race = g_game.race;
    g_game.race.course = preview_display_course;
    g_game.race.conditions = preview_display_conditions;
    g_game.race.mirrored = preview_display_mirrored;
    setup_fog();
    setup_view_matrix(&camera);
    setup_view_frustum(&camera, NEAR_CLIP_DIST, getparam_forward_clip_distance());
    draw_sky(camera.view.pos);
    draw_fog_plane();
    set_course_clipping(True);
    set_course_eye_point(camera.view.pos);
    setup_course_lighting();
    render_course();
    draw_trees();
    if (preview_display_conditions == RACE_CONDITIONS_RAIN || preview_display_conditions == RACE_CONDITIONS_STORM)
        draw_rainfall(&camera, preview_time, preview_display_conditions == RACE_CONDITIONS_STORM);
    g_game.race = saved_race;
    glMatrixMode(GL_MODELVIEW); glPopMatrix();
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
    set_gl_options(GUI);
    ui_setup_display();
    return True;
}
