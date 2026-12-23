# Tests of the Cairo part. FONT is optional: any TrueType file.
CFLAGS += -std=c89 -pedantic -Wall -Wextra -Wno-unused-function -Wno-long-long
CFLAGS += -g -O1 -D_POSIX_C_SOURCE=200809L
SANITIZE = -fsanitize=address,undefined -fno-sanitize-recover=undefined
PACKAGES = cairo fontconfig freetype2 xcb xcb-xkb xkbcommon xkbcommon-x11
FONT = "../../../../../resource/CC0_fonts/Dzvin Sans/DzvinSans-Regular.ttf"

.PHONY: check clean
check: bin/test_cairo
	bin/test_cairo bin $(FONT)
bin/test_cairo: test_cairo.c ../../../../../src/system/linux/neuklear_xcb.h ../../../../../neuklear.h
	@mkdir -p bin
	$(CC) $(CFLAGS) $(SANITIZE) `pkg-config --cflags $(PACKAGES)` \
	  test_cairo.c -o $@ `pkg-config --libs $(PACKAGES)` -lm
clean:
	$(RM) -r bin
