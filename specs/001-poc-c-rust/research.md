# Research: Bare Metal Plugin System Implementation

## Executive Summary
This document consolidates research findings for implementing a bare metal embedded plugin system with C host and Rust plugins on ARM AArch64, targeting extreme size optimization (<16KB) and position-independent execution.

## Key Technical Decisions

### 1. Plugin Binary Format
**Decision**: Raw binary format with custom header
**Rationale**:
- ELF overhead is prohibitive (>65KB for minimal file)
- Raw binary extracted via `objcopy -O binary`
- Custom 32-byte header provides necessary metadata
- Total overhead: ~32 bytes vs 65KB+ for ELF
**Alternatives considered**:
- ELF format: Rejected due to 65KB+ overhead (tested)
- Custom container: More complex than needed for PoC

### 2. Position Independent Code Strategy
**Decision**: Use `-fPIE` and `-pie` flags with GOT/PLT relocation
**Rationale**:
- Standard approach for position-independent executables
- Supported by both GCC (for C) and rustc
- Minimal runtime overhead with proper optimization
**Alternatives considered**:
- PC-relative addressing only: Too restrictive for plugin functionality
- Runtime patching: Complex and error-prone

### 3. Plugin Interface Design
**Decision**: Function table-based interface with versioning
**Rationale**:
- Simple and efficient for bare metal
- Easy to extend without breaking compatibility
- Minimal overhead (single pointer indirection)
**Alternatives considered**:
- Symbol-based linking: Requires complex runtime linker
- Message passing: Too much overhead for embedded

### 4. Memory Layout
**Decision**: Static memory regions with fixed plugin slots
**Rationale**:
- No heap allocation required
- Predictable memory usage
- Simple loader implementation
**Alternatives considered**:
- Dynamic allocation: Not suitable for bare metal
- Single contiguous region: Less flexible for multiple plugins

### 5. Host-Plugin Communication
**Decision**: Shared memory with function pointers
**Rationale**:
- Zero-copy data exchange
- Minimal overhead
- Direct function calls
**Alternatives considered**:
- Serialization: Too much overhead
- IPC mechanisms: Not applicable for bare metal

### 6. Build Optimization Strategy
**Decision**: LTO + size optimization + dead code elimination
**Rationale**:
- LTO enables cross-module optimization
- `-Os` for size-optimized code generation
- Strip all unnecessary symbols and sections
**Build flags identified**:
- Rust: `opt-level = "z"`, `lto = true`, `codegen-units = 1`, `strip = true`
- C: `-Os`, `-flto`, `-ffunction-sections`, `-fdata-sections`, `-Wl,--gc-sections`

### 7. Testing Approach
**Decision**: QEMU-based testing with custom test harness
**Rationale**:
- No hardware required for development
- Reproducible test environment
- GDB debugging support
**Alternatives considered**:
- Hardware testing only: Slow iteration cycle
- Unit tests only: Insufficient for integration testing

### 8. Plugin Loading Process
**Decision**: Direct loading of raw binary with header validation
**Rationale**:
- No ELF parsing required
- Simple memory copy operation
- Minimal loader complexity
**Process**:
1. Read and validate custom plugin header (32 bytes)
2. Copy raw binary to target memory slot
3. Apply relocations if needed (PC-relative fixups)
4. Initialize plugin via entry point
5. Register plugin in host registry

### 9. Error Handling
**Decision**: Return codes with minimal error context
**Rationale**:
- No exceptions in bare metal
- Minimal code size overhead
- Clear success/failure indication
**Alternatives considered**:
- Panic/abort: Too drastic for plugin failures
- Complex error types: Too much overhead

### 10. Sample Plugin Implementation
**Decision**: Dual-target plugin (binary + rlib)
**Rationale**:
- Binary for C host loading
- rlib for Rust-to-Rust usage
- Code reuse across ecosystems
**Features**:
- Exports as both raw binary and Rust library
- Same code, different compilation targets
- Enables Rust plugin ecosystem

### 11. Rust Library (rlib) Support
**Decision**: Plugins compilable as both binary and rlib
**Rationale**:
- Rust applications can use plugins directly via rlib
- No FFI overhead for Rust-to-Rust calls
- Better type safety within Rust ecosystem
**Implementation**:
- `crate-type = ["rlib"]` for library
- `[[bin]]` section for binary target
- `#[no_mangle]` exports for binary
- Public Rust API for rlib usage

