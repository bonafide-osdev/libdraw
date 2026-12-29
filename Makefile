# libdraw: drawing into memory. (It's not a shared library: it's small, and few programs use it)
FONTS = 8x16 12x24 16x32
C_CODE = picture.c text.c screen.c $(FONTS:%=font_%.c)
CLEAN = libdraw.a $(FONTS:%=font_%.c)

all: libdraw.a

LIB_NAME = libdraw

INSTALL_LIBS = libdraw.a

# (draw/draw.h is in lib)
CFLAGS += $(LIBC_CFLAGS)

font_%.c: font/spleen-%.bdf font.awk
	@echo Making $(@)...
	$(Q)awk -f font.awk $(<) > $(@).new && mv $(@).new $(@)

include $(BUILD_HELPERS)/Makefile.common
