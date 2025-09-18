# Quickstart Guide: Bare Metal Plugin Framework & Infrastructure

## Overview
This guide demonstrates the **plugin framework and loading infrastructure**, not specific plugin implementations. The focus is on:
- Plugin loader mechanism (C host)
- Plugin format and ABI (raw binary with custom header)
- Dynamic loading infrastructure
- PoC validation of the framework

## Prerequisites

### Required Tools
- **GCC cross-compiler for bare metal**: `aarch64-none-elf-gcc` (NOT `aarch64-linux-gnu-gcc`!)
- Rust with AArch64 target: `rustup target add aarch64-unknown-none`
- **Plugin-builder tool**: Build from `tools/plugin-builder` (Rust-based)
- QEMU for testing: `qemu-system-aarch64`
- Make or similar build tool
- (Optional) GDB for debugging: `aarch64-none-elf-gdb`

### Installation Commands
```bash
# Install ARM bare metal toolchain (NOT linux toolchain!)
# Download from: https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads
# Or use package manager:
# macOS: brew install --cask gcc-arm-embedded
# Ubuntu: Download and extract aarch64-none-elf toolchain manually

# Verify installation
aarch64-none-elf-gcc --version  # Should show bare metal compiler

# Install Rust target
rustup target add aarch64-unknown-none

# Install QEMU
sudo apt-get install qemu-system-aarch64

# Install GDB (optional)
sudo apt-get install gdb-multiarch
```

## Quick Test - Framework Validation

### 1. Build the Plugin Loader (Host Framework)
```bash
cd host
make clean
make release
# Output: host.bin (< 8KB) - The plugin framework/loader
```

### 2. Build Minimal PoC Plugin
```bash
# This is just to validate the framework can load plugins
cd plugins/minimal_poc
cargo build --release --target aarch64-unknown-none
# Output: ELF file (will be converted to raw binary)
```

### 3. Create Plugin Binary with Rust Tool
```bash
# First, build the plugin-builder tool
cd tools/plugin-builder
cargo build --release
cd ../..

# Build plugin ELF
cd plugins/minimal_poc
cargo build --release --target aarch64-unknown-none --bin minimal_poc_bin

# Convert to plugin format using plugin-builder
../../tools/plugin-builder/target/release/plugin-builder \
  --input target/aarch64-unknown-none/release/minimal_poc_bin \
  --output minimal_poc.bin \
  --exports plugin_init,plugin_process \
  --verbose

# Output shows:
# ✅ Plugin built successfully:
#    Size: 256 bytes
#    Exports: plugin_init, plugin_process
```

### 4. Run in QEMU
```bash
# Combine host and plugin for testing
cat host.elf sample_math.bin > system.bin

# Run in QEMU
qemu-system-aarch64 \
  -machine virt \
  -cpu cortex-a57 \
  -m 128M \
  -nographic \
  -kernel system.bin
```

### Expected Output (Framework Validation)
```
[HOST] Plugin Framework v1.0.0
[HOST] Initializing plugin loader...
[HOST] Plugin slots available: 4
[HOST] Loading plugin to slot 0...
[HOST] - Validating header: PASS (magic=0x504C4746)
[HOST] - Size check: PASS (1024 bytes < 2KB limit)
[HOST] - Relocating to 0x20002800
[HOST] - Calling plugin entry point
[PLUGIN] PoC plugin initialized
[HOST] Plugin loaded successfully
[HOST] Framework validation: PASSED
```

## Framework Architecture Tutorial

### Step 1: Understanding the Plugin Loader Infrastructure

The host framework provides:
- **Plugin discovery**: Identifies valid plugin binaries
- **Header validation**: Checks magic, version, checksum
- **Memory management**: Allocates slots, handles relocation
- **ABI interface**: Standard calling convention
- **Error handling**: Safe loading/unloading

### Step 2: Dual-Target Plugin Setup (Binary + rlib)

Create plugin structure for both targets:

