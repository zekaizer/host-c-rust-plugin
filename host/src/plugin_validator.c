#include "../include/plugin_header.h"
#include <stddef.h>

// Validate plugin header structure
bool plugin_header_validate(const PluginHeader* header) {
    if (header == NULL) {
        return false;
    }

    // Check magic number
    if (header->magic != PLUGIN_MAGIC) {
        return false;
    }

    // Check version compatibility
    if (header->version != PLUGIN_VERSION) {
        return false;
    }

    // Check size constraints
    if (header->size > MAX_PLUGIN_SIZE) {
        return false;
    }

    // Check that total size matches components
    uint32_t calculated_size = PLUGIN_HEADER_SIZE + header->code_size + header->data_size;
    if (header->size != calculated_size) {
        return false;
    }

    // Check offsets
    if (header->code_offset != PLUGIN_HEADER_SIZE) {
        return false;
    }

    uint32_t expected_data_offset = header->code_offset + header->code_size;
    if (header->data_offset != expected_data_offset) {
        return false;
    }

    // Check for overflow
    if (header->code_offset + header->code_size > header->size) {
        return false;
    }

    if (header->data_offset + header->data_size > header->size) {
        return false;
    }

    return true;
}

// Initialize plugin header with default values
void plugin_header_init(PluginHeader* header, uint32_t code_size, uint32_t data_size) {
    if (header == NULL) {
        return;
    }

    header->magic = PLUGIN_MAGIC;
    header->version = PLUGIN_VERSION;
    header->flags = PLUGIN_FLAG_NONE;
    header->code_offset = PLUGIN_HEADER_SIZE;
    header->code_size = code_size;
    header->data_offset = PLUGIN_HEADER_SIZE + code_size;
    header->data_size = data_size;
    header->size = PLUGIN_HEADER_SIZE + code_size + data_size;
    header->checksum = 0;  // Will be calculated separately
}

// External functions for contract tests
bool validate_plugin_header(const PluginHeader* header) {
    return plugin_header_validate(header);
}

// Verify plugin checksum (implemented in checksum.c)
bool verify_plugin_checksum(const void* plugin, size_t size) {
    return plugin_header_verify_checksum(plugin, size);
}