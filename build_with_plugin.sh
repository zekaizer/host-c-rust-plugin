#!/bin/bash

set -e

PROJECT_ROOT="$(cd "$(dirname "$0")" && pwd)"
PLUGINS_DIR="$PROJECT_ROOT/plugins"
HOST_DIR="$PROJECT_ROOT/host"
BUILD_DIR="$PROJECT_ROOT/build"
PLUGIN_BUILDER="$PROJECT_ROOT/tools/plugin-builder/target/release/plugin-builder"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo -e "${BLUE}=== Plugin Selection and Build Script ===${NC}"

# Create build directory
mkdir -p "$BUILD_DIR"

# Check if plugin-builder exists
if [ ! -f "$PLUGIN_BUILDER" ]; then
    echo -e "${YELLOW}Building plugin-builder...${NC}"
    cd "$PROJECT_ROOT/tools/plugin-builder"
    cargo build --release
    cd "$PROJECT_ROOT"
fi

# List available plugins
echo -e "${BLUE}Available plugins:${NC}"
plugins=()
i=1
for plugin_dir in "$PLUGINS_DIR"/*; do
    if [ -d "$plugin_dir" ] && [ -f "$plugin_dir/Cargo.toml" ]; then
        plugin_name=$(basename "$plugin_dir")
        echo -e "${GREEN}$i)${NC} $plugin_name"
        plugins+=("$plugin_name")
        ((i++))
    fi
done

if [ ${#plugins[@]} -eq 0 ]; then
    echo -e "${RED}No plugins found!${NC}"
    exit 1
fi

# Get user selection
echo -e "${YELLOW}Select plugin (1-${#plugins[@]}):${NC}"
read -r selection

if ! [[ "$selection" =~ ^[0-9]+$ ]] || [ "$selection" -lt 1 ] || [ "$selection" -gt ${#plugins[@]} ]; then
    echo -e "${RED}Invalid selection!${NC}"
    exit 1
fi

selected_plugin="${plugins[$((selection-1))]}"
plugin_path="$PLUGINS_DIR/$selected_plugin"

echo -e "${GREEN}Selected plugin: $selected_plugin${NC}"

# Build the selected plugin
echo -e "${BLUE}Building plugin...${NC}"
cd "$plugin_path"

# Determine binary name from Cargo.toml
binary_name=$(grep -A 10 "\[\[bin\]\]" Cargo.toml 2>/dev/null | grep "name" | head -1 | cut -d'"' -f2)
if [ -z "$binary_name" ]; then
    binary_name="$selected_plugin"
fi

echo -e "${YELLOW}Building $binary_name...${NC}"
cargo build --bin "$binary_name" --release --target aarch64-unknown-none

# Check if build succeeded
binary_path="target/aarch64-unknown-none/release/$binary_name"
if [ ! -f "$binary_path" ]; then
    echo -e "${RED}Build failed: $binary_path not found${NC}"
    exit 1
fi

# Generate plugin with plugin-builder
echo -e "${BLUE}Generating plugin with plugin-builder...${NC}"
plugin_output="$BUILD_DIR/${selected_plugin}_plugin.bin"

"$PLUGIN_BUILDER" \
    --input "$binary_path" \
    --output "$plugin_output" \
    --exports plugin_init,plugin_execute,plugin_shutdown

if [ ! -f "$plugin_output" ]; then
    echo -e "${RED}Plugin generation failed!${NC}"
    exit 1
fi

plugin_size=$(stat -c%s "$plugin_output")
echo -e "${GREEN}Plugin generated: $plugin_output (${plugin_size} bytes)${NC}"

# Convert to C header
echo -e "${BLUE}Converting to C header...${NC}"
header_output="$BUILD_DIR/plugin_data.h"

# Use basename for xxd to avoid path issues
cd "$BUILD_DIR"
xxd -i "$(basename "$plugin_output")" > "$(basename "$header_output")"
cd "$PROJECT_ROOT"

# Update variable names in header (handle any generated variable name)
sed -i "s/unsigned char .*\[\]/static const unsigned char minimal_poc_plugin_data[]/" "$header_output"
sed -i "s/unsigned int .* =/static const unsigned int minimal_poc_plugin_data_len =/" "$header_output"

# Copy to host directory
cp "$header_output" "$HOST_DIR/src/plugin_data.h"

echo -e "${GREEN}C header generated: $header_output${NC}"
echo -e "${GREEN}C header copied to: $HOST_DIR/src/plugin_data.h${NC}"

# Build host
echo -e "${BLUE}Building host...${NC}"
cd "$HOST_DIR"
make clean
make release

if [ $? -eq 0 ]; then
    host_size=$(stat -c%s host.elf)
    echo -e "${GREEN}=== Build Complete ===${NC}"
    echo -e "${GREEN}Plugin: $selected_plugin (${plugin_size} bytes)${NC}"
    echo -e "${GREEN}Host: ${host_size} bytes${NC}"
    echo -e "${GREEN}Ready to run: qemu-system-aarch64 -M virt -cpu cortex-a57 -nographic -kernel host.elf -semihosting${NC}"
else
    echo -e "${RED}Host build failed!${NC}"
    exit 1
fi

# Ask if user wants to run the system
echo -e "${YELLOW}Run the system now? (y/n):${NC}"
read -r run_choice

if [[ "$run_choice" =~ ^[Yy]$ ]]; then
    echo -e "${BLUE}Running system (timeout 10s)...${NC}"
    cd "$HOST_DIR"
    timeout 10 qemu-system-aarch64 -M virt -cpu cortex-a57 -nographic -kernel host.elf -semihosting
    echo -e "${YELLOW}System terminated${NC}"
    cd "$PROJECT_ROOT"
fi

echo -e "${GREEN}Done!${NC}"