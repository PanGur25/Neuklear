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

$(BIN): main.c cube.c
	@mkdir -p bin
	$(CC) main.c $(CFLAGS) -o bin/$(BIN) $(LIBS)
