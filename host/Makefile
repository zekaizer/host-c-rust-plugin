# Host Makefile for Bare Metal Plugin System
TARGET = host.elf
BINARY = host.bin

# Include toolchain configuration
-include toolchain.mk

# Directories
SRC_DIR = src
INC_DIR = include
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj

# Source files
SRCS = $(wildcard $(SRC_DIR)/*.c)
ASM_SRCS = ../tests/boot/startup.S
OBJS = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))
ASM_OBJS = $(OBJ_DIR)/startup.o
ALL_OBJS = $(ASM_OBJS) $(OBJS)
DEPS = $(OBJS:.o=.d)

# Compiler flags
CFLAGS += -std=c11 -Wall -Wextra -Werror
CFLAGS += -ffreestanding -nostdlib -nostartfiles
CFLAGS += -fno-builtin -fno-stack-protector
CFLAGS += -march=armv8-a -mcpu=cortex-a57
CFLAGS += -I$(INC_DIR)
CFLAGS += -MMD -MP

# Optimization flags
RELEASE_FLAGS = -Os -flto -ffunction-sections -fdata-sections
DEBUG_FLAGS = -O0 -g3 -DDEBUG

# Linker flags
LDFLAGS += -nostdlib -nostartfiles
LDFLAGS += -Wl,--gc-sections
LDFLAGS += -T linker.ld

# Default target
.PHONY: all
all: release

# Release build
.PHONY: release
release: CFLAGS += $(RELEASE_FLAGS)
release: $(BINARY)

# Debug build
.PHONY: debug
debug: CFLAGS += $(DEBUG_FLAGS)
debug: $(BINARY)

# Create directories
$(OBJ_DIR):
	@mkdir -p $(OBJ_DIR)

# Compile C files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	@echo "  CC      $<"
	@$(CC) $(CFLAGS) -c $< -o $@

# Compile assembly files
$(OBJ_DIR)/startup.o: $(ASM_SRCS) | $(OBJ_DIR)
	@echo "  AS      $<"
	@$(AS) $< -o $@

# Link ELF
$(TARGET): $(ALL_OBJS)
	@echo "  LINK    $@"
	@$(CC) $(CFLAGS) $(LDFLAGS) $(ALL_OBJS) -o $@

# Convert to binary
$(BINARY): $(TARGET)
	@echo "  OBJCOPY $@"
	@$(OBJCOPY) -O binary $< $@
	@echo "  SIZE    $<"
	@$(SIZE) $<

# Clean
.PHONY: clean
clean:
	@echo "  CLEAN"
	@rm -rf $(BUILD_DIR) $(TARGET) $(BINARY)

# Show size
.PHONY: size
size: $(TARGET)
	@$(SIZE) -A -d $<

# Include dependencies
-include $(DEPS)