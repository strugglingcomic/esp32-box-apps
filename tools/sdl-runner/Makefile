# Build a desktop SDL2 runner for any app core in this repo.
#
#   make APP=mermaid-tail-game
#   ./build/mermaid-tail-game-sdl
#
# Requires SDL2 dev libs (brew install sdl2). Cores must follow the repo
# convention: main/game.c + game.h exposing game_init/touch/update/render.

APP ?= mermaid-tail-game
APP_DIR := ../../$(APP)/main
BUILD := build
BIN := $(BUILD)/$(APP)-sdl

CC ?= cc
CFLAGS := -O2 -Wall -Wextra -DGAME_HOST -I$(APP_DIR) $(shell pkg-config --cflags sdl2)
LDLIBS := $(shell pkg-config --libs sdl2) -lm

$(BIN): sdl_main.c $(APP_DIR)/game.c $(APP_DIR)/game.h | $(BUILD)
	$(CC) $(CFLAGS) -o $@ sdl_main.c $(APP_DIR)/game.c $(LDLIBS)

$(BUILD):
	mkdir -p $(BUILD)

.PHONY: clean
clean:
	rm -rf $(BUILD)
