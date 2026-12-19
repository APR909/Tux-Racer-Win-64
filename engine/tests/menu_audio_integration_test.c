/* Exercise the actual Tcl bindings, engine selection and SDL_mixer playback. */
#define SDL_MAIN_HANDLED
#include "tuxracer.h"
#include "audio.h"
#include "audio_data.h"
#include "menu_music.h"
#include <SDL2/SDL.h>

game_data_t g_game;
int main(int argc, char **argv)
{
    FILE *file;
    char script[65536];
    char *start, *end;
    size_t n;
    (void)argc;
    SDL_SetMainReady();
    SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
    Tcl_FindExecutable(argv[0]);
    g_game.tcl_interp = Tcl_CreateInterp();
    init_game_configuration();
    setparam_no_audio(False);
    setparam_music_enabled(True);
    init_audio_data();
    init_audio();
    if (!is_audio_open()) { fprintf(stderr, "Dummy audio unavailable\n"); return 1; }
    register_sound_tcl_callbacks(g_game.tcl_interp);
    register_sound_data_tcl_callbacks(g_game.tcl_interp);
    /* Normalize Windows CRLF before evaluating this raw Tcl script buffer. */
    file = fopen("tuxracer_init.tcl", "r");
    if (!file) { fprintf(stderr, "Missing startup script\n"); return 1; }
    n = fread(script, 1, sizeof(script)-1, file); fclose(file); script[n] = '\0';
    start = strstr(script, "# Set Up Music");
    end = strstr(script, "# Set Up Sounds");
    if (!start || !end || end <= start) return 1;
    *end = '\0';
    if (Tcl_Eval(g_game.tcl_interp, start) != TCL_OK) {
        fprintf(stderr, "Music startup Tcl failed: %s\n", Tcl_GetStringResult(g_game.tcl_interp)); return 1;
    }
    setparam_new_race_music(True);
    play_menu_music();
    if (!is_music_playing() || !get_music_playing_status("start_screen_revamp") ||
        get_music_playing_status("start_screen")) {
        fprintf(stderr, "Revamp was not selected\n"); return 1;
    }
    setparam_new_race_music(False);
    play_menu_music();
    if (!is_music_playing() || !get_music_playing_status("start_screen") ||
        get_music_playing_status("start_screen_revamp")) {
        fprintf(stderr, "Original was not selected when disabled\n"); return 1;
    }
    setparam_new_race_music(True);
    bind_music_to_context("start_screen_revamp", NULL, 0);
    play_menu_music();
    if (!is_music_playing() || !get_music_playing_status("start_screen")) {
        fprintf(stderr, "Original fallback did not play\n"); return 1;
    }
    play_music(NULL);
    shutdown_audio();
    Tcl_DeleteInterp(g_game.tcl_interp);
    puts("Actual startup Tcl and engine select, toggle and fall back correctly with SDL dummy audio");
    return 0;
}
