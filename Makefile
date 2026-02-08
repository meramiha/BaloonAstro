RAYLIB_PREFIX=./raylib
FLAGS=-Wall -Wextra -g -fsanitize=address,undefined

main: main.c compiled_assets/*
	cc $(FLAGS) "$(RAYLIB_PREFIX)/src/libraylib.a" -I"$(RAYLIB_PREFIX)/src" -L"/opt/homebrew/Cellar/sdl2/2.32.10/lib/" -framework IOKit -framework Cocoa main.c -o main

index.html: main.c
	emcc -I"$(RAYLIB_PREFIX)/src" "$(RAYLIB_PREFIX)/src/libraylib.web.a" --preload-file assets -s USE_GLFW=3  -s ASYNCIFY -o index.html main.c -DPLATFORM_WEB

export_assets: export_assets.c
	cc $(FLAGS) -I"$(RAYLIB_PREFIX)/src" -I"$(RAYLIB_PREFIX)/include" "$(RAYLIB_PREFIX)/src/libraylib.a" -framework IOKit -framework Cocoa export_assets.c -o export_assets


.PHONY: run
run: main
	./main


