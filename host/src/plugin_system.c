#include "../include/plugin_header.h"
#include <stddef.h>
#include <stdbool.h>

// External declarations
extern void plugin_registry_init(void);
extern int plugin_registry_find_free_slot(void);
extern void* plugin_registry_allocate(uint8_t slot_id, size_t size);
extern void plugin_registry_release(uint8_t slot_id);
extern PluginMetadata* plugin_registry_get(uint8_t slot_id);
extern void plugin_registry_set_state(uint8_t slot_id, uint8_t state);
extern bool plugin_registry_parse_exports(uint8_t slot_id, const void* plugin_data, size_t size);

// Plugin loader functions
extern bool plugin_load(const void* plugin_data, size_t size, uint8_t* slot_id);
extern bool plugin_unload(uint8_t slot_id);
extern void* plugin_get_function(uint8_t slot_id, const char* name);

// Simple memory copy (no stdlib)
static void plugin_memcpy(void* dest, const void* src, size_t n) {
    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;
    for (size_t i = 0; i < n; i++) {
        d[i] = s[i];
    }
}

// Initialize plugin system
void plugin_system_init(void) {
    plugin_registry_init();
}

// Load a plugin into the system
int plugin_system_load(const void* plugin_data, size_t size) {
    if (plugin_data == NULL || size == 0) {
        return -1;
    }

    // Find free slot
    int slot = plugin_registry_find_free_slot();
    if (slot < 0) {
        return -1;  // No free slots
    }

    uint8_t slot_id = (uint8_t)slot;

    // Load plugin using loader
    if (!plugin_load(plugin_data, size, &slot_id)) {
        return -1;
    }

    return slot_id;
}

// Unload a plugin from the system
bool plugin_system_unload(uint8_t slot_id) {
    return plugin_unload(slot_id);
}

// Execute plugin function
int plugin_system_execute(uint8_t slot_id, uint32_t command, int arg1, int arg2) {
    PluginMetadata* meta = plugin_registry_get(slot_id);
    if (meta == NULL || meta->state != PLUGIN_STATE_ACTIVE) {
        return -1;
    }

    // Find plugin_execute function
    typedef int (*plugin_execute_fn)(uint32_t, int, int);
    plugin_execute_fn execute = (plugin_execute_fn)plugin_get_function(slot_id, "plugin_execute");

    if (execute == NULL) {
        return -1;
    }

    // Call the function
    return execute(command, arg1, arg2);
}

// Get plugin information
bool plugin_system_get_info(uint8_t slot_id, PluginMetadata* info) {
    if (info == NULL) {
        return false;
    }

    PluginMetadata* meta = plugin_registry_get(slot_id);
    if (meta == NULL) {
        return false;
    }

    // Copy metadata
    plugin_memcpy(info, meta, sizeof(PluginMetadata));
    return true;
}

// List all loaded plugins
int plugin_system_list(uint8_t* slots, int max_slots) {
    if (slots == NULL || max_slots <= 0) {
        return 0;
    }

    int count = 0;
    for (uint8_t i = 0; i < 4 && count < max_slots; i++) {
        PluginMetadata* meta = plugin_registry_get(i);
        if (meta != NULL && meta->state != PLUGIN_STATE_EMPTY) {
            slots[count++] = i;
        }
    }

    return count;
}

// Initialize all loaded plugins
bool plugin_system_init_all(void) {
    bool all_success = true;

    for (uint8_t i = 0; i < 4; i++) {
        PluginMetadata* meta = plugin_registry_get(i);
        if (meta != NULL && meta->state == PLUGIN_STATE_LOADED) {
            // Find plugin_init function
            typedef int (*plugin_init_fn)(void);
            plugin_init_fn init = (plugin_init_fn)plugin_get_function(i, "plugin_init");

            if (init != NULL) {
                if (init() == 0) {
                    plugin_registry_set_state(i, PLUGIN_STATE_ACTIVE);
                } else {
                    plugin_registry_set_state(i, PLUGIN_STATE_ERROR);
                    all_success = false;
                }
            }
        }
    }

    return all_success;
}

// Shutdown all plugins
void plugin_system_shutdown_all(void) {
    for (uint8_t i = 0; i < 4; i++) {
        PluginMetadata* meta = plugin_registry_get(i);
        if (meta != NULL && meta->state == PLUGIN_STATE_ACTIVE) {
            // Find plugin_shutdown function
            typedef int (*plugin_shutdown_fn)(void);
            plugin_shutdown_fn shutdown = (plugin_shutdown_fn)plugin_get_function(i, "plugin_shutdown");

            if (shutdown != NULL) {
                shutdown();
            }

            plugin_unload(i);
        }
    }
}

// Reset plugin system
void plugin_system_reset(void) {
    plugin_system_shutdown_all();
    plugin_registry_init();
}