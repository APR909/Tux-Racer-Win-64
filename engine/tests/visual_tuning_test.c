#include <assert.h>
#include "../src/visual_tuning.h"

int main(void)
{
    assert(visual_tuned_ambient(0.0f) == 0.0f);
    assert(visual_tuned_ambient(0.5f) > 0.519f);
    assert(visual_tuned_ambient(0.5f) < 0.521f);
    assert(visual_tuned_ambient(1.0f) == 1.0f);
    return 0;
}
