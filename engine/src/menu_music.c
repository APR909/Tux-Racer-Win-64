/* One shared menu track across the splash, main menu and selection screens. */
#include "tuxracer.h"
#include "audio.h"
#include "menu_music.h"
#include "menu_music_logic.h"
static int play_menu_context(const char *context)
{
    return play_music((char *)context);
}
void play_menu_music(void)
{
    menu_music_try(getparam_new_race_music(), play_menu_context);
}
