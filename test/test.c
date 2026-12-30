// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

// Draw at random, and check each pixel against the slow and simple way of doing it

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sys/types.h"
#include "libdraw.h"

#define WIDTH 61
#define HEIGHT 47
#define ROW 64 // (the rest of each row isn't in the picture, so it mustn't change)

static draw_colour ours[HEIGHT * ROW], right[HEIGHT * ROW], other[HEIGHT * ROW], see_through[HEIGHT * ROW], before[HEIGHT * ROW];

static int between(int low, int high){
	return low + rand() % (high - low + 1);
}

static draw_colour some_colour(void){
	return DRAW_RGB(rand() & 0xFF, rand() & 0xFF, rand() & 0xFF);
}

static bool inside(int x, int y){
	return x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT;
}

// Some of this is solid, some isn't there at all, and the rest is in between
static draw_colour some_clear(void){
	const u32 solid = (rand() % 3 == 0) ? 255 : (rand() % 2) ? rand() % 256 : 0;
	draw_colour result = solid << 24;
	for(int shift = 0; shift < 24; shift += 8) result |= (rand() % 256 * solid / 255) << shift;
	return result;
}

static draw_colour blended(draw_colour behind, draw_colour colour){
	if(colour >> 24 == 255) return colour;
	if(colour == 0) return behind;
	draw_colour result = 0;
	for(int shift = 0; shift < 24; shift += 8){
		const double sum = (colour >> shift & 0xFF) + (behind >> shift & 0xFF) * (255 - (colour >> 24)) / 255.0;
		result |= (draw_colour)((sum > 255) ? 255 : sum + 0.499999) << shift;
	}
	return result;
}

static void check(const char *what, int time){
	if(memcmp(ours, right, sizeof(ours)) != 0){
		printf("libdraw: FAIL: %s (time %d)\n", what, time);
		exit(1);
	}
}

static const struct screen_info screens[] = {
	{ sizeof(struct screen_info), 0, 0, 0, WIDTH, HEIGHT, 32, 16, 8, 8, 8, 0, 8, { 0, 0 } },
	{ sizeof(struct screen_info), 0, 0, 0, WIDTH, HEIGHT, 32, 0, 8, 8, 8, 16, 8, { 0, 0 } },
	{ sizeof(struct screen_info), 0, 0, 0, WIDTH, HEIGHT, 32, 20, 10, 10, 10, 0, 10, { 0, 0 } },
	{ sizeof(struct screen_info), 0, 0, 0, WIDTH, HEIGHT, 24, 16, 8, 8, 8, 0, 8, { 0, 0 } },
	{ sizeof(struct screen_info), 0, 0, 0, WIDTH, HEIGHT, 16, 11, 5, 5, 6, 0, 5, { 0, 0 } },
	{ sizeof(struct screen_info), 0, 0, 0, WIDTH, HEIGHT, 15, 10, 5, 5, 5, 0, 5, { 0, 0 } },
};

static u32 wanted(u32 value, int bits){
	return (bits < 8) ? value >> (8 - bits) : value << (bits - 8);
}

// Show some of a picture on a screen of each sort, and read it back
static void check_show(int time){
	struct screen_info s = screens[time % (sizeof(screens) / sizeof(screens[0]))];
	const size_t bytes = (s.bits + 7) / 8;
	s.pitch = WIDTH * bytes + 4 * between(0, 3);
	s.pitch += (4 - s.pitch % 4) % 4;
	if(!draw_can_show(&s)){
		printf("libdraw: FAIL: it can't show %d bits\n", (int)s.bits);
		exit(1);
	}
	u8 *memory = malloc(s.pitch * HEIGHT);
	memset(memory, 0xA5, s.pitch * HEIGHT);
	const draw_picture p = { other, WIDTH, HEIGHT, ROW };
	const int x = between(-20, WIDTH + 5), y = between(-20, HEIGHT + 5), fx = between(-20, WIDTH + 5), fy = between(-20, HEIGHT + 5);
	const int w = between(-2, WIDTH + 20), h = between(-2, HEIGHT + 20);
	draw_show(&s, memory, x, y, &p, fx, fy, w, h);
	for(int j = 0; j < HEIGHT; j++){
		for(u32 b = 0; b < s.pitch; b += bytes){
			const int i = b / bytes;
			u32 is = 0, should = 0xA5A5A5A5;
			for(size_t n = 0; n < bytes && b + n < s.pitch; n++) is |= (u32)memory[j * s.pitch + b + n] << (n * 8);
			if(i >= x && i - x < w && j >= y && j - y < h && inside(i, j) && inside(i - x + fx, j - y + fy)){
				const draw_colour c = other[(j - y + fy) * ROW + i - x + fx];
				should = wanted(c >> 16, s.red_bits) << s.red_at | wanted(c >> 8 & 0xFF, s.green_bits) << s.green_at |
					wanted(c & 0xFF, s.blue_bits) << s.blue_at;
			}else if(bytes < 4){
				should &= ((u32)1 << (bytes * 8)) - 1;
			}
			if(b + bytes <= s.pitch && is != should){
				printf("libdraw: FAIL: %d bits at %d, %d: 0x%x and not 0x%x (time %d)\n", (int)s.bits, i, j, is, should, time);
				exit(1);
			}
		}
	}
	free(memory);
}

