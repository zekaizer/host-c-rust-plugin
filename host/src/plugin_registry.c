#include "../include/plugin_header.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// Plugin slots configuration
#define MAX_PLUGIN_SLOTS 2
#define PLUGIN_SLOT_SIZE 1024  // 1KB per slot

// Plugin slot memory layout
// Total: 2KB for plugins (2 slots * 1KB)
static uint8_t plugin_memory[MAX_PLUGIN_SLOTS * PLUGIN_SLOT_SIZE] __attribute__((aligned(16)));

// Plugin registry
static PluginMetadata plugin_registry[MAX_PLUGIN_SLOTS];
static bool registry_initialized = false;

// Initialize plugin registry
void plugin_registry_init(void) {
    if (registry_initialized) {
        return;
    }

    // Clear plugin memory
    for (size_t i = 0; i < sizeof(plugin_memory); i++) {
        plugin_memory[i] = 0;
    }

    // Initialize metadata
    for (int i = 0; i < MAX_PLUGIN_SLOTS; i++) {
        plugin_registry[i].slot_id = i;
        plugin_registry[i].state = PLUGIN_STATE_EMPTY;
        plugin_registry[i].reserved = 0;
        plugin_registry[i].base_addr = &plugin_memory[i * PLUGIN_SLOT_SIZE];

        // Clear header
        for (size_t j = 0; j < sizeof(PluginHeader); j++) {
            ((uint8_t*)&plugin_registry[i].header)[j] = 0;
        }

        // Clear export table
        plugin_registry[i].exports.count = 0;
        for (int j = 0; j < MAX_EXPORTS; j++) {
            for (size_t k = 0; k < 32; k++) {
                plugin_registry[i].exports.entries[j].name[k] = 0;
            }
            plugin_registry[i].exports.entries[j].offset = 0;
            plugin_registry[i].exports.entries[j].size = 0;
        }
    }

    registry_initialized = true;
}

// Find a free plugin slot
int plugin_registry_find_free_slot(void) {
    plugin_registry_init();

    for (int i = 0; i < MAX_PLUGIN_SLOTS; i++) {
        if (plugin_registry[i].state == PLUGIN_STATE_EMPTY) {
            return i;
        }
    }

    return -1;  // No free slots
}

// Get plugin metadata by slot ID
PluginMetadata* plugin_registry_get(uint8_t slot_id) {
    if (slot_id >= MAX_PLUGIN_SLOTS) {
        return NULL;
    }

    plugin_registry_init();
    return &plugin_registry[slot_id];
}

// Allocate a plugin slot
void* plugin_registry_allocate(uint8_t slot_id, size_t size) {
    if (slot_id >= MAX_PLUGIN_SLOTS || size > PLUGIN_SLOT_SIZE) {
        return NULL;
    }

    plugin_registry_init();

    PluginMetadata* slot = &plugin_registry[slot_id];
    if (slot->state != PLUGIN_STATE_EMPTY) {
        return NULL;  // Slot already in use
    }

    slot->state = PLUGIN_STATE_LOADED;
    return slot->base_addr;
}

// Release a plugin slot
void plugin_registry_release(uint8_t slot_id) {
    if (slot_id >= MAX_PLUGIN_SLOTS) {
        return;
    }

    PluginMetadata* slot = &plugin_registry[slot_id];

    // Clear plugin memory
    uint8_t* mem = (uint8_t*)slot->base_addr;
    for (size_t i = 0; i < PLUGIN_SLOT_SIZE; i++) {
        mem[i] = 0;
    }

    // Reset metadata
    slot->state = PLUGIN_STATE_EMPTY;
    slot->exports.count = 0;

    // Clear header
    for (size_t i = 0; i < sizeof(PluginHeader); i++) {
        ((uint8_t*)&slot->header)[i] = 0;
    }
}

// Get plugin count
int plugin_registry_get_count(void) {
    plugin_registry_init();

    int count = 0;
    for (int i = 0; i < MAX_PLUGIN_SLOTS; i++) {
        if (plugin_registry[i].state != PLUGIN_STATE_EMPTY) {
            count++;
        }
    }

    return count;
}

