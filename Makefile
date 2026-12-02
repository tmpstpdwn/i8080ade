CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -Wpedantic -Isrc
LDFLAGS :=

RELEASE_CFLAGS  := -O2
RELEASE_LDFLAGS :=

DEBUG_CFLAGS  := -g -O0 -fsanitize=address,undefined,leak -fanalyzer
DEBUG_LDFLAGS := -fsanitize=address,undefined,leak

BUILD_DIR   := build
RELEASE_DIR := $(BUILD_DIR)/release
DEBUG_DIR   := $(BUILD_DIR)/debug

SRC     := $(shell find src -name '*.c')

RELEASE_OBJ    := $(SRC:src/%.c=$(RELEASE_DIR)/%.o)
RELEASE_TARGET := $(RELEASE_DIR)/i8080ade

DEBUG_OBJ      := $(SRC:src/%.c=$(DEBUG_DIR)/%.o)
DEBUG_TARGET   := $(DEBUG_DIR)/i8080ade

DEP := $(RELEASE_OBJ:.o=.d) $(DEBUG_OBJ:.o=.d)

UNIT_TEST_SRC := $(wildcard tests/unit/*.c)
UNIT_TEST_BIN := $(UNIT_TEST_SRC:tests/%.c=$(DEBUG_DIR)/tests/%)

all: release

release: $(RELEASE_TARGET)

$(RELEASE_TARGET): $(RELEASE_OBJ)
	$(CC) $(LDFLAGS) $(RELEASE_LDFLAGS) $^ -o $@

$(RELEASE_DIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(RELEASE_CFLAGS) -MMD -MP -c $< -o $@

debug: $(DEBUG_TARGET)

$(DEBUG_TARGET): $(DEBUG_OBJ)
	$(CC) $(LDFLAGS) $(DEBUG_LDFLAGS) $^ -o $@

$(DEBUG_DIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(DEBUG_CFLAGS) -MMD -MP -c $< -o $@

$(DEBUG_DIR)/tests/unit/%: tests/unit/%.c $(filter-out $(DEBUG_DIR)/main.o,$(DEBUG_OBJ))
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(DEBUG_CFLAGS) $^ $(LDFLAGS) $(DEBUG_LDFLAGS) -o $@

test: debug $(UNIT_TEST_BIN)

clean:
	rm -rf $(BUILD_DIR)

-include $(DEP)

.PHONY: all release debug test clean