// What each font looks like, for someone to look at
static void picture(const char *path){
	enum { W = 1040, H = 700 };
	draw_colour *pixels = calloc(W * H, sizeof(draw_colour));
	const draw_picture p = { pixels, W, H, W };
	int y = 4;
	const u32 widths[] = { 1024, 1920, 3840 };
	for(int f = 0; f < 3; f++){
		const draw_font *font = draw_font_for(widths[f]);
		for(int c = 0; c < 256; c += 64, y += font->height){
			char line[64];
			for(int i = 0; i < 64; i++) line[i] = c + i;
			draw_text(&p, font, 4, y, line, 64, DRAW_RGB(255, 255, 255), DRAW_RGB(0, 0, 0xAA));
		}
		y += 8;
	}
	draw_text(&p, draw_font_for(1024), 4, y, "Welcome to BFOS: The quick brown fox jumps over the lazy dog, 0123456789", 72, DRAW_RGB(0xFF, 0xFF, 0x55), 0);
	FILE *f = fopen(path, "wb");
	fprintf(f, "P6 %d %d 255\n", W, H);
	for(int i = 0; i < W * H; i++){
		fputc(pixels[i] >> 16, f);
		fputc(pixels[i] >> 8, f);
		fputc(pixels[i], f);
	}
	fclose(f);
	free(pixels);
}

int main(int argc, char **argv){
	if(argc != 4) return 2;
	srand(atoi(argv[2]));
	const draw_picture us = { ours, WIDTH, HEIGHT, ROW }, them = { other, WIDTH, HEIGHT, ROW };
	const draw_picture clear = { see_through, WIDTH, HEIGHT, ROW };
	for(int i = 0; i < HEIGHT * ROW; i++){
		ours[i] = right[i] = some_colour();
		other[i] = some_colour();
		see_through[i] = some_clear();
	}
	for(int time = 0; time < atoi(argv[3]); time++){
		const int x = between(-30, WIDTH + 5), y = between(-30, HEIGHT + 5), w = between(-2, WIDTH + 30), h = between(-2, HEIGHT + 30);
		const int fx = between(-30, WIDTH + 5), fy = between(-30, HEIGHT + 5);
		const draw_colour colour = some_colour(), behind = some_colour();
		draw_fill(&us, x, y, w, h, colour);
		for(int j = 0; j < h; j++) for(int i = 0; i < w; i++) if(inside(x + i, y + j)) right[(y + j) * ROW + x + i] = colour;
		check("draw_fill", time);

		const bool same = rand() % 2;
		draw_copy(&us, fx, fy, same ? &us : &them, x, y, w, h);
		memcpy(before, right, sizeof(before));
		for(int j = 0; j < h; j++) for(int i = 0; i < w; i++){
			if(inside(fx + i, fy + j) && inside(x + i, y + j)) right[(fy + j) * ROW + fx + i] = (same ? before : other)[(y + j) * ROW + x + i];
		}
		check(same ? "draw_copy, in one picture" : "draw_copy", time);

		draw_blend(&us, fx, fy, &clear, x, y, w, h);
		for(int j = 0; j < h; j++) for(int i = 0; i < w; i++){
			if(inside(fx + i, fy + j) && inside(x + i, y + j)){
				draw_colour *at = &right[(fy + j) * ROW + fx + i];
				*at = blended(*at, see_through[(y + j) * ROW + x + i]);
			}
		}
		check("draw_blend", time);

		const draw_font *font = (rand() % 2) ? &font_8x16 : &font_12x24;
		char text[4];
		for(int i = 0; i < 4; i++) text[i] = rand();
		draw_text(&us, font, x, y, text, sizeof(text), colour, behind);
		for(int j = 0; j < (int)font->height; j++) for(int i = 0; i < 4 * (int)font->width; i++){
			const int in = i % font->width;
			const unsigned char *row = font->chars + ((u8)text[i / font->width] * font->height + j) * ((font->width + 7) / 8);
			if(inside(x + i, y + j)) right[(y + j) * ROW + x + i] = (row[in / 8] >> (7 - in % 8) & 1) ? colour : behind;
		}
		check("draw_text", time);
		check_show(time);
	}
	struct screen_info bad = screens[0];
	bad.pitch = 4;
	if(draw_can_show(&bad)){
		printf("libdraw: FAIL: it can show rows that are too short\n");
		return 1;
	}
	picture(argv[1]);
	printf("libdraw: PASS\n");
	return 0;
}
