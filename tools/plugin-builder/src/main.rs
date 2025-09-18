mod elf_parser;
mod header;

use anyhow::{Context, Result};
use clap::{Parser, Subcommand};
use std::fs;
use std::path::{Path, PathBuf};

use crate::elf_parser::{parse_elf, extract_binary};
use crate::header::PluginBuilder;

#[derive(Parser)]
#[command(name = "plugin-builder")]
#[command(about = "Build plugins for bare metal plugin system", long_about = None)]
struct Cli {
    #[command(subcommand)]
    command: Option<Commands>,

    /// Input ELF file path
    #[arg(short, long, required_unless_present = "command")]
    input: Option<PathBuf>,

    /// Output plugin binary path
    #[arg(short, long, required_unless_present = "command")]
    output: Option<PathBuf>,

    /// Exported function names (comma-separated)
    #[arg(short, long, value_delimiter = ',')]
    exports: Vec<String>,

    /// Verbose output
    #[arg(short, long)]
    verbose: bool,
}

#[derive(Subcommand)]
enum Commands {
    /// Extract raw binary from ELF
    Extract {
        /// Input ELF file
        #[arg(short, long)]
        input: PathBuf,
        /// Output binary file
        #[arg(short, long)]
        output: PathBuf,
    },
    /// Parse ELF and show information
    Info {
        /// Input ELF file
        #[arg(short, long)]
        input: PathBuf,
    },
}

fn main() -> Result<()> {
    let cli = Cli::parse();

    match cli.command {
        Some(Commands::Extract { input, output }) => {
            extract_command(&input, &output)?;
        }
        Some(Commands::Info { input }) => {
            info_command(&input)?;
        }
        None => {
            if let (Some(input), Some(output)) = (cli.input, cli.output) {
                build_plugin(&input, &output, &cli.exports, cli.verbose)?;
            } else {
                eprintln!("Error: Either provide a subcommand or both --input and --output");
                std::process::exit(1);
            }
        }
    }

    Ok(())
}

fn build_plugin(
    input: &Path,
    output: &Path,
    exports: &[String],
    verbose: bool,
) -> Result<()> {
    if verbose {
        println!("Building plugin from: {}", input.display());
        println!("Output to: {}", output.display());
        if !exports.is_empty() {
            println!("Exports: {:?}", exports);
        }
    }

    // Parse ELF file
    let elf_info = parse_elf(input)
        .with_context(|| format!("Failed to parse ELF file: {}", input.display()))?;

    if verbose {
        println!("Found {} symbols", elf_info.symbols.len());
        println!("Code section: {} bytes", elf_info.code_section.len());
        println!("Data section: {} bytes", elf_info.data_section.len());
        println!("Entry point: 0x{:x}", elf_info.entry_point);
    }

    // Create plugin
    let mut builder = PluginBuilder::new();
    builder.set_code(elf_info.code_section);
    builder.set_data(elf_info.data_section);

    // Add exports
    for symbol in &elf_info.symbols {
        if exports.is_empty() || exports.contains(&symbol.name) {
            builder.add_export(symbol.name.clone(), symbol.offset as u32);
            if verbose {
                println!(
                    "Export: {} @ 0x{:x} (size: {})",
                    symbol.name, symbol.offset, symbol.size
                );
            }
        }
    }

    // Build and write plugin
    let plugin = builder.build()
        .with_context(|| "Failed to build plugin")?;

    fs::write(output, &plugin)
        .with_context(|| format!("Failed to write plugin to {}", output.display()))?;

    if verbose {
        println!("Plugin created: {} bytes", plugin.len());
    } else {
        println!("Created plugin: {} ({} bytes)", output.display(), plugin.len());
    }

    Ok(())
}

fn extract_command(input: &Path, output: &Path) -> Result<()> {
    println!("Extracting binary from: {}", input.display());

    let binary = extract_binary(input, output)?;

    println!(
        "Extracted binary: {} ({} bytes)",
        output.display(),
        binary.len()
    );

    Ok(())
}

fn info_command(input: &Path) -> Result<()> {
    println!("ELF Information: {}", input.display());
    println!("{}", "=".repeat(50));

    let elf_info = parse_elf(input)
        .with_context(|| format!("Failed to parse ELF: {}", input.display()))?;

    println!("Entry point: 0x{:x}", elf_info.entry_point);
    println!("Code section: {} bytes", elf_info.code_section.len());
    println!("Data section: {} bytes", elf_info.data_section.len());

    if !elf_info.symbols.is_empty() {
        println!("\nExported symbols:");
        for symbol in &elf_info.symbols {
            println!(
                "  {} @ 0x{:x} (size: {} bytes)",
                symbol.name, symbol.offset, symbol.size
            );
        }
    } else {
        println!("\nNo exported symbols found");
    }

    let total_size = 32 + elf_info.code_section.len() + elf_info.data_section.len();
    println!("\nEstimated plugin size: {} bytes", total_size);

    if total_size > 2048 {
        println!("WARNING: Plugin exceeds 2KB limit!");
    }

    Ok(())
}