CC      ?= cc
CFLAGS  := -std=c11 -Wall -Wextra -Werror -pedantic -Isrc
LDFLAGS := -lm

SRC_DIR   := src
TEST_DIR  := tests
BUILD_DIR := build
BIN       := silt
TEST_BIN  := test_runner

SRCS      := $(wildcard $(SRC_DIR)/*.c)
OBJS      := $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(SRCS))
LIB_OBJS  := $(filter-out $(BUILD_DIR)/main.o, $(OBJS))
TEST_SRCS := $(wildcard $(TEST_DIR)/*.c)
DEPS      := $(OBJS:.o=.d)

.PHONY: all debug sanitize test clean

all: CFLAGS += -O2
all: $(BIN)

debug: CFLAGS += -g3 -O0 -DDEBUG
debug: clean $(BIN)

sanitize: CFLAGS += -g3 -O1 -fsanitize=address,undefined -fno-omit-frame-pointer
sanitize: LDFLAGS += -fsanitize=address,undefined
sanitize: clean $(BIN)

$(BIN): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

test: CFLAGS += -g3 -O1 -D_POSIX_C_SOURCE=200809L -fsanitize=address,undefined -fno-omit-frame-pointer
test: LDFLAGS += -fsanitize=address,undefined
test: clean $(LIB_OBJS)
	$(CC) $(CFLAGS) $(TEST_SRCS) $(LIB_OBJS) -o $(TEST_BIN) $(LDFLAGS)
	./$(TEST_BIN)

clean:
	rm -rf $(BUILD_DIR) $(BIN) $(TEST_BIN)

-include $(DEPS)
