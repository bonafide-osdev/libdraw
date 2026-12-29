//              ---- screen.c ----
// this source code (making up part of the drawing library)
// is copyright 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#include "libdraw.h"

// 8 bits of a colour, as the screen has it
static inline u32 part(u32 value, u8 at, u8 bits){
	return ((bits < 8) ? value >> (8 - bits) : value << (bits - 8)) << at;
}

static inline u32 pixel(const struct screen_info *s, draw_colour c){
	return part((c >> 16) & 0xFF, s->red_at, s->red_bits) | part((c >> 8) & 0xFF, s->green_at, s->green_bits) |
		part(c & 0xFF, s->blue_at, s->blue_bits);
}

static bool colour_fits(u8 at, u8 bits, u32 pixel_bits){
	return bits > 0 && bits <= 16 && at + bits <= pixel_bits;
}

bool draw_can_show(const struct screen_info *s){
	return s->size >= sizeof(*s) && (s->bits == 15 || s->bits == 16 || s->bits == 24 || s->bits == 32) &&
		s->width > 0 && s->width <= 0x4000 && s->height > 0 && s->height <= 0x4000 &&
		s->pitch >= s->width * ((s->bits + 7) / 8) && s->pitch <= 0x40000 &&
		colour_fits(s->red_at, s->red_bits, s->bits) && colour_fits(s->green_at, s->green_bits, s->bits) &&
		colour_fits(s->blue_at, s->blue_bits, s->bits);
}

void draw_show(const struct screen_info *s, volatile void *memory, int x, int y, const draw_picture *from, int from_x, int from_y, int width, int height){
	int x_moved, y_moved;
	if(!clip(&from_x, &from_y, &width, &height, from->width, from->height, &x_moved, &y_moved)){
		return;
	}
	x += x_moved;
	y += y_moved;
	if(!clip(&x, &y, &width, &height, s->width, s->height, &x_moved, &y_moved)){
		return;
	}
	from_x += x_moved;
	from_y += y_moved;
	const size_t bytes = (s->bits + 7) / 8;
	const bool same = (bytes == 4 && s->red_at == 16 && s->green_at == 8 && s->blue_at == 0 &&
		s->red_bits == 8 && s->green_bits == 8 && s->blue_bits == 8);
	for(int j = 0; j < height; j++){
		const draw_colour *row = from->pixels + (size_t)(from_y + j) * from->row + from_x;
		volatile u8 *to = (volatile u8 *)memory + (size_t)(y + j) * s->pitch + x * bytes;
		// (it's only ever written to: reading a screen's memory is very slow)
		if(same){
			for(int i = 0; i < width; i++) ((volatile u32 *)to)[i] = row[i];
		}else if(bytes == 4){
			for(int i = 0; i < width; i++) ((volatile u32 *)to)[i] = pixel(s, row[i]);
		}else if(bytes == 2){
			for(int i = 0; i < width; i++) ((volatile u16 *)to)[i] = pixel(s, row[i]);
		}else{
			for(int i = 0; i < width; i++){
				const u32 p = pixel(s, row[i]);
				to[i * 3] = p;
				to[i * 3 + 1] = p >> 8;
				to[i * 3 + 2] = p >> 16;
			}
		}
	}
}
