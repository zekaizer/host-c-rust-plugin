# Main Makefile for Bare Metal Plugin System

.PHONY: all clean host plugins plugin-builder test

# Default target
all: plugin-builder host plugins

# Build plugin-builder tool
plugin-builder:
	@echo "Building plugin-builder tool..."
	@cd tools/plugin-builder && cargo build --release

# Build host
host:
	@echo "Building host..."
	@$(MAKE) -C host release

# Build plugins
plugins: plugin-builder
	@echo "Building plugins..."
	@cd plugins/sample_math && cargo build --release --bin plugin
	@cd plugins/minimal_poc && cargo build --release
	@echo "Converting to plugin format..."
	@aarch64-none-elf-objcopy -O binary \
		plugins/sample_math/target/aarch64-unknown-none/release/plugin \
		plugins/sample_math.bin
	@aarch64-none-elf-objcopy -O binary \
		plugins/minimal_poc/target/aarch64-unknown-none/release/minimal_poc \
		plugins/minimal_poc.bin
	@echo "Plugin sizes:"
	@ls -la plugins/*.bin

# Build system binary (host + plugins)
system: host plugins
	@echo "Creating system binary..."
	@cat host/host.bin > system.bin
	@cat plugins/sample_math.bin >> system.bin
	@cat plugins/minimal_poc.bin >> system.bin
	@echo "System binary created: system.bin"
	@ls -la system.bin

# Run in QEMU
qemu: system
	@echo "Running in QEMU..."
	qemu-system-aarch64 \
		-machine virt \
		-cpu cortex-a57 \
		-m 128M \
		-nographic \
		-kernel system.bin

# Clean everything
clean:
	@echo "Cleaning..."
	@$(MAKE) -C host clean
	@cd tools/plugin-builder && cargo clean
	@cd plugins/sample_math && cargo clean
	@cd plugins/minimal_poc && cargo clean
	@rm -f plugins/*.bin system.bin
	@echo "Clean complete"

# Check sizes
size: host plugins
	@echo "=== Size Report ==="
	@echo "Host:"
	@aarch64-none-elf-size host/host.elf
	@echo ""
	@echo "Plugins:"
	@ls -la plugins/*.bin 2>/dev/null || echo "No plugins built yet"
	@echo ""
	@echo "Total system size:"
	@if [ -f system.bin ]; then \
		echo "$$(ls -la system.bin | awk '{print $$5}') bytes"; \
	else \
		echo "System not built yet"; \
	fi

# Run tests
test:
	@echo "Running tests..."
	@bash tests/size/test_size_limits.sh

.PHONY: help
help:
	@echo "Bare Metal Plugin System Build"
	@echo ""
	@echo "Targets:"
	@echo "  all          - Build everything (default)"
	@echo "  plugin-builder - Build the plugin-builder tool"
	@echo "  host         - Build the host system"
	@echo "  plugins      - Build all plugins"
	@echo "  system       - Build complete system binary"
	@echo "  qemu         - Run system in QEMU"
	@echo "  clean        - Clean all build artifacts"
	@echo "  size         - Show size report"
	@echo "  test         - Run tests"
	@echo "  help         - Show this help"