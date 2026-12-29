#!/bin/sh
# SPDX-FileCopyrightText: 2026 Scott Parlane
# SPDX-License-Identifier: LGPL-3.0-only
# go.sh INCLUDE WORK [SEED [TIMES]]: build the test, and run it. It's for Linux. INCLUDE is lib's include directory, and
# WORK is where to put it all. WORK/text.ppm is a picture of each font
set -eu
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$2/include/sys"
# (not all of lib's: the rest is Linux's)
cp "$here/types.h" "$2/include/sys/"
cp -r "$1/draw" "$1/video" "$2/include/"
fonts=
for size in 8x16 12x24 16x32; do
	awk -f "$here/../font.awk" "$here/../font/spleen-$size.bdf" > "$2/font_$size.c"
	fonts="$fonts $2/font_$size.c"
done
# shellcheck disable=SC2086 # (they're separate files)
gcc -std=gnu99 -O1 -g -Wall -Wextra -Wshadow -Wvla -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
	-I"$2/include" -I"$here/.." -o "$2/test" "$here/test.c" "$here/../picture.c" "$here/../text.c" "$here/../screen.c" $fonts
"$2/test" "$2/text.ppm" "${3:-1}" "${4:-20000}"
