/**
 * Plugin Loader for Bare Metal Plugin System
 * Handles plugin loading, validation, and lifecycle management
 */

#include "../include/plugin_header.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// External function declarations from other modules
extern void plugin_registry_init(void);
extern int plugin_registry_find_free_slot(void);
extern void* plugin_registry_allocate(uint8_t slot_id, size_t size);
extern void plugin_registry_release(uint8_t slot_id);
extern void plugin_registry_set_state(uint8_t slot_id, uint8_t state);
extern PluginMetadata* plugin_registry_get(uint8_t slot_id);
extern bool plugin_registry_parse_exports(uint8_t slot_id, const void* plugin_data, size_t size);
extern bool plugin_header_validate(const PluginHeader* header);
extern bool plugin_header_verify_checksum(const void* plugin, size_t size);

// Host interface function declarations
extern void host_log(const char* msg);
extern uint32_t host_get_tick(void);

// Host interface instance
static const struct {
    uint32_t version;
    void (*log)(const char* msg);
    uint32_t (*get_tick)(void);
} host_interface = {
    .version = 1,
    .log = host_log,
    .get_tick = host_get_tick
};

// Memory copy function (no standard library)
static void plugin_memcpy(void* dest, const void* src, size_t n) {
    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;

    for (size_t i = 0; i < n; i++) {
        d[i] = s[i];
    }
}

// String length function (no standard library)
static size_t plugin_strlen(const char* str) {
    size_t len = 0;
    while (str[len] != '\0' && len < 256) { // Safety limit
        len++;
    }
    return len;
}

/**
 * Load a plugin binary into a memory slot
 * @param plugin_data Raw plugin binary data
 * @param size Size of plugin data
 * @param slot_id Target slot ID (0-3), or -1 for auto-allocation
 * @return Slot ID on success, negative error code on failure
 */
int32_t plugin_load(const uint8_t* plugin_data, size_t size, int8_t slot_id) {
    if (plugin_data == NULL || size < sizeof(PluginHeader)) {
        host_log("Plugin load failed: Invalid parameters");
        return -1;
    }

    // Initialize registry if needed
    plugin_registry_init();

    // Auto-allocate slot if requested
    if (slot_id < 0) {
        slot_id = plugin_registry_find_free_slot();
        if (slot_id < 0) {
            host_log("Plugin load failed: No free slots");
            return -2;
        }
    }

    // Validate slot ID
    if (slot_id >= 4) {
        host_log("Plugin load failed: Invalid slot ID");
        return -3;
    }

    // Validate plugin header
    const PluginHeader* header = (const PluginHeader*)plugin_data;
    if (!plugin_header_validate(header)) {
        host_log("Plugin load failed: Invalid header");
        return -4;
    }

    // Check size consistency
    if (header->size != size || size > MAX_PLUGIN_SIZE) {
        host_log("Plugin load failed: Size mismatch");
        return -5;
    }

    // Verify checksum
    if (!plugin_header_verify_checksum(plugin_data, size)) {
        host_log("Plugin load failed: Checksum error");
        return -6;
    }

    // Allocate memory slot
    void* slot_memory = plugin_registry_allocate(slot_id, size);
    if (slot_memory == NULL) {
        host_log("Plugin load failed: Slot allocation error");
        return -7;
    }

    // Copy plugin data to slot
    plugin_memcpy(slot_memory, plugin_data, size);

    // Update plugin metadata
    PluginMetadata* metadata = plugin_registry_get(slot_id);
    if (metadata == NULL) {
        plugin_registry_release(slot_id);
        host_log("Plugin load failed: Metadata error");
        return -8;
    }

    // Copy header to metadata
    plugin_memcpy(&metadata->header, header, sizeof(PluginHeader));

    // Parse export table
    if (!plugin_registry_parse_exports(slot_id, slot_memory, size)) {
        plugin_registry_release(slot_id);
        host_log("Plugin load failed: Export parsing error");
        return -9;
    }

    // Mark as loaded
    plugin_registry_set_state(slot_id, PLUGIN_STATE_LOADED);

    host_log("Plugin loaded successfully");
    return slot_id;
}