### 12. Plugin Post-Processing Tool
**Decision**: Rust-based `plugin-builder` tool
**Rationale**:
- Unified Rust toolchain (no need for separate C tools)
- Type-safe ELF parsing with `goblin` crate
- Cross-platform host tool (std environment)
- Automated export discovery from symbol table
**Implementation**:
- Standalone Rust binary (uses std)
- Parses ELF to extract symbols
- Generates plugin format automatically
- Validates size constraints

## Architecture Overview

```
┌─────────────┐     ┌──────────────┐
│   C Host    │────▶│ Plugin Loader│
└─────────────┘     └──────────────┘
       │                    │
       │                    ▼
       │            ┌──────────────┐
       │            │ Rust Plugin  │
       │            │   (binary)   │
       │            └──────────────┘
       │                    │
       ▼                    ▼
┌─────────────┐     ┌──────────────┐
│Host Services│◀────│Plugin Table  │
│  (logging)  │     │  (exports)   │
└─────────────┘     └──────────────┘
```

## Technical Specifications

### Plugin Header Structure (32 bytes)
```c
typedef struct {
    uint32_t magic;      // 0x504C4746 "PLGF"
    uint32_t version;    // Interface version
    uint32_t size;       // Total size including header
    uint32_t entry;      // Entry point offset from header
    uint32_t exports;    // Export table offset from header
    uint32_t code_size;  // Size of code section
    uint32_t data_size;  // Size of data section
    uint32_t checksum;   // CRC32 of entire plugin
} plugin_header_t;  // Exactly 32 bytes
```

### Export Table Structure
```c
typedef struct {
    uint32_t count;      // Number of exports
    struct {
        uint32_t name_offset;
        uint32_t func_offset;
    } entries[];
} export_table_t;
```

### Host Interface Structure
```c
typedef struct {
    void (*log)(const char* msg);
    void* (*alloc)(size_t size);  // Optional, may return NULL
    void (*free)(void* ptr);      // Optional, no-op if no alloc
} host_interface_t;
```

## Build Configuration

### Rust Plugin Cargo.toml
```toml
[package]
name = "plugin_example"
version = "0.1.0"

[lib]
crate-type = ["rlib"]  # Rust library for Rust-to-Rust usage
path = "src/lib.rs"

[[bin]]
name = "plugin_binary"  # Binary for C host loading
path = "src/main.rs"

[profile.release]
opt-level = "z"
lto = true
codegen-units = 1
panic = "abort"
strip = true

[dependencies]
# No std dependencies

[build]
target = "aarch64-unknown-none"
```

### C Host Makefile flags
```makefile
CFLAGS = -Os -flto -ffunction-sections -fdata-sections
CFLAGS += -ffreestanding -nostdlib -fno-builtin -fPIE
LDFLAGS = -Wl,--gc-sections -Wl,-Map=output.map
LDFLAGS += -Wl,--oformat=binary  # Direct binary output

# Plugin extraction from Rust ELF
plugin.bin: plugin.elf
	aarch64-none-elf-objcopy -O binary $< $@
```

## Risk Mitigation

1. **Size overflow**: Monitor binary size at each build, fail fast if >16KB
2. **Plugin crashes**: Validate all plugin memory access, sandbox execution
3. **Version mismatch**: Strict version checking, clear error reporting
4. **Loading failures**: Comprehensive validation before execution
5. **Memory corruption**: Use static bounds checking, no dynamic allocation

## Next Steps (Phase 1)
1. Design detailed data models for plugin system
2. Create API contracts for host-plugin interface
3. Generate contract tests
4. Create quickstart guide for testing

## Size Analysis Update

### ELF vs Raw Binary Comparison
Based on actual testing with `aarch64-none-elf-gcc`:
- **Minimal ELF file**: 65,896 bytes (stripped)
- **Raw binary of same code**: 4 bytes
- **Overhead ratio**: >16,000x

This confirms that ELF format is completely unsuitable for our 16KB target.

### Final Format Decision
- **Plugin format**: Raw binary with 32-byte custom header
- **Total overhead**: 32 bytes per plugin
- **Extraction method**: `aarch64-none-elf-objcopy -O binary`
- **Loading method**: Direct memory copy, no parsing

## Conclusion
All technical unknowns have been resolved. The raw binary format with custom header provides minimal overhead while maintaining necessary metadata. This approach ensures we can meet the 16KB total size target while supporting multiple plugins.