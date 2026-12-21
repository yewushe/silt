CC      ?= cc
CFLAGS  := -std=c11 -Wall -Wextra -Werror -pedantic -Isrc
LDFLAGS := -lm

SRC_DIR   := src
BUILD_DIR := build
BIN       := silt

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(SRCS))
DEPS := $(OBJS:.o=.d)

# Default target: release/standard build
.PHONY: all
all: CFLAGS += -O2
all: $(BIN)

# Debug build with symbols and no optimizations (for gdb/lldb)
.PHONY: debug
debug: CFLAGS += -g3 -O0 -DDEBUG
debug: clean $(BIN)

# Sanitizer build (ASan + UBSan) for catching memory & UB bugs
.PHONY: sanitize
sanitize: CFLAGS += -g3 -O1 -fsanitize=address,undefined -fno-omit-frame-pointer
sanitize: LDFLAGS += -fsanitize=address,undefined
sanitize: clean $(BIN)

# Link executable
$(BIN): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

# Compile source files and auto-generate header dependency (.d) files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# Run all .slt test scripts
.PHONY: test
test: $(BIN)
	@for file in tests/*.slt; do \
		[ -e "$$file" ] || continue; \
		echo "Running $$file..."; \
		./$(BIN) "$$file" || exit 1; \
	done

# Remove build artifacts
.PHONY: clean
clean:
	rm -rf $(BUILD_DIR) $(BIN)

-include $(DEPS)	
