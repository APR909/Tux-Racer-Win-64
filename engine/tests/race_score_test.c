/* Exercise the actual race parser, including all four score requirements. */
#define SDL_MAIN_HANDLED
#include "../src/course_mgr.c"

game_data_t g_game;

int main(int argc, char **argv)
{
    Tcl_Interp *ip;
    race_data_t *race;
    char *error = NULL;
    int expected[] = {1, 234, 5678, 90123};
    int i;
    char input[] = "-course bunny_hill -name Test -description test "
        "-herring {1 2 3 4} -time {37 35 32 30} -score {1 234 5678 90123} "
        "-mirrored yes -conditions night -windy yes -snowing yes";
    (void)argc;
    Tcl_FindExecutable(argv[0]);
    ip = Tcl_CreateInterp();
    race = create_race_data(ip, input, &error);
    if (!race) { fprintf(stderr, "Race parser failed: %s\n", error); return 1; }
    for (i = 0; i < DIFFICULTY_NUM_LEVELS; ++i) {
        if (race->score_req[i] != expected[i]) {
            fprintf(stderr, "Wrong score requirement at %d: %d\n", i, race->score_req[i]);
            return 1;
        }
    }
    if (!race->mirrored || race->conditions != RACE_CONDITIONS_NIGHT || !race->windy || !race->snowing) {
        fprintf(stderr, "Race flags changed during parsing\n");
        return 1;
    }
    free(race->course); free(race->name); free(race->description); free(race);
    {
        const char *names[] = {"rain", "storm"};
        race_conditions_t values[] = {RACE_CONDITIONS_RAIN, RACE_CONDITIONS_STORM};
        for (i=0; i<2; ++i) {
            char weather_input[256];
            snprintf(weather_input, sizeof(weather_input),
                "-course bunny_hill -name Test -description test -herring {1 2 3 4} "
                "-time {37 35 32 30} -score {1 2 3 4} -conditions %s", names[i]);
            race = create_race_data(ip, weather_input, &error);
            if (!race || race->conditions != values[i]) {
                fprintf(stderr, "Weather parser failed for %s: %s\n", names[i], error ? error : "wrong value"); return 1;
            }
            free(race->course); free(race->name); free(race->description); free(race);
        }
    }
    Tcl_DeleteInterp(ip);
    puts("Race score requirements and weather parser tests passed");
    return 0;
}
