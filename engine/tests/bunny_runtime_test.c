/* Headless integration: real Tcl config/light/fog callbacks and SGI decoder.
   GL texture upload/drawing remains untested; callbacks below replace it. */
#define SDL_MAIN_HANDLED
#include "tuxracer.h"
#include "game_config.h"
#include "lights.h"
#include "fog.h"
#include "image.h"
#include "course_load.h"
#include "course_quad.h"
#include "textures.h"

game_data_t g_game;
static int image_count;

static int load_image_cb(ClientData unused, Tcl_Interp *ip, int argc, const char **argv)
{
    const char *path;
    IMAGE *image;
    (void)unused;
    if (argc == 2) path = argv[1];
    else if (argc == 4) path = argv[2];
    else { Tcl_SetResult(ip, "unexpected image command arguments", TCL_STATIC); return TCL_ERROR; }
    image = ImageLoad((char *)path);
    if (!image || !((image->sizeX == 512 && image->sizeY == 512) ||
                    (image->sizeX == 1024 && image->sizeY == 1024)) ||
        (image->sizeZ != 3 && image->sizeZ != 4)) {
        Tcl_AppendResult(ip, "Cannot decode pilot image: ", path, NULL);
        if (image) { free(image->data); free(image); }
        return TCL_ERROR;
    }
    image_count++;
    free(image->data);
    free(image);
    return TCL_OK;
}
static int bind_cb(ClientData unused, Tcl_Interp *ip, int argc, const char **argv)
{
    (void)unused; (void)argv;
    if (argc != 3) { Tcl_SetResult(ip, "invalid binding", TCL_STATIC); return TCL_ERROR; }
    return TCL_OK;
}
int main(int argc, char **argv)
{
    Tcl_Interp *ip;
    const char *weather[] = {"sunny", "cloudy", "night", "rain", "storm"};
    int i;
    (void)argc;
    Tcl_FindExecutable(argv[0]);
    ip = Tcl_CreateInterp();
    g_game.tcl_interp = ip;
    {
        IMAGE *fish = ImageLoad("data/courses/common/herring_standard.rgb");
        IMAGE *cloud = ImageLoad("data/remaster/cloud_puff.rgb");
        if (!fish || !cloud || fish->sizeX != 256 || fish->sizeY != 256 || fish->sizeZ != 4 ||
            cloud->sizeX != 256 || cloud->sizeY != 256 || cloud->sizeZ != 4) {
            fprintf(stderr, "Fish/cloud SGI decoding failed\n"); return 1;
        }
        free(fish->data); free(fish); free(cloud->data); free(cloud);
    }
    {
        IMAGE *arena = ImageLoad("data/remaster/arena_logo.rgb");
        if (!arena || arena->sizeX != 512 || arena->sizeY != 512 || arena->sizeZ != 4) {
            fprintf(stderr, "Arena logo SGI decoding failed\n"); return 1;
        }
        free(arena->data);
        free(arena);
    }
    {
        IMAGE *logo = ImageLoad("data/remaster/menu_title_hd.rgb");
        if (!logo || logo->sizeX != 1024 || logo->sizeY != 512 || logo->sizeZ != 4) {
            fprintf(stderr, "HD menu logo SGI decoding failed\n"); return 1;
        }
        free(logo->data);
        free(logo);
    }
    /* Match main.c: no Tcl_Init, hence no Tcl startup-script math functions. */
    init_game_configuration();
    register_game_config_callbacks(ip);
    register_course_light_callbacks(ip);
    register_fog_callbacks(ip);
    Tcl_CreateCommand(ip, "tux_snow_tex", load_image_cb, NULL, NULL);
    Tcl_CreateCommand(ip, "tux_ice_tex", load_image_cb, NULL, NULL);
    Tcl_CreateCommand(ip, "tux_load_texture", load_image_cb, NULL, NULL);
    Tcl_CreateCommand(ip, "tux_bind_texture", bind_cb, NULL, NULL);
    if (Tcl_Eval(ip, "cd data/courses/bunny_hill; proc tux_get_race_conditions {} {return $::weather}") != TCL_OK) {
        fprintf(stderr, "Setup failed: %s\n", Tcl_GetStringResult(ip)); return 1;
    }
    Tcl_SetVar(ip, "tux_remaster_course", "bunny_hill", TCL_GLOBAL_ONLY);
    for (i = 0; i < 5; i++) {
        image_count = 0;
        Tcl_SetVar(ip, "weather", weather[i], TCL_GLOBAL_ONLY);
        if (Tcl_EvalFile(ip, "remaster/visuals.tcl") != TCL_OK) {
            fprintf(stderr, "%s profile failed: %s\n", weather[i], Tcl_GetStringResult(ip));
            return 1;
        }
        if (image_count != ((i == 0 || i >= 3) ? 9 : 3)) {
            fprintf(stderr, "%s profile decoded %d images\n", weather[i], image_count);
            return 1;
        }
    }
    /* Check asset resolution from all twelve bundled course directories in
       the same bare Tcl interpreter used above; never load arbitrary maps. */
    {
        const char *others[] = {"bumpy_ride", "frozen_river", "path_of_daggers", "twisty_slope",
            "contrib/downhill_fear", "contrib/ice_canyon", "contrib/ingos_speedway",
            "contrib/jools_big_mountain", "contrib/nebula", "contrib/penguins_cant_fly",
            "contrib/sentinel_towers", "contrib/twin_paths"};
        unsigned int c;
        if (Tcl_Eval(ip, "cd ../..") != TCL_OK) return 1; /* data/ */
        for (c = 0; c < sizeof(others)/sizeof(others[0]); ++c) {
            char cmd[256];
            snprintf(cmd, sizeof(cmd), "cd courses/%s; cd %s", others[c],
                     strncmp(others[c], "contrib/", 8) == 0 ? "../../bunny_hill" : "../bunny_hill");
            if (Tcl_Eval(ip, cmd) != TCL_OK) {
                fprintf(stderr, "%s asset directory: %s\n", others[c], Tcl_GetStringResult(ip)); return 1;
            }
            Tcl_SetVar(ip, "weather", "sunny", TCL_GLOBAL_ONLY);
            Tcl_SetVar(ip, "tux_remaster_course", others[c], TCL_GLOBAL_ONLY);
            image_count = 0;
            if (Tcl_EvalFile(ip, "remaster/visuals.tcl") != TCL_OK || image_count != 9) {
                fprintf(stderr, "%s shared profile failed: %s (images: %d)\n",
                        others[c], Tcl_GetStringResult(ip), image_count); return 1;
            }
            if (Tcl_Eval(ip, "cd ../..") != TCL_OK) return 1;
        }
        if (Tcl_Eval(ip, "cd courses/bunny_hill") != TCL_OK) return 1;
        Tcl_UnsetVar(ip, "tux_remaster_course", TCL_GLOBAL_ONLY);
    }
    /* Also exercise the sunny profile without models and with a short clip. */
    setparam_realistic_models(False);
    setparam_forward_clip_distance(10);
    Tcl_SetVar(ip, "weather", "sunny", TCL_GLOBAL_ONLY);
    image_count = 0;
    if (Tcl_EvalFile(ip, "remaster/visuals.tcl") != TCL_OK || image_count != 8) {
        fprintf(stderr, "Sunny profile without models failed: %s (images: %d)\n",
                Tcl_GetStringResult(ip), image_count);
        return 1;
    }
    /* The quadtree looks up terrain texture bindings during construction. */
    init_textures();
    /* Exercise the real course decoder and quadtree setup, including the
       increased static detail used by the remaster. No OpenGL context needed. */
    fprintf(stderr, "MARK registering course callbacks\n"); fflush(stderr);
    register_course_load_tcl_callbacks(ip);
    fprintf(stderr, "MARK decoding course maps\n"); fflush(stderr);
    if (Tcl_Eval(ip, "tux_course_dim 90 480 55 470; tux_angle 25; "
                     "tux_elev_scale 7; tux_elev elev.rgb; tux_terrain terrain.rgb") != TCL_OK) {
        fprintf(stderr, "Course maps failed: %s\n", Tcl_GetStringResult(ip)); return 1;
    }
    /* A mismatched terrain bitmap is a recoverable course error; exercise the
       rejection path after a valid map load so image cleanup is covered. */
    if (Tcl_Eval(ip, "tux_terrain ../common/snow.rgb") != TCL_ERROR ||
        strstr(Tcl_GetStringResult(ip), "same dimensions") == NULL) {
        fprintf(stderr, "Mismatched terrain image was not rejected cleanly: %s\n",
                Tcl_GetStringResult(ip));
        return 1;
    }
    {
        int nx, ny, variant, step;
        point_t view;
        get_course_divisions(&nx, &ny);
        if (nx != 90 || ny != 240) { fprintf(stderr, "Unexpected course dimensions\n"); return 1; }
        g_game.race.course = "bunny_hill";
        view.x = 45; view.y = 10; view.z = -3;
        for (variant = 0; variant < 2; ++variant) {
            fprintf(stderr, "MARK quadtree variant %d start\n", variant); fflush(stderr);
            setparam_bunny_hill_remaster(variant);
            init_course_quadtree(get_course_elev_data(), nx, ny,
                                 90.0 / (nx-1), -480.0 / (ny-1), view, 75.0);
            fprintf(stderr, "MARK quadtree variant %d initialized\n", variant); fflush(stderr);
            for (step = 0; step < 12; ++step) {
                view.z = -3.0 - step * 35.0;
                update_course_quadtree(view, variant ? 112.5f : 75.0f);
            }
            fprintf(stderr, "MARK quadtree variant %d updates completed\n", variant); fflush(stderr);
            reset_course_quadtree();
            fprintf(stderr, "MARK quadtree variant %d freed\n", variant); fflush(stderr);
        }
    }
    Tcl_DeleteInterp(ip);
    puts("Tcl, pilot image decoding and Bunny Hill quadtree initialization passed (no GL)");
    return 0;
}
