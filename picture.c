//              ---- picture.c ----
// this source code (making up part of the drawing library)
// is copyright 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#include "string.h"
#include "libdraw.h"

// One direction of clip
static bool clip_line(int *at, int *length, u32 size, int *moved){
	long long start = *at, end = (long long)*at + *length;
	*moved = 0;
	if(start < 0){
		*moved = -start;
		start = 0;
	}
	if(end > size){
		end = size;
	}
	if(*length <= 0 || end <= start){
		return false;
	}
	*at = start;
	*length = end - start;
	return true;
}

bool clip(int *x, int *y, int *width, int *height, u32 in_width, u32 in_height, int *x_moved, int *y_moved){
	return clip_line(x, width, in_width, x_moved) && clip_line(y, height, in_height, y_moved);
}

void draw_fill(const draw_picture *on, int x, int y, int width, int height, draw_colour colour){
	int x_moved, y_moved;
	if(!clip(&x, &y, &width, &height, on->width, on->height, &x_moved, &y_moved)){
		return;
	}
	for(int j = 0; j < height; j++){
		draw_colour *row = on->pixels + (size_t)(y + j) * on->row + x;
		for(int i = 0; i < width; i++){
			row[i] = colour;
		}
	}
}

// What of this rectangle is in both pictures ? false: nothing
static bool clip_both(const draw_picture *on, int *x, int *y, const draw_picture *from, int *from_x, int *from_y, int *width, int *height){
	int x_moved, y_moved;
	if(!clip(from_x, from_y, width, height, from->width, from->height, &x_moved, &y_moved)){
		return false;
	}
	*x += x_moved;
	*y += y_moved;
	if(!clip(x, y, width, height, on->width, on->height, &x_moved, &y_moved)){
		return false;
	}
	*from_x += x_moved;
	*from_y += y_moved;
	return true;
}

void draw_copy(const draw_picture *on, int x, int y, const draw_picture *from, int from_x, int from_y, int width, int height){
	if(!clip_both(on, &x, &y, from, &from_x, &from_y, &width, &height)){
		return;
	}
	// (they can be the same picture, so a row mustn't be written to before it's been copied)
	const bool up = (on->pixels == from->pixels && y > from_y);
	for(int j = 0; j < height; j++){
		const int r = up ? height - 1 - j : j;
		memmove(on->pixels + (size_t)(y + r) * on->row + x,
			from->pixels + (size_t)(from_y + r) * from->row + from_x, width * sizeof(draw_colour));
	}
}

static draw_colour blend(draw_colour behind, draw_colour colour){
	const u32 left = 255 - (colour >> 24); // how much of what's behind it can be seen
	draw_colour result = 0;
	for(int shift = 0; shift < 24; shift += 8){
		const u32 sum = ((colour >> shift) & 0xFF) + (((behind >> shift) & 0xFF) * left + 127) / 255;
		result |= ((sum > 255) ? 255 : sum) << shift;
	}
	return result;
}

void draw_blend(const draw_picture *on, int x, int y, const draw_picture *from, int from_x, int from_y, int width, int height){
	if(!clip_both(on, &x, &y, from, &from_x, &from_y, &width, &height)){
		return;
	}
	for(int j = 0; j < height; j++){
		draw_colour *to = on->pixels + (size_t)(y + j) * on->row + x;
		const draw_colour *row = from->pixels + (size_t)(from_y + j) * from->row + from_x;
		for(int i = 0; i < width; i++){
			if(row[i] >> 24 == 255){
				to[i] = row[i];
			}else if(row[i] != 0){
				to[i] = blend(to[i], row[i]);
			}
		}
	}
}
