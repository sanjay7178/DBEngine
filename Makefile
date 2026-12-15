# Quick clang++ build, an alternative to the CMake build.
#
#   make              # debug build -> out/database
#   make MODE=release # optimised build
#   make run          # build then execute
#   make clean
#
# CMakeLists.txt stays the canonical build: it owns build/ and the
# compile_commands.json that clangd/IntelliSense read. This Makefile writes only
# to out/, so the two never fight over the same files.
#
# Variables use := on purpose. Make predefines CXX=g++, so `CXX ?= clang++` would
# silently keep g++, and this shell exports CPPFLAGS/LDFLAGS for Node, which +=
# would inherit into the build. Command-line overrides still win, e.g.
# `make CXX=clang++ CXXFLAGS="-std=c++20 -O3"`.

CXX      := clang++
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic
CPPFLAGS := -I Include
LDFLAGS  :=
LDLIBS   :=

BUILD_DIR := out
TARGET    := $(BUILD_DIR)/database

ifeq ($(MODE),release)
CXXFLAGS += -O2 -DNDEBUG
else
CXXFLAGS += -g -O0
endif

SOURCES := $(shell find src -name '*.c++' -o -name '*.cpp')
OBJECTS := $(patsubst %,$(BUILD_DIR)/%.o,$(SOURCES))
DEPS    := $(OBJECTS:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

# Objects mirror the source tree, e.g. out/src/Storage/Field/Field.c++.o
$(BUILD_DIR)/%.c++.o: %.c++
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/%.cpp.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

run: $(TARGET)
	./$(TARGET)

format:
	clang-format -i $(SOURCES) $(shell find Include -name '*.h')

clean:
	rm -rf $(BUILD_DIR)

-include $(DEPS)

.PHONY: all run format clean
