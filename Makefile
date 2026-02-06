RAYLIB_PREFIX=/opt/homebrew/Cellar/raylib/5.5
FLAGS=-Wall -Wextra # -fsanitize=address

main: main.c
	cc $(FLAGS) -L"$(RAYLIB_PREFIX)/lib" -I"$(RAYLIB_PREFIX)/include" -lraylib main.c -o main

.PHONY: run
run: main
	./main


