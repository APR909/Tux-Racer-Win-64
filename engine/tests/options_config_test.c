/* Separate invocations verify persistence of the in-game options. */
#define SDL_MAIN_HANDLED
#include "tuxracer.h"
#include "game_config.h"

game_data_t g_game;
int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    Tcl_FindExecutable(argv[0]);
    g_game.tcl_interp = Tcl_CreateInterp();
    init_game_configuration();
    if (!strcmp(argv[1], "defaults")) {
        read_config_file();
        if (getparam_x_resolution() != 1280 || getparam_y_resolution() != 720 || !getparam_new_race_music()) {
            fprintf(stderr, "Fresh defaults are incorrect\n"); return 1;
        }
    } else if (!strcmp(argv[1], "write")) {
        setparam_new_race_music(False);
        setparam_x_resolution(800); setparam_y_resolution(600);
        setparam_bunny_snowfall(False);
        setparam_draw_particles(False);
        setparam_ui_snow(True);
        setparam_menu_3d_background(False);
        setparam_menu_title_motion(False);
        setparam_bunny_hill_remaster(True);
        setparam_other_courses_remaster(False);
        setparam_realistic_models(False);
        setparam_music_volume(38);
        write_config_file();
    } else if (!strcmp(argv[1], "read")) {
        read_config_file();
        if (getparam_new_race_music() || getparam_x_resolution() != 800 || getparam_y_resolution() != 600 ||
            getparam_bunny_snowfall() || getparam_draw_particles() || !getparam_ui_snow() || getparam_menu_3d_background() || getparam_menu_title_motion() ||
            !getparam_bunny_hill_remaster() || getparam_other_courses_remaster() || getparam_realistic_models() || getparam_music_volume() != 38) {
            fprintf(stderr, "Option values were not restored\n");
            return 1;
        }
        puts("Game and effects options survived restart");
    } else return 2;
    Tcl_DeleteInterp(g_game.tcl_interp);
    return 0;
}
