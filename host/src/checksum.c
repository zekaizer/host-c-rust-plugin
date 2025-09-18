#include "../include/plugin_header.h"
#include <stdint.h>
#include <stddef.h>

// CRC32 polynomial (standard Ethernet polynomial)
#define CRC32_POLYNOMIAL 0xEDB88320

// Calculate CRC32 checksum for a buffer (without lookup table to save memory)
static uint32_t crc32_calculate(const uint8_t* data, size_t length) {
    uint32_t crc = 0xFFFFFFFF;

    for (size_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ CRC32_POLYNOMIAL;
            } else {
                crc = crc >> 1;
            }
        }
    }

    return ~crc;
}

// Calculate checksum for plugin header (excluding checksum field)
uint32_t plugin_header_calculate_checksum(const void* plugin, size_t size) {
    if (plugin == NULL || size < PLUGIN_HEADER_SIZE) {
        return 0;
    }

    const uint8_t* data = (const uint8_t*)plugin;
    uint32_t checksum = 0;

    // Calculate CRC32 for header (excluding checksum field at offset 0x1C)
    checksum = crc32_calculate(data, 0x1C);

    // Include code and data sections if present
    if (size > PLUGIN_HEADER_SIZE) {
        // Create temporary buffer with header checksum and remaining data
        uint32_t partial = checksum;

        // Continue CRC calculation with code and data
        checksum = 0xFFFFFFFF;

        // Process the already calculated header part
        for (int i = 0; i < 4; i++) {
            uint8_t byte = (partial >> (i * 8)) & 0xFF;
            checksum ^= byte;
            for (int j = 0; j < 8; j++) {
                if (checksum & 1) {
                    checksum = (checksum >> 1) ^ CRC32_POLYNOMIAL;
                } else {
                    checksum = checksum >> 1;
                }
            }
        }

        // Process remaining data (code + data sections)
        for (size_t i = PLUGIN_HEADER_SIZE; i < size; i++) {
            checksum ^= data[i];
            for (int j = 0; j < 8; j++) {
                if (checksum & 1) {
                    checksum = (checksum >> 1) ^ CRC32_POLYNOMIAL;
                } else {
                    checksum = checksum >> 1;
                }
            }
        }

        checksum = ~checksum;
    }

    return checksum;
}

// Verify plugin checksum
bool plugin_header_verify_checksum(const void* plugin, size_t size) {
    if (plugin == NULL || size < PLUGIN_HEADER_SIZE) {
        return false;
    }

    const PluginHeader* header = (const PluginHeader*)plugin;
    uint32_t stored_checksum = header->checksum;

    // Calculate checksum for everything except the checksum field itself
    const uint8_t* data = (const uint8_t*)plugin;

    uint32_t crc = 0xFFFFFFFF;

    // Process header up to checksum field (0x1C bytes)
    for (size_t i = 0; i < 0x1C; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ CRC32_POLYNOMIAL;
            } else {
                crc = crc >> 1;
            }
        }
    }

    // Skip checksum field (4 bytes) and continue with remaining data
    for (size_t i = PLUGIN_HEADER_SIZE; i < size; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ CRC32_POLYNOMIAL;
            } else {
                crc = crc >> 1;
            }
        }
    }

    uint32_t calculated_checksum = ~crc;

    return (calculated_checksum == stored_checksum);
}

// External function for tests (compatible with contract tests)
uint32_t calculate_crc32(const void* data, size_t len) {
    if (data == NULL || len == 0) {
        return 0;
    }
    return crc32_calculate((const uint8_t*)data, len);
}