#### lib.rs - Core Logic (works as rlib)
Create `plugins/minimal_poc/src/lib.rs`:
```rust
#![no_std]

// Public Rust API - for rlib users
pub mod api {
    pub fn process_data(input: u32) -> u32 {
        input * 2  // Simple operation
    }
}

// FFI exports - for binary/C host
#[no_mangle]
pub extern "C" fn plugin_process(input: u32) -> u32 {
    api::process_data(input)
}

#[repr(C)]
pub struct HostInterface {
    pub version: u32,
    pub log: extern "C" fn(*const u8),
}

static mut HOST: Option<&HostInterface> = None;

#[no_mangle]
pub extern "C" fn plugin_init(host: *const HostInterface) -> i32 {
    unsafe {
        HOST = Some(&*host);
        if let Some(h) = HOST {
            (h.log)(b"[PoC] Plugin initialized\0".as_ptr());
        }
    }
    0
}

#### main.rs - Binary Entry Point
Create `plugins/minimal_poc/src/main.rs`:
```rust
#![no_std]
#![no_main]

// Re-export everything from lib
pub use minimal_poc::*;

#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! {
    loop {}
}

#[no_mangle]
pub extern "C" fn _start() -> ! {
    loop {}
}
```

#### Cargo.toml - Dual Target Configuration
Create `plugins/minimal_poc/Cargo.toml`:
```toml
[package]
name = "minimal_poc"
version = "0.1.0"
edition = "2021"

[lib]
crate-type = ["rlib"]  # For Rust-to-Rust usage

[[bin]]
name = "minimal_poc_bin"  # For C host loading
path = "src/main.rs"

[profile.release]
opt-level = "z"
lto = true
codegen-units = 1
panic = "abort"
strip = true

[dependencies]
# no_std only
```

Create `.cargo/config.toml`:
```toml
[build]
target = "aarch64-unknown-none"

[target.aarch64-unknown-none]
linker = "rust-lld"
rustflags = [
  "-C", "link-arg=-Tplugin.ld",
  "-C", "relocation-model=pie",
]
```

### Step 2: Build Both Targets
```bash
cd plugins/minimal_poc

# Build as rlib (for Rust usage)
cargo build --lib --release

# Build as binary (for C host)
cargo build --bin minimal_poc_bin --release --target aarch64-unknown-none

# Use plugin-builder tool to create final plugin
plugin-builder \
  --input target/aarch64-unknown-none/release/minimal_poc_bin \
  --output minimal_poc.bin \
  --exports plugin_init,plugin_process \
  --version 0x00010000

# Or use make for automation
make plugin

