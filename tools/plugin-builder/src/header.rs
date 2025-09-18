use anyhow::Result;
use crc32fast::Hasher;

const PLUGIN_MAGIC: u32 = 0x504C4746; // "PLGF"
const PLUGIN_VERSION: u16 = 1;
const HEADER_SIZE: usize = 32;

#[repr(C, packed)]
#[derive(Debug, Clone, Copy)]
pub struct PluginHeader {
    pub magic: u32,           // 0x00: Magic number "PLGF"
    pub version: u16,         // 0x04: Plugin format version
    pub flags: u16,           // 0x06: Plugin flags
    pub size: u32,            // 0x08: Total plugin size (header + code + data)
    pub code_offset: u32,     // 0x0C: Offset to code section
    pub code_size: u32,       // 0x10: Size of code section
    pub data_offset: u32,     // 0x14: Offset to data section
    pub data_size: u32,       // 0x18: Size of data section
    pub checksum: u32,        // 0x1C: CRC32 of plugin (excluding checksum field)
}

impl PluginHeader {
    pub fn new(code_size: u32, data_size: u32) -> Self {
        let code_offset = HEADER_SIZE as u32;
        let data_offset = code_offset + code_size;
        let total_size = data_offset + data_size;

        PluginHeader {
            magic: PLUGIN_MAGIC,
            version: PLUGIN_VERSION,
            flags: 0,
            size: total_size,
            code_offset,
            code_size,
            data_offset,
            data_size,
            checksum: 0, // Will be calculated later
        }
    }

    pub fn to_bytes(&self) -> [u8; HEADER_SIZE] {
        let mut bytes = [0u8; HEADER_SIZE];

        bytes[0..4].copy_from_slice(&self.magic.to_le_bytes());
        bytes[4..6].copy_from_slice(&self.version.to_le_bytes());
        bytes[6..8].copy_from_slice(&self.flags.to_le_bytes());
        bytes[8..12].copy_from_slice(&self.size.to_le_bytes());
        bytes[12..16].copy_from_slice(&self.code_offset.to_le_bytes());
        bytes[16..20].copy_from_slice(&self.code_size.to_le_bytes());
        bytes[20..24].copy_from_slice(&self.data_offset.to_le_bytes());
        bytes[24..28].copy_from_slice(&self.data_size.to_le_bytes());
        bytes[28..32].copy_from_slice(&self.checksum.to_le_bytes());

        bytes
    }

    pub fn calculate_checksum(&mut self, code: &[u8], data: &[u8]) {
        let mut hasher = Hasher::new();

        // Hash header (excluding checksum field)
        let header_bytes = self.to_bytes();
        hasher.update(&header_bytes[0..28]);

        // Hash code and data sections
        hasher.update(code);
        hasher.update(data);

        self.checksum = hasher.finalize();
    }
}

pub struct PluginBuilder {
    header: PluginHeader,
    code: Vec<u8>,
    data: Vec<u8>,
    export_table: Vec<ExportEntry>,
}

#[derive(Debug, Clone)]
pub struct ExportEntry {
    pub name: String,
    pub offset: u32,
}

impl PluginBuilder {
    pub fn new() -> Self {
        PluginBuilder {
            header: PluginHeader::new(0, 0),
            code: Vec::new(),
            data: Vec::new(),
            export_table: Vec::new(),
        }
    }

    pub fn set_code(&mut self, code: Vec<u8>) {
        self.header.code_size = code.len() as u32;
        self.code = code;
    }

    pub fn set_data(&mut self, data: Vec<u8>) {
        self.header.data_size = data.len() as u32;
        self.data = data;
    }

    pub fn add_export(&mut self, name: String, offset: u32) {
        self.export_table.push(ExportEntry { name, offset });
    }

    pub fn build(mut self) -> Result<Vec<u8>> {
        // Update header with final sizes
        self.header = PluginHeader::new(
            self.code.len() as u32,
            self.data.len() as u32,
        );

        // Calculate checksum
        self.header.calculate_checksum(&self.code, &self.data);

        // Build final binary
        let mut plugin = Vec::new();
        plugin.extend_from_slice(&self.header.to_bytes());
        plugin.extend_from_slice(&self.code);
        plugin.extend_from_slice(&self.data);

        // Verify size constraints
        if plugin.len() > 2048 {
            anyhow::bail!(
                "Plugin size {} exceeds 2KB limit",
                plugin.len()
            );
        }

        Ok(plugin)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_header_size() {
        assert_eq!(std::mem::size_of::<PluginHeader>(), HEADER_SIZE);
    }

    #[test]
    fn test_header_serialization() {
        let header = PluginHeader::new(100, 50);
        let bytes = header.to_bytes();

        assert_eq!(&bytes[0..4], &PLUGIN_MAGIC.to_le_bytes());
        assert_eq!(&bytes[4..6], &PLUGIN_VERSION.to_le_bytes());
    }

    #[test]
    fn test_plugin_builder() {
        let mut builder = PluginBuilder::new();
        builder.set_code(vec![0x90; 100]); // NOP instructions
        builder.set_data(vec![0x00; 50]);

        let plugin = builder.build().unwrap();
        assert_eq!(plugin.len(), HEADER_SIZE + 100 + 50);
    }
}