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
static int loads, invalidations, clocks, unmirrors, mirrors;
static const char *expected_course = "bunny_hill";
static race_conditions_t expected_conditions = RACE_CONDITIONS_SUNNY;
void mock_menu_load_course(char *course)
{
    if (strcmp(course, expected_course) || g_game.race.conditions != expected_conditions ||
        g_game.race.mirrored) abort();
    ++loads;
}
void mock_menu_set_course_mirroring(bool_t state) { if (state) ++mirrors; else ++unmirrors; }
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
    setparam_data_dir("data");
    race_preview_reset();
    expected_course = "contrib/ice_canyon";
    expected_conditions = RACE_CONDITIONS_NIGHT;
    race_preview_sync(0);
    race_preview_sync(0.2); race_preview_prepare();
    if (loads != 2 || preview_loaded) return 7;
    race_preview_sync(0.2); race_preview_sync(0.2); race_preview_prepare();
    if (loads != 3 || invalidations != 3 || clocks != 3 || mirrors != 1 || !preview_loaded ||
        memcmp(&g_game.race, &original, sizeof(original)) || g_game.player[0].score != 1234) return 8;
    race_preview_prepare();
    if (loads != 3) return 9;
    race_preview_sync(.15); race_preview_sync(.15);
    if (race_preview_visibility() < .99) return 13;
    /* A changed selection retains the old scene while fading out. */
    g_game.race.course = "bunny_hill";
    g_game.race.conditions = RACE_CONDITIONS_RAIN;
    g_game.race.mirrored = False;
    expected_course = "bunny_hill"; expected_conditions = RACE_CONDITIONS_RAIN;
    race_preview_sync(0.1);
    if (!preview_loaded || race_preview_visibility() >= 1 || race_preview_visibility() <= 0 ||
        strcmp(preview_display_course, "contrib/ice_canyon")) return 10;
    /* Returning to the displayed course reverses the fade without loading. */
    g_game.race = original; race_preview_sync(.05);
    if (!preview_selection_is_displayed() || loads != 3 || race_preview_visibility() <= .6) return 14;
    g_game.race.course = "bunny_hill"; g_game.race.conditions = RACE_CONDITIONS_RAIN;
    g_game.race.mirrored = False; race_preview_sync(.05);
    race_preview_sync(.25); race_preview_sync(.25); race_preview_prepare();
    if (loads != 4 || !preview_loaded || strcmp(g_game.race.course, "bunny_hill") ||
        g_game.race.conditions != RACE_CONDITIONS_RAIN) return 11;
    setparam_menu_3d_background(False); race_preview_sync(1); race_preview_prepare();
    if (preview_loaded || loads != 4) return 12;
    puts("Menu and race preview scheduling preserve race state (no GL)");
    return 0;
}
