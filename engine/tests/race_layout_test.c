#include <assert.h>
#include "../src/race_select_layout.h"

int main(void)
{
    /* Leave room below the requirements baseline for glyph descenders. */
    assert(RACE_DESC_BOTTOM + RACE_DESC_EVENT_HEIGHT <= RACE_REQUIREMENTS_BASELINE - 4);
    assert(RACE_DESC_BOTTOM + RACE_DESC_ORIGINAL_HEIGHT - RACE_PREVIEW_EVENT_OFFSET <= RACE_REQUIREMENTS_BASELINE - 4);
    assert(RACE_REQUIREMENTS_BASELINE + 16 <= RACE_RESULT_BASELINE);
    /* At 640x480 the shifted preview stays above the bottom buttons. */
    assert(42 + RACE_DESC_BOTTOM - RACE_PREVIEW_EVENT_OFFSET >= 82);
    return 0;
}
