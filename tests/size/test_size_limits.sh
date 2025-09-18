#!/bin/bash
# Size constraint verification for bare metal plugin system
# Total system must be < 16KB (host + all plugins)

set -e

PROJECT_ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
TEMP_DIR="/tmp/plugin_size_test_$$"
EXIT_CODE=0

# Size limits from data model
MAX_TOTAL_SIZE=16384    # 16KB total system size
MAX_HOST_SIZE=8192      # 8KB host code + data
MAX_PLUGIN_SIZE=2048    # 2KB per plugin slot
MAX_PLUGIN_SLOTS=4      # 4 plugin slots

echo "=== Plugin System Size Verification ==="
echo "Project root: $PROJECT_ROOT"
echo "Max total size: $MAX_TOTAL_SIZE bytes (16KB)"
echo "Max host size: $MAX_HOST_SIZE bytes (8KB)"
echo "Max plugin size: $MAX_PLUGIN_SIZE bytes (2KB)"
echo

# Function to check if binary exists and get size
check_binary_size() {
    local binary_path="$1"
    local max_size="$2"
    local name="$3"

    if [[ ! -f "$binary_path" ]]; then
        echo "SKIP: $name - Binary not found: $binary_path"
        return 0
    fi

    local size=$(stat -c%s "$binary_path")
    echo "CHECK: $name - $size bytes (max: $max_size bytes)"

    if [[ $size -gt $max_size ]]; then
        echo "FAIL: $name exceeds size limit!"
        echo "  Actual: $size bytes"
        echo "  Limit:  $max_size bytes"
        echo "  Over by: $((size - max_size)) bytes"
        return 1
    else
        echo "PASS: $name within size limit"
        return 0
    fi
}

# Function to calculate total system size
calculate_total_size() {
    local total_size=0
    local host_path="$PROJECT_ROOT/host/system.bin"

    echo
    echo "=== Total System Size Calculation ==="

    # Check host binary
    if [[ -f "$host_path" ]]; then
        local host_size=$(stat -c%s "$host_path")
        echo "Host binary: $host_size bytes"
        total_size=$((total_size + host_size))
    else
        echo "Host binary not found: $host_path"
    fi

    # Check all plugin binaries
    local plugin_count=0
    for plugin_bin in "$PROJECT_ROOT"/plugins/*/target/aarch64-unknown-none/release/*.bin; do
        if [[ -f "$plugin_bin" ]]; then
            local plugin_size=$(stat -c%s "$plugin_bin")
            local plugin_name=$(basename "$plugin_bin")
            echo "Plugin $plugin_name: $plugin_size bytes"
            total_size=$((total_size + plugin_size))
            plugin_count=$((plugin_count + 1))
        fi
    done

    # Check processed plugin binaries
    for plugin_bin in "$PROJECT_ROOT"/*.bin; do
        if [[ -f "$plugin_bin" && $(basename "$plugin_bin") != "system.bin" ]]; then
            local plugin_size=$(stat -c%s "$plugin_bin")
            local plugin_name=$(basename "$plugin_bin")
            echo "Processed plugin $plugin_name: $plugin_size bytes"
            total_size=$((total_size + plugin_size))
        fi
    done

    echo "Plugin count: $plugin_count"
    echo "Total system size: $total_size bytes"
    echo "Size limit: $MAX_TOTAL_SIZE bytes"

    if [[ $total_size -gt $MAX_TOTAL_SIZE ]]; then
        echo "FAIL: Total system size exceeds 16KB limit!"
        echo "  Over by: $((total_size - MAX_TOTAL_SIZE)) bytes"
        return 1
    elif [[ $total_size -eq 0 ]]; then
        echo "SKIP: No binaries found to measure"
        return 0
    else
        echo "PASS: Total system size within 16KB limit"
        echo "  Remaining: $((MAX_TOTAL_SIZE - total_size)) bytes"
        return 0
    fi
}

# Function to verify plugin slot constraints
check_plugin_slots() {
    echo
    echo "=== Plugin Slot Validation ==="

    local plugin_count=0
    local slot_violations=0

    # Count all plugin binaries
    for plugin_bin in "$PROJECT_ROOT"/plugins/*/target/aarch64-unknown-none/release/*.bin; do
        if [[ -f "$plugin_bin" ]]; then
            plugin_count=$((plugin_count + 1))
        fi
    done

    for plugin_bin in "$PROJECT_ROOT"/*.bin; do
        if [[ -f "$plugin_bin" && $(basename "$plugin_bin") != "system.bin" ]]; then
            plugin_count=$((plugin_count + 1))
        fi
    done

    echo "Found $plugin_count plugin binaries"
    echo "Available slots: $MAX_PLUGIN_SLOTS"

    if [[ $plugin_count -gt $MAX_PLUGIN_SLOTS ]]; then
        echo "FAIL: Too many plugins for available slots!"
        echo "  Plugins: $plugin_count"
        echo "  Slots: $MAX_PLUGIN_SLOTS"
        return 1
    else
        echo "PASS: Plugin count within slot limit"
        return 0
    fi
}

# Function to check build artifacts
check_build_artifacts() {
    echo
    echo "=== Build Artifact Analysis ==="

    # Check host Makefile exists
    if [[ -f "$PROJECT_ROOT/host/Makefile" ]]; then
        echo "FOUND: Host Makefile"
    else
        echo "MISSING: Host Makefile"
    fi

    # Check plugin Cargo.toml files
    for cargo_toml in "$PROJECT_ROOT"/plugins/*/Cargo.toml; do
        if [[ -f "$cargo_toml" ]]; then
            local plugin_name=$(basename "$(dirname "$cargo_toml")")
            echo "FOUND: Plugin $plugin_name Cargo.toml"
        fi
    done

    # Check build tool
    if [[ -f "$PROJECT_ROOT/tools/plugin-builder/target/release/plugin-builder" ]]; then
        echo "FOUND: Plugin builder tool"
    else
        echo "MISSING: Plugin builder tool (run: cargo build --release --manifest-path tools/plugin-builder/Cargo.toml)"
    fi
}

