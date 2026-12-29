# Make a font (a BDF file, with every character the same size) into C: what text.c has for each of the first 256
# characters. Those that the font doesn't have are a box
function hex(s,   i, n) {
	n = 0
	for (i = 1; i <= length(s); i++) n = n * 16 + index("0123456789ABCDEF", toupper(substr(s, i, 1))) - 1
	return n
}
/^FONTBOUNDINGBOX / { width = $2; height = $3; bytes = int((width + 7) / 8) }
/^COPYRIGHT / { copyright = $0; sub(/^COPYRIGHT "/, "", copyright); sub(/"$/, "", copyright) }
/^ENCODING / { char = $2; row = -1 }
/^BBX / && ($2 != width || $3 != height) { print "character " char " isn't the same size" > "/dev/stderr"; bad = 1; exit 1 }
/^ENDCHAR/ { row = -1 }
row >= 0 { rows[char, row++] = $1 }
/^BITMAP/ { row = 0 }
END {
	if (bad || !width) exit 1
	print "// font.awk made this from " FILENAME
	print "// " copyright " (font/LICENSE)\n"
	print "#include \"libdraw.h\"\n"
	printf "const struct draw_font font_%dx%d = { %d, %d, (const unsigned char[]){\n", width, height, width, height
	for (c = 0; c < 256; c++) {
		printf "\t"
		for (r = 0; r < height; r++) {
			if ((c, r) in rows) line = rows[c, r]
			else {
				line = ""
				for (b = 0; b < bytes; b++) line = line "00"
				if (c > 0 && r >= int(height / 4) && r < height - int(height / 4)) {
					edge = (r == int(height / 4) || r == height - int(height / 4) - 1)
					line = ""
					for (b = 0; b < bytes; b++) {
						n = 0
						for (x = 0; x < 8; x++) {
							at = b * 8 + x
							n = n * 2 + ((at == 1 || at == width - 2 || (edge && at >= 1 && at <= width - 2)) ? 1 : 0)
						}
						line = line sprintf("%02X", n)
					}
				}
			}
			for (b = 0; b < bytes; b++) printf "%d,", hex(substr(line, b * 2 + 1, 2))
		}
		print ""
	}
	print "} };"
}
