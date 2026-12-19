/* Exercise actual SDL_mixer loading and playback with its dummy audio driver. */
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <stdio.h>
int main(void)
{
    const char *paths[] = {
        "../../data/music/start1-jt-remastered.ogg",
        "../../data/music/options1-jt-remastered.ogg",
        "../../data/music/race1-jt-remastered.ogg",
        "../../data/music/race2-jt-remastered.ogg",
        "../../data/music/wonrace1-jt-remastered.ogg",
        "../../data/music/start1-jt.wav",
        "../../data/music/start1-revamp.wav",
        "../../data/music/options1-jt.wav",
        "../../data/music/race1-jt.wav",
        "../../data/music/race2-jt.wav",
        "../../data/music/wonrace1-jt.wav",
        "../../data/music/race-remix-1.wav",
        "../../data/music/race-remix-2.wav",
        "../../data/music/race-remix-3.wav"};
    unsigned i;
    SDL_SetMainReady();
    SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
    if (SDL_Init(SDL_INIT_AUDIO) < 0 || Mix_OpenAudio(44100, AUDIO_S16SYS, 2, 1024) < 0) {
        fprintf(stderr, "Audio init failed: %s / %s\n", SDL_GetError(), Mix_GetError()); return 1;
    }
    for (i=0; i<sizeof(paths)/sizeof(paths[0]); ++i) {
        Mix_Music *music = Mix_LoadMUS(paths[i]);
        if (!music) { fprintf(stderr,"Cannot load %s: %s\n",paths[i], Mix_GetError()); return 1; }
        if (Mix_PlayMusic(music, -1) < 0) { fprintf(stderr,"Cannot play %s: %s\n",paths[i], Mix_GetError()); return 1; }
        SDL_Delay(100);
        if (!Mix_PlayingMusic()) { fprintf(stderr,"Stopped unexpectedly: %s\n",paths[i]); return 1; }
        Mix_PauseMusic();
        if (!Mix_PausedMusic()) { fprintf(stderr,"Cannot pause %s\n",paths[i]); return 1; }
        Mix_ResumeMusic();
        Mix_HaltMusic();
        Mix_FreeMusic(music);
        printf("Loaded, played and paused %s\n", paths[i]);
    }
    {
        Mix_Chunk *cue = Mix_LoadWAV("../../data/sounds/fish_goal.wav");
        int channel;
        if (!cue) { fprintf(stderr, "Cannot load fish cue: %s\n", Mix_GetError()); return 1; }
        channel = Mix_PlayChannel(-1, cue, 0);
        if (channel < 0) { fprintf(stderr, "Cannot play fish cue: %s\n", Mix_GetError()); return 1; }
        SDL_Delay(50);
        Mix_HaltChannel(channel);
        Mix_FreeChunk(cue);
        puts("Loaded and played fish requirement cue");
    }
    {
        const char *sound_paths[] = {
            "../../data/sounds/tux_snow_slide.wav",
            "../../data/sounds/tux_on_snow1.wav"};
        unsigned j;
        for (j = 0; j < sizeof(sound_paths) / sizeof(sound_paths[0]); ++j) {
            Mix_Chunk *sound = Mix_LoadWAV(sound_paths[j]);
            int channel;
            if (!sound) { fprintf(stderr, "Cannot load %s: %s\n", sound_paths[j], Mix_GetError()); return 1; }
            channel = Mix_PlayChannel(-1, sound, 0);
            if (channel < 0) { fprintf(stderr, "Cannot play %s: %s\n", sound_paths[j], Mix_GetError()); return 1; }
            SDL_Delay(50);
            Mix_HaltChannel(channel);
            Mix_FreeChunk(sound);
            printf("Loaded and played %s\n", sound_paths[j]);
        }
    }
    Mix_CloseAudio(); SDL_Quit(); return 0;
}
