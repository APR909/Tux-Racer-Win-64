"""Guard against putting the selected-course preview back into the thumbnail."""
from pathlib import Path

source = (Path(__file__).resolve().parents[1] / "engine/src/race_select.c").read_text()
loop = source.split("static void race_select_loop( scalar_t time_step )\n{", 1)[1].split("static void race_select_term", 1)[0]
assert "race_preview_draw(0, 0, getparam_x_resolution(), getparam_y_resolution(), time_step)" in loop
assert loop.index("race_preview_sync(time_step)") < loop.index("race_preview_draw(")
assert loop.index("race_preview_draw(") < loop.index("ui_draw_menu_decorations()") < loop.index("ui_draw();")
assert loop.index("winsys_swap_buffers()") < loop.index("race_preview_prepare()")
assert loop.count("race_preview_draw(") == 1
print("Selected course background is full-screen, behind the menu, and prepared after swap")