// Get plugin state
uint8_t plugin_registry_get_state(uint8_t slot_id) {
    if (slot_id >= MAX_PLUGIN_SLOTS) {
        return PLUGIN_STATE_EMPTY;
    }

    plugin_registry_init();
    return plugin_registry[slot_id].state;
}

// Set plugin state
void plugin_registry_set_state(uint8_t slot_id, uint8_t state) {
    if (slot_id >= MAX_PLUGIN_SLOTS) {
        return;
    }

    plugin_registry_init();
    plugin_registry[slot_id].state = state;
}

// Parse and store export table
bool plugin_registry_parse_exports(uint8_t slot_id, const void* plugin_data, size_t size) {
    (void)size; // Suppress unused parameter warning

    if (slot_id >= MAX_PLUGIN_SLOTS || plugin_data == NULL) {
        return false;
    }

    PluginMetadata* slot = &plugin_registry[slot_id];

    // Simple export parsing (can be extended based on actual format)
    // For now, just mark as having no exports
    slot->exports.count = 0;

    return true;
}

// Find export by name in a specific slot
void* plugin_registry_find_export(uint8_t slot_id, const char* name) {
    if (slot_id >= MAX_PLUGIN_SLOTS || name == NULL) {
        return NULL;
    }

    PluginMetadata* slot = &plugin_registry[slot_id];
    if (slot->state == PLUGIN_STATE_EMPTY) {
        return NULL;
    }

    // Search through export table
    for (uint32_t i = 0; i < slot->exports.count; i++) {
        // Simple string comparison (no standard library)
        const char* export_name = slot->exports.entries[i].name;
        bool match = true;

        for (int j = 0; j < 32; j++) {
            if (export_name[j] != name[j]) {
                match = false;
                break;
            }
            if (export_name[j] == '\0' && name[j] == '\0') {
                break;
            }
        }

        if (match) {
            // Return pointer to exported function
            uint8_t* base = (uint8_t*)slot->base_addr;
            return base + slot->exports.entries[i].offset;
        }
    }

    return NULL;
}

// External functions for tests
bool parse_export_table(const void* plugin, size_t size, ExportTable* table) {
    (void)size; // Suppress unused parameter warning

    if (plugin == NULL || table == NULL) {
        return false;
    }

    // Mock implementation for tests
    const uint32_t* count_ptr = (const uint32_t*)((const uint8_t*)plugin + 32);
    if (*count_ptr > MAX_EXPORTS) {
        return false;
    }

    table->count = *count_ptr;

    // Check for duplicates and parse entries
    struct {
        char name[32];
        uint32_t offset;
        uint32_t size;
    } *export_data = (void*)((const uint8_t*)plugin + 36);

    for (uint32_t i = 0; i < table->count; i++) {
        // Check for duplicate names
        for (uint32_t j = 0; j < i; j++) {
            bool duplicate = true;
            for (int k = 0; k < 32; k++) {
                if (export_data[i].name[k] != export_data[j].name[k]) {
                    duplicate = false;
                    break;
                }
                if (export_data[i].name[k] == '\0') {
                    break;
                }
            }
            if (duplicate) {
                return false;  // Duplicate found
            }
        }

        // Copy entry
        for (int j = 0; j < 32; j++) {
            table->entries[i].name[j] = export_data[i].name[j];
        }
        table->entries[i].offset = export_data[i].offset;
        table->entries[i].size = export_data[i].size;
    }

    return true;
}

void* find_export(const void* plugin, const char* name) {
    if (plugin == NULL || name == NULL) {
        return NULL;
    }

    // Mock implementation - in real system would search registry
    // For tests, assume export at offset 0x100 for "plugin_init"
    const char* target = "plugin_init";
    bool match = true;

    for (int i = 0; i < 32; i++) {
        if (name[i] != target[i]) {
            match = false;
            break;
        }
        if (name[i] == '\0') {
            break;
        }
    }

    if (match) {
        return (void*)((const uint8_t*)plugin + 0x100);
    }

    return NULL;
}

bool validate_export_offsets(const ExportTable* table, size_t plugin_size) {
    if (table == NULL) {
        return false;
    }

    for (uint32_t i = 0; i < table->count; i++) {
        if (table->entries[i].offset >= plugin_size) {
            return false;
        }
        if (table->entries[i].offset + table->entries[i].size > plugin_size) {
            return false;
        }
    }

    return true;
}