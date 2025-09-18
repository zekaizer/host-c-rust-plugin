# Claude Code Context: Bare Metal Plugin System

## Project Overview
Bare metal embedded plugin system with C host and Rust plugins for ARM AArch64.
- **Goal**: Dynamic plugin loading with <16KB total binary size
- **Architecture**: C host, Rust plugins, Position Independent Executables
- **Platform**: ARM AArch64 bare metal (qemu-system-aarch64)

## Current Technologies
- **Languages**: C (C99/C11), Rust (1.75+)
- **Target**: aarch64-unknown-none (no_std)
- **Build**: GCC with LTO, Rust with opt-level=z
- **Testing**: QEMU, custom bare metal test harness

## Key Implementation Details
- Plugin format: Raw binary (NOT ELF!) with 32-byte custom header
- ELF overhead: 65KB+ (tested) - completely unsuitable
- Raw binary extraction: `objcopy -O binary` from ELF
- Custom header: 32 bytes (magic: 0x504C4746)
- Memory layout: Fixed slots, 2KB per plugin, 16KB total
- No heap allocation, no OS dependencies
- PIE compilation but raw binary distribution
- Function table-based interface

## Build Commands
```bash
# Build plugin-builder tool (once)
cargo build --release --manifest-path tools/plugin-builder/Cargo.toml

# Host
make -C host release

# Plugin (dual target)
cargo build --lib --release  # For rlib
cargo build --bin plugin_bin --release --target aarch64-unknown-none  # For binary

# Convert to plugin format
plugin-builder \
  --input target/aarch64-unknown-none/release/plugin_bin \
  --output plugin.bin \
  --exports plugin_init,plugin_process

# Test
qemu-system-aarch64 -machine virt -cpu cortex-a57 -kernel system.bin
```

## Critical Constraints
- Binary size: <16KB total (host + plugins)
- No standard library (no_std)
- No dynamic memory allocation
- Position independent code required
- LTO and size optimization mandatory
- Plugins must work as both:
  - Raw binary for C host (via objcopy)
  - rlib for Rust usage (native library)

## File Structure
```
/
├── host/           # C host implementation
├── plugins/        # Rust plugin implementations
│   └── sample_math/
├── specs/001-poc-c-rust/
│   ├── spec.md
│   ├── plan.md
│   ├── research.md
│   ├── data-model.md
│   ├── quickstart.md
│   └── contracts/
└── tests/         # Integration tests
```

## Recent Changes
1. Defined plugin header structure and ABI
2. Created data model for plugin system
3. Established memory layout (4 slots @ 2KB each)

## Next Tasks
- Implement C host with plugin loader
- Create sample math plugin in Rust
- Setup QEMU test environment
- Verify size constraints (<16KB)