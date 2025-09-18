# Data Model: Bare Metal Plugin System

## Core Entities

### 1. Plugin Header
**Purpose**: Metadata for plugin validation and loading (32 bytes total)
**Fields**:
- `magic: u32` - Magic number (0x504C4746 "PLGF")
- `version: u32` - Interface version (0x00010000 for v1.0.0)
- `size: u32` - Total plugin size including header
- `entry: u32` - Entry point offset from header start
- `exports: u32` - Export table offset from header start
- `code_size: u32` - Size of code section in bytes
- `data_size: u32` - Size of data section in bytes
- `checksum: u32` - CRC32 checksum of entire plugin

**Validation Rules**:
- Magic must equal 0x504C4746
- Version must be compatible (major version match)
- Size must be < MAX_PLUGIN_SIZE (8KB)
- Entry and exports must be within plugin bounds
- Checksum must match calculated value

### 2. Export Table
**Purpose**: Registry of functions exported by plugin
**Fields**:
- `count: u32` - Number of exported functions
- `entries: Array<ExportEntry>` - Export entries

**ExportEntry**:
- `name_offset: u32` - Offset to null-terminated name string
- `func_offset: u32` - Offset to function code

**Validation Rules**:
- Count must be > 0 and < MAX_EXPORTS (32)
- All offsets must be within plugin bounds
- Names must be null-terminated within bounds

### 3. Plugin Registry
**Purpose**: Host-side tracking of loaded plugins
**Fields**:
- `slot: u8` - Plugin slot number (0-3)
- `state: PluginState` - Current plugin state
- `base_addr: usize` - Memory base address
- `header: PluginHeader` - Cached header
- `exports: ExportTable*` - Pointer to export table

**PluginState enum**:
- `EMPTY` - No plugin loaded
- `LOADING` - Plugin being loaded
- `READY` - Plugin initialized and ready
- `ERROR` - Plugin in error state

**Validation Rules**:
- Only one plugin per slot
- State transitions must be valid
- Base address must be aligned (16-byte)

### 4. Host Interface
**Purpose**: Services provided by host to plugins
**Fields**:
- `version: u32` - Host interface version
- `log: fn(*const u8)` - Logging function
- `get_tick: fn() -> u32` - Get system tick counter

**Validation Rules**:
- Version must match plugin expectations
- All function pointers must be valid

### 5. Plugin Interface
**Purpose**: Standard interface implemented by plugins
**Fields**:
- `init: fn(*const HostInterface) -> i32` - Initialize plugin
- `execute: fn(u32, *const u8, *mut u8) -> i32` - Execute command
- `shutdown: fn() -> i32` - Cleanup plugin

**Return Codes**:
- `0` - Success
- `-1` - Invalid parameter
- `-2` - Not supported
- `-3` - Internal error

## Memory Layout

```
0x20000000 ┌─────────────────┐
           │   Host Code     │
           │   (< 8KB)       │
0x20002000 ├─────────────────┐
           │   Host Data     │
           │   (2KB)         │
0x20002800 ├─────────────────┐
           │ Plugin Slot 0   │
           │   (2KB)         │
0x20003000 ├─────────────────┐
           │ Plugin Slot 1   │
           │   (2KB)         │
0x20003800 ├─────────────────┐
           │ Plugin Slot 2   │
           │   (2KB)         │
0x20004000 ├─────────────────┐
           │ Plugin Slot 3   │
           │   (2KB)         │
0x20004800 └─────────────────┘
```

## State Transitions

### Plugin State Machine
```
EMPTY ──load──> LOADING ──init──> READY
  ▲                │                 │
  └────error───────┴─────error───────┤
                                     ▼
                                   ERROR
```

### Loading Sequence
1. Validate plugin header
2. Check version compatibility
3. Verify checksum
4. Copy to target slot
5. Relocate addresses
6. Call plugin init
7. Update registry

## Data Constraints

### Size Limits
- Max plugin size: 8KB
- Max export count: 32
- Max name length: 64 bytes
- Plugin slot count: 4
- Total RAM budget: 16KB

### Alignment Requirements
- Plugin base: 16-byte aligned
- Function pointers: 4-byte aligned
- Data structures: Natural alignment

### Endianness
- All multi-byte values: Little-endian
- Matches ARM AArch64 native format

## Sample Plugin Export Table

```c
// Math plugin exports
export_table_t math_exports = {
    .count = 4,
    .entries = {
        {.name_offset = 0x100, .func_offset = 0x200}, // "add"
        {.name_offset = 0x104, .func_offset = 0x220}, // "sub"
        {.name_offset = 0x108, .func_offset = 0x240}, // "mul"
        {.name_offset = 0x10C, .func_offset = 0x260}, // "div"
    }
};
```

## Error Handling

### Load Errors
- `INVALID_MAGIC` - Wrong magic number
- `VERSION_MISMATCH` - Incompatible version
- `SIZE_OVERFLOW` - Plugin too large
- `CHECKSUM_FAIL` - Checksum mismatch
- `SLOT_FULL` - No available slots

### Runtime Errors
- `NULL_POINTER` - Invalid pointer access
- `OUT_OF_BOUNDS` - Memory access violation
- `STACK_OVERFLOW` - Stack limit exceeded
- `INVALID_COMMAND` - Unknown command ID

## Serialization Format

### Plugin Binary Layout (Raw Binary Format)
```
Offset  Size  Description
0x0000  32    Plugin Header (custom format)
0x0020  var   Code Section (position-independent)
0x????  var   Data Section (initialized data)
0x????  var   Export Table
0x????  var   String Table (function names)
```

### Binary Generation Process
1. Compile Rust to ELF with PIE flags
2. Run `plugin-builder` tool (Rust-based post-processor):
   ```bash
   plugin-builder \
     --input target/aarch64-unknown-none/release/plugin_bin \
     --output plugin.bin \
     --exports plugin_init,plugin_process
   ```
3. Plugin-builder performs:
   - Parse ELF and extract symbol table
   - Generate export table from specified symbols
   - Extract raw binary sections
   - Create 32-byte header with correct offsets
   - Calculate CRC32 checksum
   - Combine: header + raw code + export table

### Wire Format (if needed)
- Not applicable for this bare metal implementation
- Plugins are loaded as raw binaries

## Performance Considerations

### Memory Access
- Direct function calls (no indirection)
- Zero-copy data exchange
- Cache-aligned structures

### Optimization Opportunities
- Inline small functions
- Const propagation for fixed addresses
- Dead code elimination via LTO

## Security Considerations

### Validation Points
1. Header validation before any execution
2. Bounds checking on all offsets
3. Version compatibility check
4. Checksum verification

### Isolation
- No memory protection (as per requirements)
- Trust boundary at plugin load time
- No runtime sandboxing

## Future Extensions

### Potential Enhancements
1. Dynamic plugin discovery
2. Plugin dependencies
3. Shared data sections
4. Inter-plugin communication
5. Hot reload capability

### Versioning Strategy
- Major version: Breaking changes
- Minor version: Backward compatible additions
- Patch version: Bug fixes only