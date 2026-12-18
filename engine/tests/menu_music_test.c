#include <assert.h>
#include <string.h>
#include "../src/menu_music_logic.h"
static int count, available;
static int play(const char *name)
{
    ++count;
    if (!strcmp(name, "start_screen_revamp")) return available == 2;
    if (!strcmp(name, "start_screen")) return available != 0;
    assert(0); return 0;
}
int main(void)
{
    available = 2; count = 0; assert(menu_music_try(1, play) && count == 1);
    available = 1; count = 0; assert(menu_music_try(1, play) && count == 2);
    available = 2; count = 0; assert(menu_music_try(0, play) && count == 1);
    available = 0; count = 0; assert(!menu_music_try(1, play) && count == 2);
    available = 0; count = 0; assert(!menu_music_try(0, play) && count == 1);
    return 0;
}
