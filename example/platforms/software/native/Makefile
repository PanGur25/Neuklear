BIN = demo
CFLAGS += -std=gnu89 -Wall -Wextra -Wno-unused-function

ifeq ($(OS),Windows_NT)
	BIN := $(BIN).exe
	LIBS = -lgdi32 -lwinmm
else ifeq ($(shell uname),Darwin)
	LIBS = -framework Cocoa -lobjc
else
	LIBS = -lX11 -lXext -ldl -lm
endif

$(BIN): main.c
	@mkdir -p bin/fonts bin/styles
	cp ../../../../resource/CC0_fonts/*/*.ttf bin/fonts/
	# the program writes classic.nks itself, a changed one must not get lost
	cp ../../../../resource/styles/renaissance.nks bin/styles/
	$(CC) main.c $(CFLAGS) -o bin/$(BIN) $(LIBS)
