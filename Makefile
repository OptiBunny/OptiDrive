# Makefile for Test Drive Enhanced — SDL3 C11 port of Test Drive (1987)
# A thin wrapper over the CMake build; see README.md for the plain cmake commands.
# Targets are numbered by pipeline stage:
#   configure → 1 build → 2 check → 3 run → dev
SERVICE = Test Drive Enhanced

# Variables
BUILD_DIR ?= build
ifeq ($(strip $(BUILD_DIR)),)
$(error BUILD_DIR must not be empty)
endif
BUILD_TYPE ?= Release
GENERATOR ?= Ninja
CMAKE ?= cmake
# Accept the lowercase run options from Felipe's fork. Uppercase options take precedence.
game_dir ?= Game
GAME_DIR ?= $(game_dir)
SCALE ?= $(scale)
RES_SCALE ?= $(res_scale)
FRAME_RATE ?= $(frame_rate)
ARGS ?=

ifeq ($(OS),Windows_NT)
EXE = .exe
# The README builds with the MSYS2 MinGW64 gcc; without this CMake may pick
# another compiler that is on PATH.
CMAKE_C_COMPILER ?= gcc
else
EXE =
CMAKE_C_COMPILER ?=
endif
BIN = $(BUILD_DIR)/testdrive-enhanced$(EXE)

# Include flags for the `syntax` target only (the real build gets these from
# CMake). If SDL3 was found through its CMake config rather than pkg-config,
# pass the headers yourself: make syntax SDL_CFLAGS=-I/c/msys64/mingw64/include
SDL_CFLAGS := $(shell pkg-config --cflags sdl3 2>/dev/null)
SYNTAX_FLAGS = -std=c11 -Wall -Wextra -Wno-unused-parameter -fno-strict-aliasing -Isrc $(SDL_CFLAGS)

.PHONY: help configure build rebuild check run syntax clean

# ── Environment ──────────────────────────────────────────────────────────────

help: ## Print this help message
	@printf '\033[01;32m$(SERVICE) — SDL3 build, check and run\033[00;37m\n\n'
	@printf "\033[33mUsage:\033[0m\n  make [target] [arg=\"val\"...]\n\n\033[33mTargets:\033[0m\n"
	@grep -E '^[-a-zA-Z0-9_\.\/]+:.*?## .*$$' $(MAKEFILE_LIST) | \
		awk 'BEGIN {FS = ":.*?## "}; \
		{printf "  \033[36m%-26s\033[0m %s\n", $$1, $$2}'
	@printf '\nExample with lowercase options\n  make run game_dir=Game scale=3 res_scale=4 frame_rate=60 bios-keys=1\n'

# Discard the cache if initial configuration fails so the next build retries. Leave
# pre-existing caches alone, including those belonging to another project.
configure: ## Configure the CMake build tree (usage: make configure [BUILD_TYPE=Debug] [GENERATOR="Unix Makefiles"])
	had_cache=no; test ! -f "$(BUILD_DIR)/CMakeCache.txt" || had_cache=yes; \
	$(CMAKE) -S . -B "$(BUILD_DIR)" -G "$(GENERATOR)" $(if $(CMAKE_C_COMPILER),-DCMAKE_C_COMPILER="$(CMAKE_C_COMPILER)") -DCMAKE_BUILD_TYPE="$(BUILD_TYPE)" \
		|| { test "$$had_cache" = yes || rm -f "$(BUILD_DIR)/CMakeCache.txt"; exit 1; }

# Configure on demand. Escape spaces in the file target for Make itself.
empty :=
space := $(empty) $(empty)
cache_file := $(subst $(space),\ ,$(BUILD_DIR))/CMakeCache.txt
$(cache_file):
	@$(MAKE) --no-print-directory configure

# ── Stage 1 · Build (CMake + Ninja) ──────────────────────────────────────────

build: $(cache_file) ## [STEP 1] Build the game binary (usage: make build [BUILD_TYPE=Debug])
	$(CMAKE) --build "$(BUILD_DIR)"

rebuild: configure ## Reconfigure and recompile all targets without deleting unrelated files
	$(CMAKE) --build "$(BUILD_DIR)" --clean-first

# ── Stage 2 · Check (load TDEGA.EXE, no window) ──────────────────────────────

check: build ## [STEP 2] Verify TDEGA.EXE loads and exit, without opening a window (usage: make check [GAME_DIR=Game])
	"$(BIN)" --game-dir "$(GAME_DIR)" --check

# ── Stage 3 · Run ────────────────────────────────────────────────────────────

run: build ## [STEP 3] Run the game (usage: make run [GAME_DIR=Game] [SCALE=3] [RES_SCALE=4] [FRAME_RATE=60] [ARGS="--bios-keys"])
	"$(BIN)" --game-dir "$(GAME_DIR)" $(if $(SCALE),--scale $(SCALE)) $(if $(RES_SCALE),--res-scale $(RES_SCALE)) $(if $(FRAME_RATE),--frame-rate $(FRAME_RATE)) $(if $(filter 1,$(bios-keys)),--bios-keys) $(ARGS)

# ── Development ───────────────────────────────────────────────────────────────

syntax: ## Syntax-check sources without linking (usage: make syntax [FILE=src/host.c])
	@if [ -z "$(SDL_CFLAGS)" ] && \
	   ! printf '#include <SDL3/SDL.h>\n' | $(CC) -fsyntax-only -x c - >/dev/null 2>&1; then \
		echo "error: SDL3 headers not found." >&2; \
		echo "  pkg-config has no sdl3, and <SDL3/SDL.h> is not on the default include path." >&2; \
		echo "  Install SDL3, set PKG_CONFIG_PATH, or point at the headers directly:" >&2; \
		echo "    make syntax SDL_CFLAGS=-I/c/msys64/mingw64/include" >&2; \
		exit 1; \
	fi
	@files="$${FILE:-$$(find src -name '*.c' | sort)}"; \
	for f in $$files; do \
		echo "  CC -fsyntax-only $$f"; \
		$(CC) $(SYNTAX_FLAGS) -fsyntax-only $$f || exit 1; \
	done
	@echo "Syntax check complete."

clean: ## Remove build/ or clean generated targets in a custom BUILD_DIR
ifeq ($(BUILD_DIR),build)
	rm -rf build
else
	@if [ -f "$(BUILD_DIR)/CMakeCache.txt" ]; then \
		grep -Fqx "CMAKE_HOME_DIRECTORY:INTERNAL=$(CURDIR)" "$(BUILD_DIR)/CMakeCache.txt" \
			|| { echo "The build directory belongs to another source tree." >&2; exit 1; }; \
		$(CMAKE) --build "$(BUILD_DIR)" --target clean; \
	fi
endif
	@echo "Cleanup complete."