/**
 * Initialize a loaded plugin
 * @param slot_id Plugin slot ID
 * @return 0 on success, negative error code on failure
 */
int32_t plugin_initialize(uint8_t slot_id) {
    if (slot_id >= 4) {
        host_log("Plugin init failed: Invalid slot ID");
        return -1;
    }

    PluginMetadata* metadata = plugin_registry_get(slot_id);
    if (metadata == NULL || metadata->state != PLUGIN_STATE_LOADED) {
        host_log("Plugin init failed: Plugin not loaded");
        return -2;
    }

    // Calculate entry point address
    uint8_t* base = (uint8_t*)metadata->base_addr;
    if (metadata->header.code_offset == 0) {
        host_log("Plugin init failed: No entry point");
        return -3;
    }

    // Get plugin init function
    typedef int32_t (*plugin_init_func_t)(const void* host_interface);
    plugin_init_func_t init_func = (plugin_init_func_t)(base + metadata->header.code_offset);

    // Mark as initializing
    plugin_registry_set_state(slot_id, PLUGIN_STATE_INIT);

    // Call plugin initialization
    int32_t result = init_func(&host_interface);
    if (result != 0) {
        plugin_registry_set_state(slot_id, PLUGIN_STATE_ERROR);
        host_log("Plugin init failed: Plugin init function returned error");
        return -4;
    }

    // Mark as active
    plugin_registry_set_state(slot_id, PLUGIN_STATE_ACTIVE);
    metadata->header.flags |= PLUGIN_FLAG_INIT_DONE;

    host_log("Plugin initialized successfully");
    return 0;
}

/**
 * Unload a plugin from memory
 * @param slot_id Plugin slot ID
 * @return 0 on success, negative error code on failure
 */
int32_t plugin_unload(uint8_t slot_id) {
    if (slot_id >= 4) {
        host_log("Plugin unload failed: Invalid slot ID");
        return -1;
    }

    PluginMetadata* metadata = plugin_registry_get(slot_id);
    if (metadata == NULL || metadata->state == PLUGIN_STATE_EMPTY) {
        host_log("Plugin unload: Slot already empty");
        return 0; // Not an error
    }

    // Call plugin shutdown if active
    if (metadata->state == PLUGIN_STATE_ACTIVE) {
        uint8_t* base = (uint8_t*)metadata->base_addr;

        // Try to find shutdown function (simplified approach)
        typedef int32_t (*plugin_shutdown_func_t)(void);
        plugin_shutdown_func_t shutdown_func = (plugin_shutdown_func_t)(base + metadata->header.code_offset + 4);

        // Call shutdown (ignore errors during unload)
        shutdown_func();
    }

    // Release slot
    plugin_registry_release(slot_id);

    host_log("Plugin unloaded successfully");
    return 0;
}

/**
 * Execute plugin function
 * @param slot_id Plugin slot ID
 * @param cmd Command/function ID
 * @param input Input data buffer
 * @param output Output data buffer
 * @return 0 on success, negative error code on failure
 */
int32_t plugin_execute(uint8_t slot_id, uint32_t cmd, const uint8_t* input, uint8_t* output) {
    if (slot_id >= 4) {
        host_log("Plugin execute failed: Invalid slot ID");
        return -1;
    }

    PluginMetadata* metadata = plugin_registry_get(slot_id);
    if (metadata == NULL || metadata->state != PLUGIN_STATE_ACTIVE) {
        host_log("Plugin execute failed: Plugin not active");
        return -2;
    }

    // Get plugin execute function
    uint8_t* base = (uint8_t*)metadata->base_addr;
    typedef int32_t (*plugin_execute_func_t)(uint32_t cmd, const uint8_t* input, uint8_t* output);
    plugin_execute_func_t execute_func = (plugin_execute_func_t)(base + metadata->header.code_offset + 8);

    // Call plugin execute function
    int32_t result = execute_func(cmd, input, output);
    if (result != 0) {
        host_log("Plugin execute failed: Plugin function returned error");
        return -3;
    }

    return 0;
}

