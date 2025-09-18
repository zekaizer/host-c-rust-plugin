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

// Forward declaration
void* plugin_find_export(uint8_t slot_id, const char* name);

// Host interface instance (for future use)
__attribute__((unused))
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
        return -1;
    }

    // Initialize registry if needed
    plugin_registry_init();

    // Auto-allocate slot if requested
    if (slot_id < 0) {
        slot_id = plugin_registry_find_free_slot();
        if (slot_id < 0) {
            return -2;
        }
    }

    // Validate slot ID
    if (slot_id >= 4) {
        return -3;
    }

    // Validate plugin header
    const PluginHeader* header = (const PluginHeader*)plugin_data;
    if (!plugin_header_validate(header)) {
        return -4;
    }

    // Check size consistency
    if (header->size != size || size > MAX_PLUGIN_SIZE) {
        return -5;
    }

    // Verify checksum
    if (!plugin_header_verify_checksum(plugin_data, size)) {
        return -6;
    }

    // Allocate memory slot
    void* slot_memory = plugin_registry_allocate(slot_id, size);
    if (slot_memory == NULL) {
        return -7;
    }

    // Copy plugin data to slot
    plugin_memcpy(slot_memory, plugin_data, size);

    // Update plugin metadata
    PluginMetadata* metadata = plugin_registry_get(slot_id);
    if (metadata == NULL) {
        plugin_registry_release(slot_id);
        return -8;
    }

    // Copy header to metadata
    plugin_memcpy(&metadata->header, header, sizeof(PluginHeader));

    // Parse export table
    if (!plugin_registry_parse_exports(slot_id, slot_memory, size)) {
        plugin_registry_release(slot_id);
        return -9;
    }

    // Mark as loaded
    plugin_registry_set_state(slot_id, PLUGIN_STATE_LOADED);

    return slot_id;
}

/**
 * Initialize a loaded plugin
 * @param slot_id Plugin slot ID
 * @return 0 on success, negative error code on failure
 */
int32_t plugin_initialize(uint8_t slot_id) {
    if (slot_id >= 4) {
        return -1;
    }

    PluginMetadata* metadata = plugin_registry_get(slot_id);
    if (metadata == NULL || metadata->state != PLUGIN_STATE_LOADED) {
        return -2;
    }

    // Check for entry point
    if (metadata->header.code_offset == 0) {
        return -3;
    }

    // Get plugin init function (using plugin_find_export)
    typedef int32_t (*plugin_init_func_t)(void);
    plugin_init_func_t init_func = (plugin_init_func_t)plugin_find_export(slot_id, "plugin_init");

    if (init_func == NULL) {
        return -4;
    }

    // Mark as initializing
    plugin_registry_set_state(slot_id, PLUGIN_STATE_INIT);

    // Call plugin initialization (no parameters for our simple plugins)
    int32_t result = init_func();
    if (result != 0) {
        plugin_registry_set_state(slot_id, PLUGIN_STATE_ERROR);
        return -5;
    }

    // Mark as active
    plugin_registry_set_state(slot_id, PLUGIN_STATE_ACTIVE);
    metadata->header.flags |= PLUGIN_FLAG_INIT_DONE;

    return 0;
}

/**
 * Unload a plugin from memory
 * @param slot_id Plugin slot ID
 * @return 0 on success, negative error code on failure
 */
int32_t plugin_unload(uint8_t slot_id) {
    if (slot_id >= 4) {
        return -1;
    }

    PluginMetadata* metadata = plugin_registry_get(slot_id);
    if (metadata == NULL || metadata->state == PLUGIN_STATE_EMPTY) {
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
        return -1;
    }

    PluginMetadata* metadata = plugin_registry_get(slot_id);
    if (metadata == NULL || metadata->state != PLUGIN_STATE_ACTIVE) {
        return -2;
    }

    // Get plugin execute function using plugin_find_export
    typedef int32_t (*plugin_execute_func_t)(uint32_t command, int32_t arg1, int32_t arg2);
    plugin_execute_func_t execute_func = (plugin_execute_func_t)plugin_find_export(slot_id, "plugin_execute");

    if (execute_func == NULL) {
        return -3;
    }

    // Call plugin execute function with simplified signature
    // Convert input/output pointers to simple integers for our minimal plugin
    int32_t arg1 = (input != NULL) ? (int32_t)input[0] : 0;
    int32_t arg2 = 0; // Unused for now
    int32_t result = execute_func(cmd, arg1, arg2);

    // Store result in output if provided
    if (output != NULL && result >= 0) {
        output[0] = (uint8_t)(result & 0xFF);
        output[1] = (uint8_t)((result >> 8) & 0xFF);
        output[2] = (uint8_t)((result >> 16) & 0xFF);
        output[3] = (uint8_t)((result >> 24) & 0xFF);
    }
    if (result < 0) {
        return -4;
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

    uint8_t* base = (uint8_t*)metadata->base_addr;
    uint8_t* code_base = base + metadata->header.code_offset;

    // Check for "plugin_init" (at offset 4)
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
            return code_base + 4;
        }
    }

    // Check for "plugin_execute" (at offset 0xc)
    if (name_len == 14) {
        const char* exec_name = "plugin_execute";
        bool match = true;
        for (size_t i = 0; i < 14; i++) {
            if (name[i] != exec_name[i]) {
                match = false;
                break;
            }
        }
        if (match) {
            return code_base + 0xc;
        }
    }

    // Check for "plugin_shutdown" (at offset 0x28)
    if (name_len == 15) {
        const char* shutdown_name = "plugin_shutdown";
        bool match = true;
        for (size_t i = 0; i < 15; i++) {
            if (name[i] != shutdown_name[i]) {
                match = false;
                break;
            }
        }
        if (match) {
            return code_base + 0x28;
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