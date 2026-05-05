RAYLIB_PREFIX=./raylib
FLAGS=-Wall -Wextra -g -fsanitize=address,undefined

main: main.c compiled_assets/* platform/macos-arm64.c store_value.h libraylib.a
	cc $(FLAGS) "$(RAYLIB_PREFIX)/src/libraylib.a" -I"$(RAYLIB_PREFIX)/src" -L"/opt/homebrew/Cellar/sdl2/2.32.10/lib/" -framework IOKit -framework Cocoa main.c platform/macos-arm64.c -o main

game.html game.js game.wasm: main.c libraylib.web.a
	emcc -I"$(RAYLIB_PREFIX)/src" "$(RAYLIB_PREFIX)/src/libraylib.web.a" --preload-file assets -s USE_GLFW=3  -s ASYNCIFY -o game.html main.c platform/wasm.c -DPLATFORM_WEB

libraylib.web.a:
	cd raylib/src && $(MAKE) -B PLATFORM=PLATFORM_WEB RAYLIB_LIB_NAME=raylib.web

libraylib.a:
	cd raylib/src && $(MAKE) -B PLATFORM=PLATFORM_DESKTOP_GLFW

export_assets: export_assets.c
	cc $(FLAGS) -I"$(RAYLIB_PREFIX)/src" -I"$(RAYLIB_PREFIX)/include" "$(RAYLIB_PREFIX)/src/libraylib.a" -framework IOKit -framework Cocoa export_assets.c -o export_assets



.PHONY: macos
macos: main
	@echo "Creating MacOS .app file"
	mkdir -p BaloonAstro.app/Contents/MacOS
	mkdir -p BaloonAstro.app/Contents/Resources
	cp Info.plist BaloonAstro.app/Contents/Info.plist
	@echo "Copying assets"
	mkdir -p BaloonAstro.app/Contents/Resources/assets
	cp assets/*.wav assets/*.mp3 BaloonAstro.app/Contents/Resources/assets/
	cp assets/iconfile.icns BaloonAstro.app/Contents/Resources/
	@echo "Building executable"
	cc -Oz -DNDEBUG "$(RAYLIB_PREFIX)/src/libraylib.a" -I"$(RAYLIB_PREFIX)/src" -L"/opt/homebrew/Cellar/sdl2/2.32.10/lib/" -framework IOKit -framework Cocoa main.c platform/macos-arm64.c -o BaloonAstro.app/Contents/MacOS/BaloonAstro



.PHONY: run
run: main
	./main


