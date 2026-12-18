#ifndef TUXRACER_PERFORMANCE_STATS_H
#define TUXRACER_PERFORMANCE_STATS_H
#define PERF_SAMPLE_LIMIT 120
typedef struct { unsigned int frames, slow; double total_ms, max_ms; } perf_stats_t;
static void perf_stats_add(perf_stats_t *s, double seconds)
{
    double ms;
    if (s->frames >= PERF_SAMPLE_LIMIT) return;
    if (seconds < 0) seconds = 0;
    ms = seconds * 1000.0;
    ++s->frames;
    s->total_ms += ms;
    if (ms > s->max_ms) s->max_ms = ms;
    if (ms > 50.0) ++s->slow;
}
#endif
