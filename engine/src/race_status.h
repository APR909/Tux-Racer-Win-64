#ifndef TUXRACER_RACE_STATUS_H
#define TUXRACER_RACE_STATUS_H

/* An unfinished event race may still have a saved attempt. Do not present
   that attempt as a win or change which race is unlocked. */
static bool_t get_incomplete_race_result(bool_t first_incomplete, int lives,
                                         char *player, char *event, char *cup,
                                         char *race, difficulty_level_t difficulty,
                                         scalar_t *time, int *fish, int *score)
{
    if (lives > 0 && !first_incomplete) return False;
    return get_saved_race_results(player, event, cup, race, difficulty,
                                  time, fish, score);
}
#endif
