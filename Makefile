RAYLIB_PREFIX=./raylib
FLAGS=-Wall -Wextra # -fsanitize=address

main: main.c
	cc $(FLAGS) "$(RAYLIB_PREFIX)/src/libraylib.a" -I"$(RAYLIB_PREFIX)/src" -L"/opt/homebrew/Cellar/sdl2/2.32.10/lib/" -lSDL2 main.c -o main

export_assets: export_assets.c
	cc $(FLAGS) -L"$(RAYLIB_PREFIX)/lib" -I"$(RAYLIB_PREFIX)/include" -lraylib export_assets.c -o export_assets


.PHONY: run
run: main
	./main


