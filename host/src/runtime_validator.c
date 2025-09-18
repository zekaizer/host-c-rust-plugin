#include "../include/plugin_header.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// External functions
extern bool plugin_header_validate(const PluginHeader* header);
extern bool plugin_header_verify_checksum(const void* plugin, size_t size);
extern bool memory_manager_verify_address(void* addr, uint32_t size);

// Runtime validation flags
typedef enum {
    VALIDATION_HEADER    = 0x01,
    VALIDATION_CHECKSUM  = 0x02,
    VALIDATION_SIZE      = 0x04,
    VALIDATION_MEMORY    = 0x08,
    VALIDATION_EXPORTS   = 0x10,
    VALIDATION_ALL       = 0xFF
} ValidationFlags;

// Validation result
typedef struct {
    bool passed;
    uint32_t flags_passed;
    uint32_t flags_failed;
    char error_msg[64];
} ValidationResult;

// Validate plugin at runtime
ValidationResult runtime_validate_plugin(const void* plugin_data, size_t size, uint32_t flags) {
    ValidationResult result = {
        .passed = true,
        .flags_passed = 0,
        .flags_failed = 0
    };

    // Clear error message
    for (int i = 0; i < 64; i++) {
        result.error_msg[i] = 0;
    }

    if (plugin_data == NULL || size == 0) {
        result.passed = false;
        const char* msg = "Invalid plugin data";
        for (int i = 0; msg[i] && i < 63; i++) {
            result.error_msg[i] = msg[i];
        }
        return result;
    }

    const PluginHeader* header = (const PluginHeader*)plugin_data;

    // Validate header structure
    if (flags & VALIDATION_HEADER) {
        if (plugin_header_validate(header)) {
            result.flags_passed |= VALIDATION_HEADER;
        } else {
            result.flags_failed |= VALIDATION_HEADER;
            result.passed = false;
            const char* msg = "Header validation failed";
            for (int i = 0; msg[i] && i < 63; i++) {
                result.error_msg[i] = msg[i];
            }
        }
    }

    // Validate checksum
    if (flags & VALIDATION_CHECKSUM) {
        if (plugin_header_verify_checksum(plugin_data, size)) {
            result.flags_passed |= VALIDATION_CHECKSUM;
        } else {
            result.flags_failed |= VALIDATION_CHECKSUM;
            result.passed = false;
            const char* msg = "Checksum verification failed";
            for (int i = 0; msg[i] && i < 63; i++) {
                result.error_msg[i] = msg[i];
            }
        }
    }

    // Validate size constraints
    if (flags & VALIDATION_SIZE) {
        if (size <= 1024 && header->size == size) {
            result.flags_passed |= VALIDATION_SIZE;
        } else {
            result.flags_failed |= VALIDATION_SIZE;
            result.passed = false;
            const char* msg = "Size constraint violation";
            for (int i = 0; msg[i] && i < 63; i++) {
                result.error_msg[i] = msg[i];
            }
        }
    }

    // Validate memory boundaries
    if (flags & VALIDATION_MEMORY) {
        if (memory_manager_verify_address((void*)plugin_data, size)) {
            result.flags_passed |= VALIDATION_MEMORY;
        } else {
            result.flags_failed |= VALIDATION_MEMORY;
            result.passed = false;
            const char* msg = "Memory boundary violation";
            for (int i = 0; msg[i] && i < 63; i++) {
                result.error_msg[i] = msg[i];
            }
        }
    }

    // Validate exports (basic check)
    if (flags & VALIDATION_EXPORTS) {
        // Check if required functions are present
        // This is a simplified check - in real system would scan export table
        bool has_init = false;
        bool has_execute = false;

        // Simple pattern matching for function signatures
        // In real implementation, would parse export table properly
        const uint8_t* data = (const uint8_t*)plugin_data;
        for (size_t i = 0; i < size - 16; i++) {
            // Look for plugin_init pattern
            if (data[i] == 'p' && data[i+1] == 'l' &&
                data[i+2] == 'u' && data[i+3] == 'g' &&
                data[i+4] == 'i' && data[i+5] == 'n' &&
                data[i+6] == '_' && data[i+7] == 'i' &&
                data[i+8] == 'n' && data[i+9] == 'i' &&
                data[i+10] == 't') {
                has_init = true;
            }

            // Look for plugin_execute pattern
            if (data[i] == 'p' && data[i+1] == 'l' &&
                data[i+2] == 'u' && data[i+3] == 'g' &&
                data[i+4] == 'i' && data[i+5] == 'n' &&
                data[i+6] == '_' && data[i+7] == 'e' &&
                data[i+8] == 'x' && data[i+9] == 'e' &&
                data[i+10] == 'c' && data[i+11] == 'u' &&
                data[i+12] == 't' && data[i+13] == 'e') {
                has_execute = true;
            }
        }

        if (has_init || has_execute) {
            result.flags_passed |= VALIDATION_EXPORTS;
        } else {
            result.flags_failed |= VALIDATION_EXPORTS;
            // Not critical, so don't fail completely
        }
    }

    return result;
}

// Validate plugin slot
bool runtime_validate_slot(uint8_t slot_id) {
    if (slot_id >= 2) {
        return false;
    }

    // Additional slot-specific validation can be added here
    return true;
}

// Validate plugin execution environment
bool runtime_validate_environment(void) {
    // Check system state
    // In bare metal, this might check:
    // - Stack space
    // - Exception level
    // - Memory protection settings
    // For now, return true
    return true;
}

// Periodic validation during runtime
bool runtime_periodic_check(uint8_t slot_id) {
    // This can be called periodically to ensure plugin integrity
    // For now, just validate slot ID
    return runtime_validate_slot(slot_id);
}

// Get validation error string
const char* runtime_get_validation_error(ValidationResult* result) {
    if (result == NULL) {
        return "Invalid result";
    }

    if (result->passed) {
        return "Validation passed";
    }

    return result->error_msg;
}