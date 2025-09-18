#ifndef PLUGIN_HEADER_H
#define PLUGIN_HEADER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// Plugin magic number "PLGF"
#define PLUGIN_MAGIC 0x504C4746

// Plugin format version
#define PLUGIN_VERSION 1

// Plugin header size (must be 32 bytes)
#define PLUGIN_HEADER_SIZE 32

// Maximum plugin size (2KB)
#define MAX_PLUGIN_SIZE 2048

// Plugin flags
#define PLUGIN_FLAG_NONE       0x0000
#define PLUGIN_FLAG_INIT_DONE  0x0001
#define PLUGIN_FLAG_ERROR      0x0002

// Plugin header structure (32 bytes, packed)
typedef struct __attribute__((packed)) {
    uint32_t magic;           // 0x00: Magic number "PLGF"
    uint16_t version;         // 0x04: Plugin format version
    uint16_t flags;           // 0x06: Plugin flags
    uint32_t size;            // 0x08: Total plugin size (header + code + data)
    uint32_t code_offset;     // 0x0C: Offset to code section
    uint32_t code_size;       // 0x10: Size of code section
    uint32_t data_offset;     // 0x14: Offset to data section
    uint32_t data_size;       // 0x18: Size of data section
    uint32_t checksum;        // 0x1C: CRC32 checksum (excluding this field)
} PluginHeader;

// Verify structure size at compile time
_Static_assert(sizeof(PluginHeader) == PLUGIN_HEADER_SIZE,
               "PluginHeader must be exactly 32 bytes");

// Export table entry
typedef struct {
    char name[32];            // Function name
    uint32_t offset;          // Offset from plugin base
    uint32_t size;            // Function size
} ExportEntry;

// Export table
#define MAX_EXPORTS 16
typedef struct {
    uint32_t count;           // Number of exports
    ExportEntry entries[MAX_EXPORTS];
} ExportTable;

// Plugin metadata (runtime information)
typedef struct {
    uint8_t slot_id;          // Slot ID (0-3)
    uint8_t state;            // Plugin state
    uint16_t reserved;        // Reserved for alignment
    void* base_addr;          // Base address in memory
    PluginHeader header;      // Copy of plugin header
    ExportTable exports;      // Export table
} PluginMetadata;

// Plugin states
enum PluginState {
    PLUGIN_STATE_EMPTY = 0,   // Slot is empty
    PLUGIN_STATE_LOADED,      // Plugin loaded but not initialized
    PLUGIN_STATE_INIT,        // Plugin initialized
    PLUGIN_STATE_ACTIVE,      // Plugin active and running
    PLUGIN_STATE_ERROR,       // Plugin in error state
};

// Function declarations
bool plugin_header_validate(const PluginHeader* header);
uint32_t plugin_header_calculate_checksum(const void* plugin, size_t size);
bool plugin_header_verify_checksum(const void* plugin, size_t size);
void plugin_header_init(PluginHeader* header, uint32_t code_size, uint32_t data_size);

#endif // PLUGIN_HEADER_H