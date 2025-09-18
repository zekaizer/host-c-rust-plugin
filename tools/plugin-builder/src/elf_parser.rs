use anyhow::{Context, Result};
use goblin::elf::Elf;
use std::fs;
use std::path::Path;

pub struct ElfInfo {
    pub symbols: Vec<ExportedSymbol>,
    pub code_section: Vec<u8>,
    pub data_section: Vec<u8>,
    pub entry_point: u64,
}

#[derive(Debug, Clone)]
pub struct ExportedSymbol {
    pub name: String,
    pub offset: u64,
    pub size: u64,
}

pub fn parse_elf(path: &Path) -> Result<ElfInfo> {
    let buffer = fs::read(path)
        .with_context(|| format!("Failed to read ELF file: {}", path.display()))?;

    let elf = Elf::parse(&buffer)
        .with_context(|| "Failed to parse ELF file")?;

    let mut symbols = Vec::new();
    let mut code_section = Vec::new();
    let mut data_section = Vec::new();

    // Extract .text section
    if let Some(section) = elf.section_headers
        .iter()
        .find(|sh| {
            elf.shdr_strtab
                .get_at(sh.sh_name)
                .map_or(false, |name| name == ".text")
        }) {
        let start = section.sh_offset as usize;
        let end = start + section.sh_size as usize;
        code_section = buffer[start..end].to_vec();
    }

    // Extract .data section
    if let Some(section) = elf.section_headers
        .iter()
        .find(|sh| {
            elf.shdr_strtab
                .get_at(sh.sh_name)
                .map_or(false, |name| name == ".data")
        }) {
        let start = section.sh_offset as usize;
        let end = start + section.sh_size as usize;
        data_section = buffer[start..end].to_vec();
    }

    // Extract exported symbols
    for sym in &elf.syms {
        if sym.st_bind() == goblin::elf::sym::STB_GLOBAL
            && sym.st_type() == goblin::elf::sym::STT_FUNC {
            if let Some(name) = elf.strtab.get_at(sym.st_name) {
                symbols.push(ExportedSymbol {
                    name: name.to_string(),
                    offset: sym.st_value,
                    size: sym.st_size,
                });
            }
        }
    }

    Ok(ElfInfo {
        symbols,
        code_section,
        data_section,
        entry_point: elf.header.e_entry,
    })
}

pub fn extract_binary(elf_path: &Path, output_path: &Path) -> Result<Vec<u8>> {
    let buffer = fs::read(elf_path)
        .with_context(|| format!("Failed to read ELF file: {}", elf_path.display()))?;

    let elf = Elf::parse(&buffer)
        .with_context(|| "Failed to parse ELF file")?;

    let mut binary = Vec::new();

    // Find loadable segments (PT_LOAD)
    for phdr in &elf.program_headers {
        if phdr.p_type == goblin::elf::program_header::PT_LOAD {
            let start = phdr.p_offset as usize;
            let size = phdr.p_filesz as usize;
            if start + size <= buffer.len() {
                binary.extend_from_slice(&buffer[start..start + size]);
            }
        }
    }

    fs::write(output_path, &binary)
        .with_context(|| format!("Failed to write binary to {}", output_path.display()))?;

    Ok(binary)
}