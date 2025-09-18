# ARM AArch64 Cross-compilation Toolchain Configuration

# Toolchain prefix
CROSS_COMPILE = aarch64-none-elf-

# Tools
CC = $(CROSS_COMPILE)gcc
LD = $(CROSS_COMPILE)ld
AS = $(CROSS_COMPILE)as
AR = $(CROSS_COMPILE)ar
OBJCOPY = $(CROSS_COMPILE)objcopy
OBJDUMP = $(CROSS_COMPILE)objdump
SIZE = $(CROSS_COMPILE)size
NM = $(CROSS_COMPILE)nm
READELF = $(CROSS_COMPILE)readelf

# Architecture specific flags
ARCH_FLAGS = -march=armv8-a -mcpu=cortex-a57 -mgeneral-regs-only

# Check if toolchain is available
TOOLCHAIN_CHECK := $(shell which $(CC) 2>/dev/null)
ifeq ($(TOOLCHAIN_CHECK),)
    $(warning ARM AArch64 toolchain not found!)
    $(warning Please install: aarch64-none-elf-gcc)
    $(warning Or use: brew install aarch64-none-elf-gcc (macOS))
    $(warning Or use: sudo apt install gcc-aarch64-linux-gnu (Ubuntu))
    # Fallback to Linux toolchain if available
    CROSS_COMPILE = aarch64-linux-gnu-
    TOOLCHAIN_CHECK := $(shell which $(CC) 2>/dev/null)
    ifeq ($(TOOLCHAIN_CHECK),)
        $(error No suitable ARM AArch64 toolchain found)
    endif
endif

# Export for sub-makes
export CROSS_COMPILE CC LD AS AR OBJCOPY OBJDUMP SIZE NM READELF