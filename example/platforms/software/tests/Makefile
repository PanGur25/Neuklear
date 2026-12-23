# Tests of the software renderer (debug/test_software.c) and of its windows on
# Linux. "make check" runs everything; the random
# runs are independent of each other: use "make -j8 check".
CFLAGS += -std=c89 -pedantic -Wall -Wextra -Wno-unused-function -g -O1
SANITIZE = -fsanitize=address,undefined -fno-sanitize-recover=undefined
SEEDS = 1 2 3 4 5 6 7 8

# Window tests (Linux): "make -j8 windows". They need Xvfb, xdotool, openbox,
# setxkbmap, xev, xprop, Valgrind and the development files of the libraries.
X11 = -lX11 -lXext -lm
PACKAGES = cairo fontconfig freetype2 xcb xcb-xkb xkbcommon xkbcommon-x11
XCB = `pkg-config --cflags --libs $(PACKAGES)` -lm
WFLAGS = $(CFLAGS) -Wno-long-long -D_GNU_SOURCE
WINDOW = RAW=bin/raw bash window_check.sh
SCREEN = -screen 0 1024x768x
VALGRIND = valgrind -q --leak-check=full --show-leak-kinds=definite \
  --errors-for-leak-kinds=definite --error-exitcode=9 \
  --suppressions=valgrind.supp $(VALGRIND_OPTIONS)
PROGRAMS = raw rate xlib xcb xlib_asan xcb_asan demo_xlib demo_xcb demo_all

.PHONY: windows win-shared win-plain win-16 win-xcb win-xcb16 win-vg \
  win-xcbvg win-extra check clean basic demos $(SEEDS:%=fuzz-%)

check: basic demos $(SEEDS:%=fuzz-%)

bin/test_software: ../../../../debug/test_software.c ../../../../src/system/portable/neuklear_software.h ../../../../neuklear.h
	@mkdir -p bin
	$(CC) $(CFLAGS) $(SANITIZE) $< -o $@ -lm

basic: bin/test_software
	bin/test_software
demos: bin/test_software
	bin/test_software demos bin
$(SEEDS:%=fuzz-%): fuzz-%: bin/test_software
	bin/test_software fuzz $* 15000

bin/raw: raw_keys.c
	@mkdir -p bin
	$(CC) $< -o $@ -lXtst -lX11
bin/rate: frame_rate.c ../../../../src/system/linux/neuklear_xcb.h
	$(CC) $(WFLAGS) $< -o $@ $(XCB)
bin/xlib: window_probe.c ../../../../src/system/portable/neuklear_software.h ../../../../src/system/linux/neuklear_software_x11.h
	$(CC) $(WFLAGS) $< -o $@ $(X11)
bin/xlib_asan: window_probe.c ../../../../src/system/portable/neuklear_software.h ../../../../src/system/linux/neuklear_software_x11.h
	$(CC) $(WFLAGS) $(SANITIZE) $< -o $@ $(X11)
bin/xcb: window_probe.c ../../../../src/system/linux/neuklear_xcb.h
	$(CC) $(WFLAGS) -DPROBE_XCB $< -o $@ $(XCB)
bin/xcb_asan: window_probe.c ../../../../src/system/linux/neuklear_xcb.h
	$(CC) $(WFLAGS) $(SANITIZE) -DPROBE_XCB $< -o $@ $(XCB)
bin/demo_xlib: ../x11/main.c ../../../../src/system/portable/neuklear_software.h ../../../../src/system/linux/neuklear_software_x11.h
	$(CC) $(WFLAGS) $(SANITIZE) $< -o $@ $(X11)
bin/demo_all: ../x11/main.c ../../../../src/system/portable/neuklear_software.h ../../../../src/system/linux/neuklear_software_x11.h
	$(CC) $(WFLAGS) $(SANITIZE) -DINCLUDE_ALL $< -o $@ $(X11)
bin/demo_xcb: ../../system/xcb_cairo/main.c ../../../../src/system/linux/neuklear_xcb.h
	$(CC) $(WFLAGS) $(SANITIZE) $< -o $@ $(XCB)

windows: win-shared win-plain win-16 win-xcb win-xcb16 win-vg win-xcbvg win-extra
win-shared: bin/raw bin/xlib_asan
	$(WINDOW) 91 xlib $(SCREEN)24 -- bin/xlib_asan
win-plain: bin/raw bin/xlib_asan
	$(WINDOW) 92 xlib $(SCREEN)24 -extension MIT-SHM -- bin/xlib_asan
win-16: bin/raw bin/xlib_asan
	$(WINDOW) 93 xlib $(SCREEN)16 -- bin/xlib_asan
win-xcb: bin/raw bin/xcb_asan
	$(WINDOW) 94 xcb $(SCREEN)24 -- bin/xcb_asan
win-xcb16: bin/raw bin/xcb_asan
	$(WINDOW) 95 xcb $(SCREEN)16 -- bin/xcb_asan
win-vg: bin/raw bin/xlib
	$(WINDOW) 96 xlib $(SCREEN)24 -- $(VALGRIND) bin/xlib
win-xcbvg: bin/raw bin/xcb
	$(WINDOW) 97 xcb $(SCREEN)24 -- $(VALGRIND) bin/xcb
win-extra: $(PROGRAMS:%=bin/%)
	ASAN_OPTIONS=detect_leaks=0 bash window_extra.sh bin bin

clean:
	$(RM) -r bin