/**
 * Get plugin state
 * @param slot_id Plugin slot ID
 * @return Plugin state, or PLUGIN_STATE_EMPTY if invalid slot
 */
uint8_t plugin_get_state(uint8_t slot_id) {
    if (slot_id >= 4) {
        return PLUGIN_STATE_EMPTY;
    }

    PluginMetadata* metadata = plugin_registry_get(slot_id);
    if (metadata == NULL) {
        return PLUGIN_STATE_EMPTY;
    }

    return metadata->state;
}

/**
 * Find exported function in a plugin
 * @param slot_id Plugin slot ID
 * @param name Function name
 * @return Function pointer, or NULL if not found
 */
void* plugin_find_export(uint8_t slot_id, const char* name) {
    if (slot_id >= 4 || name == NULL) {
        return NULL;
    }

    PluginMetadata* metadata = plugin_registry_get(slot_id);
    if (metadata == NULL || metadata->state == PLUGIN_STATE_EMPTY) {
        return NULL;
    }

    // Simple export lookup - in real implementation would use export table
    // For now, support basic functions based on naming convention
    size_t name_len = plugin_strlen(name);

    // Check for "plugin_init"
    if (name_len == 11) {
        const char* init_name = "plugin_init";
        bool match = true;
        for (size_t i = 0; i < 11; i++) {
            if (name[i] != init_name[i]) {
                match = false;
                break;
            }
        }
        if (match) {
            uint8_t* base = (uint8_t*)metadata->base_addr;
            return base + metadata->header.code_offset;
        }
    }

    return NULL;
}

/**
 * Get plugin information
 * @param slot_id Plugin slot ID
 * @param info Output buffer for plugin info (32 bytes max)
 * @return 0 on success, negative error code on failure
 */
int32_t plugin_get_info(uint8_t slot_id, char* info) {
    if (slot_id >= 4 || info == NULL) {
        return -1;
    }

    PluginMetadata* metadata = plugin_registry_get(slot_id);
    if (metadata == NULL || metadata->state == PLUGIN_STATE_EMPTY) {
        // Format: "Slot X: Empty"
        info[0] = 'S'; info[1] = 'l'; info[2] = 'o'; info[3] = 't';
        info[4] = ' '; info[5] = '0' + slot_id; info[6] = ':';
        info[7] = ' '; info[8] = 'E'; info[9] = 'm'; info[10] = 'p';
        info[11] = 't'; info[12] = 'y'; info[13] = '\0';
        return 0;
    }

    // Format: "Slot X: Active (YYYY bytes)"
    info[0] = 'S'; info[1] = 'l'; info[2] = 'o'; info[3] = 't';
    info[4] = ' '; info[5] = '0' + slot_id; info[6] = ':';
    info[7] = ' ';

    switch (metadata->state) {
        case PLUGIN_STATE_LOADED:
            info[8] = 'L'; info[9] = 'o'; info[10] = 'a'; info[11] = 'd';
            info[12] = 'e'; info[13] = 'd'; info[14] = '\0';
            break;
        case PLUGIN_STATE_INIT:
            info[8] = 'I'; info[9] = 'n'; info[10] = 'i'; info[11] = 't';
            info[12] = '\0';
            break;
        case PLUGIN_STATE_ACTIVE:
            info[8] = 'A'; info[9] = 'c'; info[10] = 't'; info[11] = 'i';
            info[12] = 'v'; info[13] = 'e'; info[14] = '\0';
            break;
        case PLUGIN_STATE_ERROR:
            info[8] = 'E'; info[9] = 'r'; info[10] = 'r'; info[11] = 'o';
            info[12] = 'r'; info[13] = '\0';
            break;
        default:
            info[8] = 'U'; info[9] = 'n'; info[10] = 'k'; info[11] = 'n';
            info[12] = 'o'; info[13] = 'w'; info[14] = 'n'; info[15] = '\0';
            break;
    }

    return 0;
}