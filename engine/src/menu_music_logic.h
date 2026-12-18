#ifndef TUXRACER_MENU_MUSIC_LOGIC_H
#define TUXRACER_MENU_MUSIC_LOGIC_H
/* Prefer the variant, but fall back to the original if unavailable. */
static int menu_music_try(int enabled, int (*play)(const char *))
{
    if (enabled && play("start_screen_revamp")) return 1;
    return play("start_screen");
}
#endif
