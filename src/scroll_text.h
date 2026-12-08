#pragma once
#include <gui/canvas.h>

/* Menu rows contain at most 32 bytes. Rendering needs no heap allocations. */
void fw_scroll_text_draw(Canvas*, int32_t x, int32_t y, size_t width,
                         const char* text, uint32_t scroll);
