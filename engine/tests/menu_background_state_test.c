/* No GL context: check real menu prepare scheduling with mocked course I/O. */
#define SDL_MAIN_HANDLED
#define load_course mock_menu_load_course
#define set_course_mirroring mock_menu_set_course_mirroring
#define loading_invalidate_cached_course mock_menu_invalidate
#define reset_time_step_clock mock_menu_reset_clock
#include "../src/menu_background.c"
#undef load_course
#undef set_course_mirroring
#undef loading_invalidate_cached_course
#undef reset_time_step_clock

game_data_t g_game;
static int loads, invalidations, clocks, unmirrors;
void mock_menu_load_course(char *course)
{
    if (strcmp(course, "bunny_hill") || g_game.race.conditions != RACE_CONDITIONS_SUNNY ||
        g_game.race.mirrored) abort();
    ++loads;
}
void mock_menu_set_course_mirroring(bool_t state) { if (state) abort(); ++unmirrors; }
void mock_menu_invalidate(void) { ++invalidations; }
void mock_menu_reset_clock(void) { ++clocks; }
int main(int argc, char **argv)
{
    race_data_t original;
    (void)argc;
    Tcl_FindExecutable(argv[0]);
    g_game.tcl_interp = Tcl_CreateInterp();
    init_game_configuration();
    setparam_data_dir("data");
    setparam_menu_3d_background(True);
    memset(&g_game.race, 0, sizeof(g_game.race));
    g_game.race.course = "contrib/ice_canyon";
    g_game.race.conditions = RACE_CONDITIONS_NIGHT;
    g_game.race.mirrored = True;
    g_game.time = 31.5;
    g_game.player[0].score = 1234;
    g_game.player[0].lives = 3;
    original = g_game.race;
    menu_background_reset();
    menu_background_prepare();
    if (loads != 1 || invalidations != 1 || unmirrors != 1 || clocks != 1 ||
        memcmp(&g_game.race, &original, sizeof(original)) || g_game.time != 31.5 ||
        g_game.player[0].score != 1234 || g_game.player[0].lives != 3) return 1;
    menu_background_prepare();
    if (loads != 1) return 2;
    menu_background_enter_main(True);
    menu_background_prepare();
    if (loads != 1 || invalidations != 1 || clocks != 1) return 5;
    menu_background_enter_main(False);
    menu_background_prepare();
    if (loads != 2 || invalidations != 2 || clocks != 2 || unmirrors != 2 ||
        memcmp(&g_game.race, &original, sizeof(original))) return 6;
    menu_background_reset();
    setparam_menu_3d_background(False);
    menu_background_prepare();
    if (loads != 2) return 3;
    setparam_menu_3d_background(True);
    setparam_data_dir("no_such_menu_background_data");
    menu_background_prepare();
    if (loads != 2 || memcmp(&g_game.race, &original, sizeof(original))) return 4;
    puts("Menu course reuse and invalidation preserve race state (no GL)");
    return 0;
}
