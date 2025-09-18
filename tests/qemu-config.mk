# QEMU Configuration for Testing

# QEMU binary
QEMU = qemu-system-aarch64

# QEMU machine configuration
QEMU_MACHINE = virt
QEMU_CPU = cortex-a57
QEMU_MEMORY = 128M

# QEMU flags
QEMU_FLAGS = -machine $(QEMU_MACHINE)
QEMU_FLAGS += -cpu $(QEMU_CPU)
QEMU_FLAGS += -m $(QEMU_MEMORY)
QEMU_FLAGS += -nographic
QEMU_FLAGS += -no-reboot
QEMU_FLAGS += -semihosting

# Debug flags
QEMU_DEBUG_FLAGS = -s -S
QEMU_DEBUG_FLAGS += -d int,cpu_reset

# GDB configuration
GDB = aarch64-none-elf-gdb
GDB_PORT = 1234

# Test kernel image
TEST_KERNEL ?= system.bin

# Run test
.PHONY: qemu-run
qemu-run: $(TEST_KERNEL)
	@echo "Running in QEMU..."
	@$(QEMU) $(QEMU_FLAGS) -kernel $(TEST_KERNEL)

# Run with debugging
.PHONY: qemu-debug
qemu-debug: $(TEST_KERNEL)
	@echo "Starting QEMU in debug mode..."
	@echo "Connect GDB with: $(GDB) -ex 'target remote :$(GDB_PORT)'"
	@$(QEMU) $(QEMU_FLAGS) $(QEMU_DEBUG_FLAGS) -kernel $(TEST_KERNEL)

# Run with monitor
.PHONY: qemu-monitor
qemu-monitor: $(TEST_KERNEL)
	@echo "Starting QEMU with monitor..."
	@$(QEMU) $(QEMU_FLAGS) -monitor stdio -kernel $(TEST_KERNEL)

# Check QEMU installation
.PHONY: check-qemu
check-qemu:
	@which $(QEMU) > /dev/null 2>&1 || { \
		echo "Error: QEMU not found!"; \
		echo "Install with: brew install qemu (macOS)"; \
		echo "Or: sudo apt install qemu-system-aarch64 (Ubuntu)"; \
		exit 1; \
	}
	@echo "QEMU found: $$(which $(QEMU))"
	@$(QEMU) --version | head -n1

# Export for other makefiles
export QEMU QEMU_FLAGS