CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c99
BUILD := build
SOURCES := src/main.c src/game.c src/audio.c src/visual.c
SDL_CFLAGS ?= $(shell pkg-config --cflags sdl2 2>/dev/null)
SDL_LIBS ?= $(shell pkg-config --libs sdl2 2>/dev/null)

.PHONY: desktop test test-assets assets handheld clean
assets:
	node scripts/generate-assets.cjs

test-assets:
	node tests/assets_test.cjs
	node tests/preview_test.cjs
	node tests/preview_ui_test.cjs
	node --check preview/view.js

desktop:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) $(SOURCES) -o $(BUILD)/crystal-descent $(SDL_LIBS)

test:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) src/game.c tests/game_test.c -o $(BUILD)/game-test
	./$(BUILD)/game-test

handheld:
	test -n "$(CROSS_COMPILE)"
	mkdir -p "$(BUILD)/Crystal Descent.pak"
	$(CROSS_COMPILE)gcc $(CFLAGS) -I$(PREFIX)/include/SDL2 -I$(PREFIX)/include $(shell pkg-config --cflags sdl2 2>/dev/null) $(SOURCES) -o "$(BUILD)/Crystal Descent.pak/crystal-descent" -L$(PREFIX)/lib -L$(PREFIX)/lib/$(CROSS_TRIPLE) $(shell pkg-config --libs sdl2 2>/dev/null || echo -lSDL2) -lm
	cp pak/launch.sh "$(BUILD)/Crystal Descent.pak/launch.sh"
	mkdir -p "$(BUILD)/Crystal Descent.pak/assets" "$(BUILD)/.media"
	cp -R assets/sounds "$(BUILD)/Crystal Descent.pak/assets/"
	cp "assets/cover/Crystal Descent.png" "$(BUILD)/.media/"
	chmod +x "$(BUILD)/Crystal Descent.pak/launch.sh" "$(BUILD)/Crystal Descent.pak/crystal-descent"

clean:
	rm -rf $(BUILD)


