/* Separate write/read invocations exercise persistence across process restarts. */
#include "tuxracer.h"
#include "save.h"

int get_config_dir_name(char *buff, int len) {
    if (len < 7) return 1;
    strcpy(buff, "config"); return 0;
}
void print_warning(int level, char *fmt, ...) { (void)level; (void)fmt; }
void print_debug(debug_mode_t mode, char *fmt, ...) { (void)mode; (void)fmt; }
void handle_system_error(int code, char *fmt, ...) { (void)fmt; exit(code); }

int main(int argc, char **argv) {
    scalar_t time;
    int fish, score;
    if (argc != 2) return 2;
    Tcl_FindExecutable(argv[0]);
    init_saved_games();
    if (!strcmp(argv[1], "write")) {
        /* Contains CR, LF, and Windows text-mode EOF byte 0x1a. */
        set_saved_race_results("player", "Event", "Cup", "Race", DIFFICULTY_LEVEL_EASY, 27.5, 23, 0x1a0d0a);
        set_last_completed_cup("player", "Event", DIFFICULTY_LEVEL_EASY, "Cup");
        write_saved_games();
        return 0;
    }
    if (!strcmp(argv[1], "read")) {
        char *cup = NULL;
        if (!get_saved_race_results("player", "Event", "Cup", "Race", DIFFICULTY_LEVEL_EASY, &time, &fish, &score) ||
            time != 27.5 || fish != 23 || score != 0x1a0d0a ||
            !get_last_completed_cup("player", "Event", DIFFICULTY_LEVEL_EASY, &cup) || strcmp(cup, "Cup")) {
            fprintf(stderr, "Saved race or cup did not survive restart\n");
            return 1;
        }
        puts("Race score and cup progress survived restart");
        return 0;
    }
    return 2;
}
