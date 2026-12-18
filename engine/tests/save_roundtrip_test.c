/* Separate write/read invocations exercise persistence across process restarts. */
#define SDL_MAIN_HANDLED
#define get_config_dir_name test_get_config_dir_name
#include "../src/save.c"
#undef get_config_dir_name
#include "../src/race_status.h"

game_data_t g_game;
int test_get_config_dir_name(char *buff, int len) {
    if (len < 7) return 1;
    strcpy(buff, "config"); return 0;
}

int main(int argc, char **argv) {
    scalar_t time;
    int fish, score;
    if (argc != 2) return 2;
    Tcl_FindExecutable(argv[0]);
    init_saved_games();
    init_high_scores();
    {
        int index = -1;
        if (get_sav_index("", &index) || get_sav_index("v", &index) ||
            get_sav_index("av", &index) || get_sav_index("sav", &index) ||
            !get_sav_index("player.sav", &index) || index != 6) {
            fprintf(stderr, "Invalid save filename handling\n");
            return 1;
        }
    }
    if (!strcmp(argv[1], "write")) {
        /* Contains CR, LF, and Windows text-mode EOF byte 0x1a. */
        set_saved_race_results("player", "Event", "Cup", "Race", DIFFICULTY_LEVEL_EASY, 27.5, 23, 0x1a0d0a);
        set_last_completed_cup("player", "Event", DIFFICULTY_LEVEL_EASY, "Cup");
        set_last_completed_cup("player", "Event", DIFFICULTY_LEVEL_HARD, "Hard Cup");
        if (!set_saved_cup_progress("player", "Event", "Other Cup", DIFFICULTY_LEVEL_NORMAL, "First", 3) ||
            !set_saved_cup_progress("player", "Event", "Empty Cup", DIFFICULTY_LEVEL_EASY, "", 2) ||
            !set_saved_cup_progress("player", "Event", "Cleared", DIFFICULTY_LEVEL_EASY, "First", 1)) return 2;
        clear_saved_cup_progress("player", "Event", "Cleared", DIFFICULTY_LEVEL_EASY);
        write_saved_games();
        set_high_score("Event", "Cup", "player", 0x1a0d0a);
        write_high_scores();
        return 0;
    }
    if (!strcmp(argv[1], "read")) {
        char *cup = NULL;
        char *last_race = NULL;
        int lives = 0;
        if (!get_last_completed_cup("player", "Event", DIFFICULTY_LEVEL_HARD, &cup) || strcmp(cup, "Hard Cup")) {
            fprintf(stderr, "Cup completion in another difficulty did not survive restart\n"); return 1;
        }
        if (!get_saved_cup_progress("player", "Event", "Other Cup", DIFFICULTY_LEVEL_NORMAL, &last_race, &lives) ||
            strcmp(last_race, "First") || lives != 3 ||
            get_saved_cup_progress("player", "Event", "Other Cup", DIFFICULTY_LEVEL_EASY, &last_race, &lives) ||
            !get_saved_cup_progress("player", "Event", "Empty Cup", DIFFICULTY_LEVEL_EASY, &last_race, &lives) ||
            strcmp(last_race, "") || lives != 2 ||
            get_saved_cup_progress("player", "Event", "Cleared", DIFFICULTY_LEVEL_EASY, &last_race, &lives)) {
            fprintf(stderr, "Partial cup progress or lives did not survive restart\n"); return 1;
        }
        char *high_player = NULL;
        int high_score = 0;
        if (!get_high_score("Event", "Cup", &high_player, &high_score) ||
            strcmp(high_player, "player") || high_score != 0x1a0d0a) {
            fprintf(stderr, "High score did not survive restart\n");
            return 1;
        }
        if (!get_saved_race_results("player", "Event", "Cup", "Race", DIFFICULTY_LEVEL_EASY, &time, &fish, &score) ||
            time != 27.5 || fish != 23 || score != 0x1a0d0a ||
            !get_last_completed_cup("player", "Event", DIFFICULTY_LEVEL_EASY, &cup) || strcmp(cup, "Cup")) {
            fprintf(stderr, "Saved race or cup did not survive restart\n");
            return 1;
        }
        if (!get_incomplete_race_result(True, 3, "player", "Event", "Cup", "Race",
                                        DIFFICULTY_LEVEL_EASY, &time, &fish, &score) ||
            time != 27.5 || fish != 23 || score != 0x1a0d0a ||
            get_incomplete_race_result(False, 3, "player", "Event", "Cup", "Race",
                                       DIFFICULTY_LEVEL_EASY, &time, &fish, &score) ||
            get_incomplete_race_result(True, 3, "player", "Event", "Cup", "Other",
                                       DIFFICULTY_LEVEL_EASY, &time, &fish, &score) ||
            !get_incomplete_race_result(False, 0, "player", "Event", "Cup", "Race",
                                        DIFFICULTY_LEVEL_EASY, &time, &fish, &score)) {
            fprintf(stderr, "Incomplete race result visibility failed\n");
            return 1;
        }
        puts("Race score and cup progress survived restart");
        return 0;
    }
    return 2;
}
