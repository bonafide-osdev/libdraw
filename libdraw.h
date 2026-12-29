//              ---- libdraw.h ----
// this source code (making up part of the drawing library)
// is copyright 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef libdraw_h
#define libdraw_h

#include "draw/draw.h"

extern const struct draw_font font_8x16, font_12x24, font_16x32;

// Make a rectangle smaller, so that it's all inside (width, height). x_moved and y_moved are how much of its
// left and top were outside. false: there's nothing left
bool clip(int *x, int *y, int *width, int *height, u32 in_width, u32 in_height, int *x_moved, int *y_moved);

#endif
