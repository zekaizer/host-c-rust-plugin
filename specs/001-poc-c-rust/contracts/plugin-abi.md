# Plugin ABI Specification

## Overview
This document defines the Application Binary Interface (ABI) for the bare metal plugin system, ensuring binary compatibility between C host and Rust plugins.

## Calling Convention
- Architecture: ARM AArch64
- ABI: AAPCS64 (ARM Procedure Call Standard)
- Registers:
  - X0-X7: Parameter/result registers
  - X8: Indirect result register
  - X9-X15: Temporary registers
  - X29: Frame pointer
  - X30: Link register
  - SP: Stack pointer

## Data Types

### Basic Types
| C Type | Rust Type | Size | Alignment |
|--------|-----------|------|-----------|
| uint8_t | u8 | 1 | 1 |
| uint16_t | u16 | 2 | 2 |
| uint32_t | u32 | 4 | 4 |
| uint64_t | u64 | 8 | 8 |
| int8_t | i8 | 1 | 1 |
| int16_t | i16 | 2 | 2 |
| int32_t | i32 | 4 | 4 |
| int64_t | i64 | 8 | 8 |
| void* | *mut u8 | 8 | 8 |
| const void* | *const u8 | 8 | 8 |
| size_t | usize | 8 | 8 |
| uintptr_t | usize | 8 | 8 |

### Structure Layout
- Packed structures: `#[repr(C, packed)]`
- Natural alignment: `#[repr(C)]`
- Field ordering: Sequential, no reordering
- Padding: Inserted for alignment

## Function Signatures

### Plugin Entry Point
```rust
#[no_mangle]
pub extern "C" fn plugin_entry(host: *const HostInterface) -> i32
```

### Export Function Signature
```rust
#[no_mangle]
pub extern "C" fn exported_function(
    cmd: u32,
    input: *const u8,
    output: *mut u8
) -> i32
```

### Host Callback Signature
```rust
type LogFn = extern "C" fn(*const u8);
type GetTickFn = extern "C" fn() -> u32;
```

## Memory Layout

### Plugin Header (16 bytes)
```
Offset  Size  Field
0x00    4     magic
0x04    4     version
0x08    4     size
0x0C    4     entry
0x10    4     exports
0x14    4     checksum
```

### Export Entry (8 bytes)
```
Offset  Size  Field
0x00    4     name_offset
0x04    4     func_offset
```

### Export Table
```
Offset  Size  Field
0x00    4     count
0x04    8*N   entries[N]
```

## Relocation Information

### PIE Requirements
- All code must be position-independent
- Use PC-relative addressing where possible
- GOT (Global Offset Table) for external symbols
- PLT (Procedure Linkage Table) for external calls

### Relocation Types
| Type | Description | Calculation |
|------|-------------|-------------|
| R_AARCH64_RELATIVE | Base relocation | base + addend |
| R_AARCH64_GLOB_DAT | Global data | symbol |
| R_AARCH64_JUMP_SLOT | PLT entry | symbol |

## Symbol Visibility

### Exported Symbols
- Must use `#[no_mangle]`
- Must use `pub extern "C"`
- Listed in export table

### Internal Symbols
- Should be stripped in release build
- Use `#[inline]` for small functions
- Local symbols not exported

## Stack Usage

### Stack Limits
- Maximum stack size: 1KB per plugin
- Stack alignment: 16 bytes
- Red zone: Not used (bare metal)

### Stack Frame
```
High Address
├──────────────┤
│ Return Addr  │
├──────────────┤
│ Frame Ptr    │
├──────────────┤
│ Local Vars   │
├──────────────┤
│ Saved Regs   │
├──────────────┤
Low Address (SP)
```

## Error Handling

### Return Values
- Success: 0
- Errors: Negative values
- No exceptions (bare metal)
- No unwinding

### Panic Behavior
- Rust: `panic = "abort"`
- No stack unwinding
- Immediate termination

## Build Flags

### Rust Compilation
```bash
rustc \
  --target aarch64-unknown-none \
  -C opt-level=z \
  -C lto=fat \
  -C codegen-units=1 \
  -C panic=abort \
  -C relocation-model=pie \
  --crate-type bin
```

### C Compilation
```bash
gcc \
  -target aarch64-none-elf \
  -Os \
  -flto \
  -fPIE \
  -ffreestanding \
  -nostdlib \
  -fno-builtin
```

### Linking
```bash
ld \
  -pie \
  --gc-sections \
  --strip-all \
  --no-undefined
```

## Version Compatibility

### Version Check
```c
#define VERSION_MAJOR(v) ((v) >> 16)
#define VERSION_MINOR(v) (((v) >> 8) & 0xFF)
#define VERSION_PATCH(v) ((v) & 0xFF)

bool is_compatible(uint32_t plugin_ver, uint32_t host_ver) {
    return VERSION_MAJOR(plugin_ver) == VERSION_MAJOR(host_ver);
}
```

### Breaking Changes
- Major version increment: ABI incompatible
- Minor version increment: Backward compatible
- Patch version increment: Binary compatible

## Testing Requirements

### ABI Compliance Tests
1. Structure size/alignment verification
2. Function signature compatibility
3. Return value validation
4. Stack usage monitoring
5. Relocation verification

### Cross-Language Tests
1. C host calling Rust plugin
2. Rust plugin calling C callbacks
3. Data structure exchange
4. Error propagation

## Security Considerations

### No Protection
- No memory protection between host/plugin
- No stack canaries
- No ASLR (fixed addresses)
- Trust established at load time

### Validation Required
- Header validation
- Checksum verification
- Bounds checking
- Version compatibility