# Function to generate size report
generate_size_report() {
    local report_file="$PROJECT_ROOT/size-report.txt"

    echo
    echo "=== Generating Size Report ==="
    echo "Report file: $report_file"

    cat > "$report_file" << EOF
# Plugin System Size Report
Generated: $(date)

## Size Constraints
- Maximum total system size: $MAX_TOTAL_SIZE bytes (16KB)
- Maximum host size: $MAX_HOST_SIZE bytes (8KB)
- Maximum plugin size: $MAX_PLUGIN_SIZE bytes (2KB)
- Maximum plugin slots: $MAX_PLUGIN_SLOTS

## Binary Sizes
EOF

    # Host binary
    local host_path="$PROJECT_ROOT/host/system.bin"
    if [[ -f "$host_path" ]]; then
        local size=$(stat -c%s "$host_path")
        echo "Host: $size bytes" >> "$report_file"
    fi

    # Plugin binaries
    for plugin_bin in "$PROJECT_ROOT"/plugins/*/target/aarch64-unknown-none/release/*.bin; do
        if [[ -f "$plugin_bin" ]]; then
            local size=$(stat -c%s "$plugin_bin")
            local name=$(basename "$plugin_bin")
            echo "Plugin $name: $size bytes" >> "$report_file"
        fi
    done

    # Processed plugins
    for plugin_bin in "$PROJECT_ROOT"/*.bin; do
        if [[ -f "$plugin_bin" && $(basename "$plugin_bin") != "system.bin" ]]; then
            local size=$(stat -c%s "$plugin_bin")
            local name=$(basename "$plugin_bin")
            echo "Processed $name: $size bytes" >> "$report_file"
        fi
    done

    echo "Report generated successfully"
}

# Main test execution
main() {
    echo "Starting size limit verification..."
    echo

    # Check build artifacts
    check_build_artifacts

    # Individual binary size checks
    echo
    echo "=== Individual Binary Size Checks ==="

    # Check host binary size
    if ! check_binary_size "$PROJECT_ROOT/host/system.bin" $MAX_HOST_SIZE "Host system"; then
        EXIT_CODE=1
    fi

    # Check plugin binary sizes
    for plugin_bin in "$PROJECT_ROOT"/plugins/*/target/aarch64-unknown-none/release/*.bin; do
        if [[ -f "$plugin_bin" ]]; then
            local plugin_name=$(basename "$plugin_bin")
            if ! check_binary_size "$plugin_bin" $MAX_PLUGIN_SIZE "Plugin $plugin_name"; then
                EXIT_CODE=1
            fi
        fi
    done

    # Check processed plugin sizes
    for plugin_bin in "$PROJECT_ROOT"/*.bin; do
        if [[ -f "$plugin_bin" && $(basename "$plugin_bin") != "system.bin" ]]; then
            local plugin_name=$(basename "$plugin_bin")
            if ! check_binary_size "$plugin_bin" $MAX_PLUGIN_SIZE "Processed $plugin_name"; then
                EXIT_CODE=1
            fi
        fi
    done

    # Check total system size
    if ! calculate_total_size; then
        EXIT_CODE=1
    fi

    # Check plugin slot constraints
    if ! check_plugin_slots; then
        EXIT_CODE=1
    fi

    # Generate report
    generate_size_report

    echo
    if [[ $EXIT_CODE -eq 0 ]]; then
        echo "=== SIZE VERIFICATION PASSED ==="
        echo "All size constraints satisfied"
    else
        echo "=== SIZE VERIFICATION FAILED ==="
        echo "One or more size constraints violated"
        echo
        echo "Optimization suggestions:"
        echo "1. Enable LTO in host Makefile: -flto -Os"
        echo "2. Use Rust optimization in Cargo.toml: opt-level = 'z'"
        echo "3. Strip debug symbols: strip --strip-all"
        echo "4. Remove unused code sections"
        echo "5. Use smaller data types where possible"
    fi

    return $EXIT_CODE
}

# Run main function
main "$@"