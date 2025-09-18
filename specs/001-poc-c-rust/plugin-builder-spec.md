# Plugin Builder Tool Specification

## Overview
`plugin-builder` is a Rust-based command-line tool that converts compiled ELF binaries into loadable plugin format for the bare metal plugin system.

## Purpose
- Parse ELF binaries to extract code and metadata
- Generate plugin header with correct offsets
- Create export table from symbol information
- Produce final plugin binary ready for loading

## Architecture

### Tool Location
```
tools/
└── plugin-builder/
    ├── Cargo.toml
    ├── src/
    │   ├── main.rs        # CLI entry point
    │   ├── elf_parser.rs  # ELF parsing logic
    │   ├── header.rs      # Header generation
    │   └── builder.rs     # Plugin assembly
    └── README.md
```

### Dependencies (Cargo.toml)
```toml
[package]
name = "plugin-builder"
version = "0.1.0"
edition = "2021"

[dependencies]
goblin = "0.7"        # ELF parsing
crc32fast = "1.3"     # CRC32 checksum
clap = { version = "4", features = ["derive"] }  # CLI
anyhow = "1.0"        # Error handling
bincode = "1.3"       # Binary serialization

[profile.release]
opt-level = 2
lto = true
```

## Command Line Interface

### Basic Usage
```bash
plugin-builder \
    --input target/aarch64-unknown-none/release/my_plugin \
    --output my_plugin.bin \
    --exports plugin_init,plugin_process \
    --version 0x00010000
```

### Arguments
- `--input, -i`: Input ELF file path
- `--output, -o`: Output plugin binary path
- `--exports, -e`: Comma-separated list of exported functions
- `--version, -v`: Plugin interface version (hex)
- `--verbose`: Enable verbose output
- `--dump-header`: Print header info after generation
- `--max-size`: Maximum allowed plugin size (default: 2048)

## Implementation Details

### 1. ELF Parser Module
```rust
use goblin::elf::Elf;

pub struct ElfInfo {
    pub entry_point: u64,
    pub text_section: Vec<u8>,
    pub data_section: Vec<u8>,
    pub symbols: HashMap<String, u64>,
}

impl ElfParser {
    pub fn parse(path: &Path) -> Result<ElfInfo> {
        let buffer = std::fs::read(path)?;
        let elf = Elf::parse(&buffer)?;

        // Extract sections
        let text = Self::extract_section(&elf, ".text")?;
        let data = Self::extract_section(&elf, ".data")?;

        // Find exported symbols
        let symbols = Self::find_symbols(&elf, &exports)?;

        Ok(ElfInfo {
            entry_point: elf.entry,
            text_section: text,
            data_section: data,
            symbols,
        })
    }
}
```

### 2. Header Generator
```rust
#[repr(C)]
pub struct PluginHeader {
    pub magic: u32,       // 0x504C4746 "PLGF"
    pub version: u32,     // Interface version
    pub size: u32,        // Total plugin size
    pub entry: u32,       // Entry point offset
    pub exports: u32,     // Export table offset
    pub code_size: u32,   // Code section size
    pub data_size: u32,   // Data section size
    pub checksum: u32,    // CRC32 checksum
}

impl PluginHeader {
    pub fn new(info: &PluginInfo) -> Self {
        PluginHeader {
            magic: 0x504C4746,
            version: info.version,
            size: info.total_size(),
            entry: 32,  // After header
            exports: 32 + info.code_size,
            code_size: info.code_size,
            data_size: info.data_size,
            checksum: 0,  // Calculated later
        }
    }
}
```

### 3. Export Table Builder
```rust
pub struct ExportTable {
    pub count: u32,
    pub entries: Vec<ExportEntry>,
}

pub struct ExportEntry {
    pub name: String,
    pub offset: u32,
}

impl ExportTable {
    pub fn from_symbols(symbols: &HashMap<String, u64>, base: u64) -> Self {
        let entries: Vec<ExportEntry> = symbols
            .iter()
            .map(|(name, addr)| ExportEntry {
                name: name.clone(),
                offset: (*addr - base) as u32,
            })
            .collect();

        ExportTable {
            count: entries.len() as u32,
            entries,
        }
    }

    pub fn serialize(&self) -> Vec<u8> {
        // Serialize to binary format
        let mut buf = Vec::new();
        buf.extend(&self.count.to_le_bytes());

        for entry in &self.entries {
            buf.extend(&entry.offset.to_le_bytes());
            // Name offset calculated during final assembly
        }

        buf
    }
}
```

