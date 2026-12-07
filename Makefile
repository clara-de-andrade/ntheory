CC       := gcc
CPPFLAGS := -Iinclude -MMD -MP
CFLAGS   := -Wall -Wextra -Wpedantic
LDFLAGS  :=
LDLIBS   := -lmpfr -lgmp -lm

UNAME_S := $(shell uname -s)
ifneq (,$(findstring MINGW,$(UNAME_S))$(findstring MSYS,$(UNAME_S)))
    PLATFORM := windows
    EXE_EXT  := .exe
else
    PLATFORM := linux
    EXE_EXT  :=
endif

DEBUG ?= 0
ifeq ($(DEBUG),1)
    CFLAGS  += -g3 -O0 -DDEBUG
    LDFLAGS +=
else
    CFLAGS  += -O2 -DNDEBUG
endif

SRC_DIR   := source
TEST_DIR  := tests
BUILD_DIR := build
OBJ_DIR   := $(BUILD_DIR)/obj/$(PLATFORM)

SRCS      := $(wildcard $(SRC_DIR)/*.c)
TESTS     := $(wildcard $(TEST_DIR)/*.c)

SRC_OBJS  := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/source/%.o,$(SRCS))
TEST_OBJS := $(patsubst $(TEST_DIR)/%.c,$(OBJ_DIR)/tests/%.o,$(TESTS))
DEPS      := $(SRC_OBJS:.o=.d) $(TEST_OBJS:.o=.d)
BINS      := $(patsubst $(TEST_DIR)/%.c,$(BUILD_DIR)/%$(EXE_EXT),$(TESTS))

.PHONY: all debug clean

all: $(BINS)

debug:
	$(MAKE) DEBUG=1 all

$(BUILD_DIR)/%$(EXE_EXT): $(OBJ_DIR)/tests/%.o $(SRC_OBJS) | $(BUILD_DIR)
	$(CC) $^ -o $@ $(LDFLAGS) $(LDLIBS)

$(OBJ_DIR)/source/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)/source
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/tests/%.o: $(TEST_DIR)/%.c | $(OBJ_DIR)/tests
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR) $(OBJ_DIR)/source $(OBJ_DIR)/tests:
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)/*

-include $(DEPS)