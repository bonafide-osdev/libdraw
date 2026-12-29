//              ---- text.c ----
// this source code (making up part of the drawing library)
// is copyright 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#include "libdraw.h"

const draw_font *draw_font_for(u32 screen_width){
	return (screen_width >= 2560) ? &font_16x32 : (screen_width >= 1920) ? &font_12x24 : &font_8x16;
}

static void draw_char(const draw_picture *on, const draw_font *font, int x, int y, unsigned char c, draw_colour colour, draw_colour behind){
	const size_t bytes = (font->width + 7) / 8;
	const unsigned char *rows = font->chars + c * bytes * font->height;
	int width = font->width, height = font->height, x_moved, y_moved;
	if(!clip(&x, &y, &width, &height, on->width, on->height, &x_moved, &y_moved)){
		return;
	}
	for(int j = 0; j < height; j++){
		const unsigned char *from = rows + (j + y_moved) * bytes;
		draw_colour *to = on->pixels + (size_t)(y + j) * on->row + x;
		for(int i = 0; i < width; i++){
			const int at = i + x_moved;
			to[i] = (from[at / 8] & (0x80 >> (at % 8))) ? colour : behind;
		}
	}
}

void draw_text(const draw_picture *on, const draw_font *font, int x, int y, const char *text, size_t length, draw_colour colour, draw_colour behind){
	for(size_t i = 0; i < length && x < (int)on->width; i++, x += font->width){
		draw_char(on, font, x, y, text[i], colour, behind);
	}
}
