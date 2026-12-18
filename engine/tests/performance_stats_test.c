#include <assert.h>
#include "../src/performance_stats.h"
int main(void)
{
    perf_stats_t s = {0};
    unsigned i;
    perf_stats_add(&s, -1);
    perf_stats_add(&s, 0.016);
    perf_stats_add(&s, 0.051);
    assert(s.frames == 3 && s.slow == 1 && s.max_ms > 50.9 && s.max_ms < 51.1);
    assert(s.total_ms > 66.9 && s.total_ms < 67.1);
    for (i = 0; i < 200; ++i) perf_stats_add(&s, 0.001);
    assert(s.frames == PERF_SAMPLE_LIMIT && s.slow == 1);
    return 0;
}
