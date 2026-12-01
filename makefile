# Thin wrapper around CMake: all build logic lives in CMakeLists.txt.
# Each configuration gets its own build tree under build/.
#
#   make                  release build        -> build/release/itch-parser
#   make debug            debug build          -> build/debug/itch-parser
#   make asan             debug + ASan/UBSan   -> build/asan/itch-parser
#   make run ARGS='...'   build, then run it   (CONFIG=release|debug|asan)
#   make clean            delete build/
#
# CMAKE_ARGS only applies when a build tree is first configured, e.g.
#   make clean release CMAKE_ARGS='-DCMAKE_CXX_COMPILER=clang++'

CMAKE      ?= cmake
BUILD_ROOT ?= build
CONFIG     ?= release
CMAKE_ARGS ?=
ARGS       ?=
JOBS       ?= $(shell nproc 2>/dev/null || echo 4)

ifndef CMAKE_GENERATOR
  CMAKE_GENERATOR := $(if $(shell command -v ninja 2>/dev/null),Ninja,Unix Makefiles)
endif
BUILD_FILE := $(if $(findstring Ninja,$(CMAKE_GENERATOR)),build.ninja,Makefile)

CONFIGS       := release debug asan
release_FLAGS := -DCMAKE_BUILD_TYPE=Release
debug_FLAGS   := -DCMAKE_BUILD_TYPE=Debug
asan_FLAGS    := -DCMAKE_BUILD_TYPE=Debug -DITCH_SANITIZE=ON

.PHONY: all $(CONFIGS) run clean format

all: release

$(CONFIGS): %: $(BUILD_ROOT)/%/$(BUILD_FILE)
	$(CMAKE) --build $(BUILD_ROOT)/$* --parallel $(JOBS)

# Configure a build tree the first time it's needed; afterwards the generated
# build system re-runs CMake by itself whenever CMakeLists.txt changes.
# build/compile_commands.json links to the last configured tree (clangd looks there).
$(BUILD_ROOT)/%/$(BUILD_FILE):
	$(CMAKE) -S . -B $(@D) -G '$(CMAKE_GENERATOR)' $($*_FLAGS) $(CMAKE_ARGS)
	@ln -sfn $*/compile_commands.json $(BUILD_ROOT)/compile_commands.json

.PRECIOUS: $(BUILD_ROOT)/%/$(BUILD_FILE)

run: $(CONFIG)
	./$(BUILD_ROOT)/$(CONFIG)/itch-parser $(ARGS)

clean:
	rm -rf $(BUILD_ROOT)

format:
	clang-format src/*.h src/*.cpp -i --style=file
