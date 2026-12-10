#pragma once

#include <lvgl.h>

namespace theme_selector {
void init(lv_obj_t * default_screen, lv_obj_t * selector_screen, bool filesystem_ready);
void update();
void toggle();
void focus_next();
void select_focused();
} // namespace theme_selector