### 4. Plugin Builder
```rust
pub struct PluginBuilder {
    input: PathBuf,
    output: PathBuf,
    exports: Vec<String>,
    version: u32,
}

impl PluginBuilder {
    pub fn build(&self) -> Result<()> {
        // 1. Parse ELF
        let elf_info = ElfParser::parse(&self.input)?;

        // 2. Extract raw binary using objcopy
        let raw_binary = self.extract_raw_binary()?;

        // 3. Create export table
        let export_table = ExportTable::from_symbols(
            &elf_info.symbols,
            elf_info.entry_point
        );

        // 4. Generate header
        let mut header = PluginHeader::new(&PluginInfo {
            version: self.version,
            code_size: raw_binary.len() as u32,
            data_size: 0,
        });

        // 5. Assemble plugin
        let mut plugin = Vec::new();
        plugin.extend(header.as_bytes());
        plugin.extend(&raw_binary);
        plugin.extend(&export_table.serialize());

        // 6. Calculate checksum
        let checksum = crc32fast::hash(&plugin[32..]);
        header.checksum = checksum;

        // 7. Update header with checksum
        plugin[28..32].copy_from_slice(&checksum.to_le_bytes());

        // 8. Validate size
        if plugin.len() > self.max_size {
            return Err(anyhow!("Plugin size {} exceeds limit {}",
                plugin.len(), self.max_size));
        }

        // 9. Write output
        std::fs::write(&self.output, plugin)?;

        println!("✅ Plugin built successfully:");
        println!("   Size: {} bytes", plugin.len());
        println!("   Exports: {}", self.exports.join(", "));

        Ok(())
    }

    fn extract_raw_binary(&self) -> Result<Vec<u8>> {
        // Use objcopy to extract raw binary
        let output = Command::new("aarch64-none-elf-objcopy")
            .args(&["-O", "binary"])
            .arg(&self.input)
            .arg("/tmp/temp.bin")
            .output()?;

        if !output.status.success() {
            return Err(anyhow!("objcopy failed"));
        }

        Ok(std::fs::read("/tmp/temp.bin")?)
    }
}
```

## Build Integration

### Makefile Integration
```makefile
plugin.bin: target/aarch64-unknown-none/release/plugin_bin
	plugin-builder \
		--input $< \
		--output $@ \
		--exports plugin_init,plugin_process \
		--version 0x00010000
```

### Cargo Build Script
```rust
// build.rs
use std::process::Command;

fn main() {
    // After building binary, run plugin-builder
    if std::env::var("CARGO_CFG_TARGET_OS").unwrap() == "none" {
        let out_dir = std::env::var("OUT_DIR").unwrap();

        Command::new("plugin-builder")
            .arg("--input").arg(&format!("{}/plugin_bin", out_dir))
            .arg("--output").arg(&format!("{}/plugin.bin", out_dir))
            .arg("--exports").arg("plugin_init,plugin_process")
            .status()
            .expect("Failed to run plugin-builder");
    }
}
```

## Error Handling

### Common Errors
1. **Invalid ELF**: Not a valid ELF file for target architecture
2. **Missing exports**: Specified export not found in symbol table
3. **Size overflow**: Plugin exceeds 2KB limit
4. **Missing sections**: Required .text section not found
5. **Checksum failure**: CRC32 calculation error

### Error Messages
```
Error: Plugin size 2560 bytes exceeds maximum 2048 bytes
Hint: Enable more aggressive optimization or reduce code size

Error: Export 'plugin_foo' not found in symbol table
Available exports: plugin_init, plugin_process, plugin_shutdown
```

## Testing

### Unit Tests
```rust
#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_header_generation() {
        let header = PluginHeader::new(&test_info());
        assert_eq!(header.magic, 0x504C4746);
        assert_eq!(header.entry, 32);
    }

    #[test]
    fn test_checksum_calculation() {
        let data = vec![0u8; 100];
        let crc = crc32fast::hash(&data);
        assert_ne!(crc, 0);
    }
}
```

### Integration Test
```bash
# Test script
#!/bin/bash

# Build test plugin
cd test_plugin
cargo build --release --target aarch64-unknown-none

# Run plugin-builder
plugin-builder \
    --input target/aarch64-unknown-none/release/test_plugin \
    --output test.bin \
    --exports test_init,test_func

# Verify output
if [ ! -f test.bin ]; then
    echo "FAIL: Plugin not created"
    exit 1
fi

SIZE=$(stat -c%s test.bin)
if [ $SIZE -gt 2048 ]; then
    echo "FAIL: Plugin too large ($SIZE bytes)"
    exit 1
fi

echo "PASS: Plugin created successfully ($SIZE bytes)"
```

## Future Enhancements

1. **Automatic export discovery**: Parse `#[no_mangle]` from source
2. **Symbol demangling**: Handle Rust mangled names
3. **Compression**: Optional plugin compression
4. **Signing**: Add cryptographic signatures
5. **Multi-architecture**: Support other targets
6. **Watch mode**: Rebuild on source changes

## Summary
`plugin-builder` provides a robust, type-safe solution for converting ELF binaries to the plugin format. By using Rust for the tooling, we maintain consistency across the entire development pipeline and benefit from Rust's safety guarantees even in our build tools.