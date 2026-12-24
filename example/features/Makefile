CFLAGS += -std=gnu99 -O2 -Wall -Wextra -Wno-unused-function -Wno-misleading-indentation -Wno-shift-negative-value
PROGRAMS = file_browser editors extended canvas skinning several_fonts several_windows

ifeq ($(OS),Windows_NT)
	EXE = .exe
	LIBS = -lgdi32 -lwinmm
else ifeq ($(shell uname),Darwin)
	LIBS = -framework Cocoa -lobjc
else
	LIBS = -lX11 -lXext -ldl -lm
endif

all: $(PROGRAMS)

$(PROGRAMS): %: %.c setup.h fonts
	$(CC) $< $(CFLAGS) -o bin/$@$(EXE) $(LIBS)

fonts:
	@mkdir -p bin/fonts
	cp "../../resource/CC0_fonts/Dzvin Sans/DzvinSans-Regular.ttf" bin/fonts/
	cp "../../resource/CC0_fonts/Found/bedstead.ttf" bin/fonts/

clean:
	rm -rf bin

.PHONY: all clean fonts $(PROGRAMS)