# Check sizes
ls -lh target/*/release/*.rlib  # rlib for Rust
ls -lh minimal_poc.bin          # Binary for C host (should be < 2KB)
```

### Step 2.5: Using Plugin from Rust (rlib)
```rust
// In another Rust project's Cargo.toml
[dependencies]
minimal_poc = { path = "../plugins/minimal_poc" }

// In Rust code
use minimal_poc::api;

fn main() {
    let result = api::process_data(42);  // Native Rust call, no FFI!
    println!("Result: {}", result);     // Output: 84
}
```

### Step 3: Host Framework Implementation (Plugin Loader)

Core framework components:
```c
// plugin_loader.c - The framework core
typedef struct {
    plugin_header_t header;
    uint8_t* base_addr;
    plugin_state_t state;
} plugin_slot_t;

static plugin_slot_t slots[4];  // Framework manages 4 slots

// Framework API - this is what we're building
int32_t plugin_load(const uint8_t* data, size_t size, uint8_t slot) {
    // 1. Validate header
    plugin_header_t* hdr = (plugin_header_t*)data;
    if (hdr->magic != PLUGIN_MAGIC) return -1;

    // 2. Size check (framework constraint)
    if (size > 2048) return -2;  // 2KB per slot

    // 3. Copy to designated memory slot
    void* slot_addr = (void*)(0x20002800 + slot * 0x800);
    memcpy(slot_addr, data, size);

    // 4. Call entry point (validate framework works)
    plugin_entry_fn entry = (plugin_entry_fn)(slot_addr + hdr->entry);
    return entry(&host_interface);
}
```

### Step 4: Debug with QEMU

```bash
# Start QEMU with GDB server
qemu-system-aarch64 \
  -machine virt \
  -cpu cortex-a57 \
  -m 128M \
  -nographic \
  -kernel system.bin \
  -s -S

# In another terminal, start GDB
aarch64-none-elf-gdb system.bin
(gdb) target remote :1234
(gdb) break plugin_entry
(gdb) continue
```

## Framework Testing Checklist

### Infrastructure Validation
- [ ] Plugin loader initializes correctly
- [ ] Header validation works (magic, version)
- [ ] Memory slot allocation successful
- [ ] Binary relocation to target address works
- [ ] Entry point calling convention validated

### Framework Constraints
- [ ] Host framework binary < 8KB
- [ ] PoC plugin binary < 2KB (raw)
- [ ] Total system < 16KB
- [ ] 4 plugin slots available

### Error Handling
- [ ] Invalid plugin rejected
- [ ] Version mismatch detected
- [ ] Checksum failure caught
- [ ] Null pointer handled
- [ ] Out of bounds prevented

### Performance
- [ ] Function calls < 100 cycles
- [ ] Plugin load < 1ms
- [ ] No memory leaks
- [ ] Stack usage within limits

## Common Framework Issues

### Problem: Plugin loader fails validation
**Solution**: Verify 32-byte header structure is correct

### Problem: Framework size exceeds 8KB
**Solution**: Remove debug code, enable LTO, use size optimization

### Problem: Plugin doesn't relocate properly
**Solution**: Check PIE compilation flags, verify base addresses

### Problem: ABI mismatch between C/Rust
**Solution**: Ensure #[repr(C)], extern "C", proper alignment

### Problem: Memory slots overlap
**Solution**: Verify slot boundaries (0x800 bytes each)

## Advanced Testing

### Stress Test
```bash
# Load multiple plugins
for i in {0..3}; do
  cp sample_math.bin plugin_$i.bin
done

# Test concurrent execution
./run_stress_test.sh
```

### Performance Profiling
```bash
# Run with performance counters
qemu-system-aarch64 \
  -machine virt \
  -cpu cortex-a57,pmu=on \
  -append "perf" \
  -kernel system.bin
```

### Memory Analysis
```bash
# Check memory map
aarch64-none-elf-nm --size-sort host.elf
aarch64-none-elf-objdump -h sample_math
```

## Framework Validation Script

Create `validate_framework.sh`:
```bash
#!/bin/bash

echo "=== Plugin Framework Validation ==="

# Check framework size
FRAMEWORK_SIZE=$(stat -c%s host.bin)
POC_PLUGIN_SIZE=$(stat -c%s minimal_poc.bin)

echo "Framework size: $FRAMEWORK_SIZE bytes (limit: 8KB)"
echo "PoC plugin size: $POC_PLUGIN_SIZE bytes (limit: 2KB)"

# Validate constraints
if [ $FRAMEWORK_SIZE -gt 8192 ]; then
    echo "ERROR: Framework exceeds 8KB!"
    exit 1
fi

if [ $POC_PLUGIN_SIZE -gt 2048 ]; then
    echo "ERROR: Plugin exceeds 2KB!"
    exit 1
fi

# Test framework loading mechanism
echo "Testing plugin loader..."
qemu-system-aarch64 \
  -machine virt \
  -cpu cortex-a57 \
  -m 128M \
  -nographic \
  -kernel system.bin \
  2>&1 | tee framework_test.log

# Verify framework operations
if grep -q "Plugin loaded via framework" framework_test.log && \
   grep -q "Framework validation: PASSED" framework_test.log; then
    echo "=== FRAMEWORK VALIDATION PASSED ==="
    exit 0
else
    echo "=== FRAMEWORK VALIDATION FAILED ==="
    exit 1
fi
```

## Next Steps - Framework Enhancement

1. **Enhance loader capabilities** - Multiple plugin support
2. **Improve validation** - CRC32 checksum verification
3. **Add hot-reload infrastructure** - Runtime plugin replacement
4. **Implement plugin registry** - Track loaded plugins
5. **Optimize framework size** - Target < 4KB for loader

## Resources

- [ARM AArch64 ABI](https://github.com/ARM-software/abi-aa)
- [Rust Embedded Book](https://docs.rust-embedded.org)
- [QEMU Documentation](https://www.qemu.org/docs/master/)
- [Position Independent Code](https://eli.thegreenplace.net/2011/11/03/position-independent-code-pic-in-shared-libraries/)