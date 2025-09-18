# Plugin Structure for Dual-Target Support

## Overview
Plugins are designed to compile as two targets:
1. **Binary** (`[[bin]]`) - For C host loading (compiled to ELF, then extracted to raw binary)
2. **rlib** (`[lib]`) - For Rust-to-Rust usage (native Rust library)

## Directory Structure
```
plugin_example/
├── Cargo.toml
├── src/
│   ├── lib.rs      # Core plugin logic (rlib entry point)
│   └── main.rs     # Binary entry point (wraps lib.rs)
└── build.rs        # Optional: adds header to binary
```

## lib.rs - Core Plugin Logic
```rust
#![no_std]

// Public Rust API (for rlib users)
pub mod api {
    pub fn add(a: i32, b: i32) -> i32 {
        a + b
    }

    pub fn multiply(a: i32, b: i32) -> i32 {
        a * b
    }
}

// FFI exports (for binary/C host)
#[no_mangle]
pub extern "C" fn plugin_add(a: i32, b: i32) -> i32 {
    api::add(a, b)
}

#[no_mangle]
pub extern "C" fn plugin_multiply(a: i32, b: i32) -> i32 {
    api::multiply(a, b)
}

// Plugin metadata
#[no_mangle]
pub static PLUGIN_VERSION: u32 = 0x01000000;

#[no_mangle]
pub extern "C" fn plugin_init(host_interface: *const HostInterface) -> i32 {
    // Initialize plugin
    0
}
```

## main.rs - Binary Entry Point
```rust
#![no_std]
#![no_main]

extern crate plugin_example;
use plugin_example::*;

#[no_mangle]
pub extern "C" fn _start() -> ! {
    // Minimal entry for binary target
    loop {}
}

// Re-export all FFI functions from lib
pub use plugin_example::{
    plugin_add,
    plugin_multiply,
    plugin_init,
    PLUGIN_VERSION,
};
```

## Cargo.toml Configuration
```toml
[package]
name = "math_plugin"
version = "0.1.0"
edition = "2021"

[lib]
name = "math_plugin"
crate-type = ["rlib"]  # Only rlib, no staticlib

[[bin]]
name = "math_plugin_bin"
path = "src/main.rs"

[profile.release]
opt-level = "z"
lto = true
codegen-units = 1
panic = "abort"
strip = true

[dependencies]
# Shared dependencies (no_std)

[target.'cfg(not(target_os = "none"))'.dependencies]
# Dependencies for rlib usage in std environments (optional)

[target.'cfg(target_os = "none")'.dependencies]
# Dependencies for bare metal (no_std)
```

## Build Process

### For Binary (C Host)
```bash
# Build as binary
cargo build --release --target aarch64-unknown-none --bin math_plugin_bin

# Extract raw binary from ELF
aarch64-none-elf-objcopy -O binary \
    target/aarch64-unknown-none/release/math_plugin_bin \
    math_plugin.raw

# Add 32-byte header
./add_header math_plugin.raw math_plugin.bin
```

### For rlib (Rust Usage)
```bash
# Build as library
cargo build --release --lib

# Use in another Rust project
[dependencies]
math_plugin = { path = "../plugins/math_plugin" }
```

## Usage Examples

### From C Host
```c
// Load binary plugin
uint8_t plugin_data[2048];
load_file("math_plugin.bin", plugin_data);
plugin_load(plugin_data, size, 0);

// Call exported function
typedef int32_t (*add_fn)(int32_t, int32_t);
add_fn add = plugin_get_export(0, "plugin_add");
int result = add(5, 3);  // Returns 8
```

### From Rust Application
```rust
// Direct library usage (no FFI!)
use math_plugin::api;

fn main() {
    let result = api::add(5, 3);  // Native Rust call
    assert_eq!(result, 8);

    let product = api::multiply(4, 7);
    assert_eq!(product, 28);
}
```

## Benefits of Dual-Target Approach

### For Plugin Developers
- Write once, use everywhere
- Same logic for C and Rust hosts
- Better testing (can unit test as rlib)
- Type safety in Rust ecosystem

### For Framework Users
- C applications: Load as binary plugin
- Rust applications: Use as native library
- Mixed systems: Both simultaneously
- No code duplication

### Performance
- Binary: Small overhead (FFI boundary)
- rlib: Zero overhead (native Rust)
- Shared optimization benefits

## Design Patterns

### 1. Core Logic Separation
Keep plugin logic in `lib.rs`, minimal wrapper in `main.rs`

### 2. Conditional Compilation
```rust
#[cfg(feature = "binary")]
mod binary_support;

#[cfg(not(feature = "binary"))]
mod rlib_support;
```

### 3. API Versioning
```rust
pub const API_VERSION: &str = env!("CARGO_PKG_VERSION");

#[no_mangle]
pub extern "C" fn plugin_version() -> *const u8 {
    API_VERSION.as_ptr()
}
```

### 4. Safe FFI Wrapper
```rust
// Safe Rust API
pub fn safe_operation(data: &[u8]) -> Result<u32, Error> {
    // Implementation
}

// FFI wrapper
#[no_mangle]
pub extern "C" fn plugin_operation(data: *const u8, len: usize) -> i32 {
    let slice = unsafe { slice::from_raw_parts(data, len) };
    match safe_operation(slice) {
        Ok(val) => val as i32,
        Err(_) => -1,
    }
}
```

## Testing Strategy

### Unit Tests (rlib)
```rust
#[cfg(test)]
mod tests {
    use super::api::*;

    #[test]
    fn test_add() {
        assert_eq!(add(2, 3), 5);
    }
}
```

### Integration Tests (binary)
```bash
# Build plugin
make plugin

# Load in test harness
./test_loader math_plugin.bin

# Verify in QEMU
qemu-system-aarch64 -kernel test_system.bin
```

## Migration Path

### Existing Binary-Only Plugins
1. Move core logic to lib.rs
2. Add Rust API alongside FFI
3. Update Cargo.toml for dual targets
4. No breaking changes for C host

### Existing Rust Libraries
1. Add FFI exports
2. Create main.rs for binary target
3. Add build script for header
4. Deploy as plugin

## Conclusion
This dual-target approach provides maximum flexibility:
- Single codebase
- Multiple deployment options
- Optimal performance for each use case
- Gradual migration path