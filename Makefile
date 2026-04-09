CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra
LDFLAGS = -lraylib -lopengl32 -lgdi32 -lwinmm

SRC = src/main.c src/app.c src/grid.c src/algorithms.c src/input.c src/render.c src/timer.c
OUT = snake.exe

all: $(OUT)

$(OUT): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(OUT) $(LDFLAGS)

run: $(OUT)
	./$(OUT)

clean:
	del /Q $(OUT) 2>NUL || exit 0

.PHONY: all run clean
