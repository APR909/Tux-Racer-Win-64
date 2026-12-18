/* Drive the real post-race selection code with the actual tournament parser. */
#define SDL_MAIN_HANDLED
/* The course parser binds icons; a headless test has no GL textures. */
#define bind_texture test_bind_texture
#include "../src/course_mgr.c"
#undef bind_texture
bool_t test_bind_texture(char *binding, char *name) { (void)binding; (void)name; return True; }
#include "../src/race_select.c"
#include "textures.h"

game_data_t g_game;

int main(int argc, char **argv)
{
    const char *script =
        "tux_events {{-name Event -icon noicon -cups {{-name Cup -icon noicon -races {"
        "{-course bunny_hill -name First -description test -herring {23 23 23 23} -time {37 35 32 30} -score {0 0 0 0} -mirrored no -conditions sunny -windy no -snowing no} "
        "{-course twisty_slope -name Second -description test -herring {24 24 24 24} -time {43 40 34 31.5} -score {0 0 0 0} -mirrored no -conditions sunny -windy no -snowing no} "
        "{-course bumpy_ride -name Third -description test -herring {18 18 18 18} -time {35 30 28 27} -score {0 0 0 0} -mirrored no -conditions sunny -windy no -snowing no}"
        "}}}}}";
    list_elem_t first, second, third;
    scalar_t time;
    int fish, score;
    (void)argc;
    Tcl_FindExecutable(argv[0]);
    g_game.tcl_interp = Tcl_CreateInterp();
    init_game_configuration();
    init_textures();
    init_course_manager();
    init_saved_games();
    register_course_manager_callbacks(g_game.tcl_interp);
    if (Tcl_Eval(g_game.tcl_interp, script) != TCL_OK) {
        fprintf(stderr, "Cannot set up tournament: %s\n", Tcl_GetStringResult(g_game.tcl_interp)); return 1;
    }
    g_game.current_event = "Event"; g_game.current_cup = "Cup";
    g_game.practicing = False; g_game.difficulty = DIFFICULTY_LEVEL_NORMAL;
    plyr = &g_game.player[0]; plyr->name = "player"; plyr->lives = 4;
    event_data = get_list_elem_data(get_event_by_name(g_game.current_event));
    cup_data = get_list_elem_data(get_event_cup_by_name(event_data, g_game.current_cup));
    race_list = get_cup_race_list(cup_data);
    first = get_list_head(race_list); second = get_next_list_elem(race_list, first);
    third = get_next_list_elem(race_list, second);
    cur_elem = first; last_completed_race = NULL; cup_complete = False;
    g_game.race = *(race_data_t *)get_list_elem_data(first);
    g_game.race_aborted = False; g_game.time = 34.0; plyr->herring = 23; plyr->score = 5000;
    if (!is_current_race_first_incomplete() || !was_current_race_won()) return 2;
    process_finished_race();
    if (cur_elem != second || last_completed_race != first || !is_current_race_first_incomplete() || plyr->lives != 4) {
        fprintf(stderr, "Second race was not unlocked after winning first\n"); return 3;
    }
    if (!get_saved_race_results("player", "Event", "Cup", "First", g_game.difficulty, &time, &fish, &score) ||
        time != 34.0 || fish != 23 || score != 5000) {
        fprintf(stderr, "Winning race result was not recorded\n"); return 4;
    }
    /* Simulate Back to the event menu and re-entering this cup. */
    cur_elem = first; last_completed_race = NULL; plyr->lives = INIT_NUM_LIVES;
    restore_cup_progress();
    if (cur_elem != second || last_completed_race != first || plyr->lives != 4 ||
        !is_current_race_first_incomplete()) {
        fprintf(stderr, "Cup progress lost after returning to event menu\n"); return 8;
    }
    cur_elem = third;
    if (is_current_race_first_incomplete()) { fprintf(stderr, "Third race unlocked early\n"); return 5; }
    cur_elem = second;
    g_game.race = *(race_data_t *)get_list_elem_data(second);
    g_game.time = 42; plyr->herring = 24; plyr->score = 5000;
    if (was_current_race_won()) return 6;
    process_finished_race();
    if (cur_elem != second || last_completed_race != first || plyr->lives != 3) {
        fprintf(stderr, "Failed race incorrectly advanced\n"); return 7;
    }
    cur_elem = first; last_completed_race = NULL; plyr->lives = INIT_NUM_LIVES;
    restore_cup_progress();
    if (cur_elem != second || last_completed_race != first || plyr->lives != 3) {
        fprintf(stderr, "Failed attempt or remaining lives lost on re-entry\n"); return 9;
    }
    g_game.race_aborted = True;
    plyr->lives = 1;
    process_finished_race();
    cur_elem = first; last_completed_race = NULL; plyr->lives = INIT_NUM_LIVES;
    restore_cup_progress();
    if (cur_elem != first || last_completed_race != NULL || plyr->lives != INIT_NUM_LIVES) {
        fprintf(stderr, "Exhausted cup should restart rather than retain progress\n"); return 10;
    }
    puts("Tournament victory, re-entry, lives and failure paths passed (no UI/GL)");
    return 0;
}
