#ifndef TUXRACER_MENU_BACKGROUND_H
#define TUXRACER_MENU_BACKGROUND_H
void menu_background_reset(void);
/* Only the immediate splash -> main-menu transition can reuse the course. */
void menu_background_enter_main(bool_t from_splash);
void menu_background_draw(scalar_t time_step);
void menu_background_prepare(void);
/* Live selected-course background; fall back to the classic menu while loading. */
void race_preview_reset(void);
void race_preview_sync(scalar_t time_step);
void race_preview_prepare(void);
scalar_t race_preview_visibility(void);
bool_t race_preview_draw(int x, int y, int width, int height, scalar_t time_step);

#endif
