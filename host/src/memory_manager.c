#include "../include/plugin_header.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// Memory configuration for 2 slots @ 1KB each
#define PLUGIN_SLOTS 2
#define SLOT_SIZE 1024

// Slot allocation tracking
typedef struct {
    bool allocated;
    uint32_t size_used;
    uint8_t plugin_id;
    void* base_address;
} SlotInfo;

// Memory layout (2KB total for plugins)
static uint8_t plugin_memory_pool[PLUGIN_SLOTS * SLOT_SIZE] __attribute__((aligned(16)));
static SlotInfo slot_table[PLUGIN_SLOTS];
static bool manager_initialized = false;

// Initialize memory manager
void memory_manager_init(void) {
    if (manager_initialized) {
        return;
    }

    // Clear memory pool
    for (size_t i = 0; i < sizeof(plugin_memory_pool); i++) {
        plugin_memory_pool[i] = 0;
    }

    // Initialize slot table
    for (int i = 0; i < PLUGIN_SLOTS; i++) {
        slot_table[i].allocated = false;
        slot_table[i].size_used = 0;
        slot_table[i].plugin_id = 0xFF;  // Invalid ID
        slot_table[i].base_address = &plugin_memory_pool[i * SLOT_SIZE];
    }

    manager_initialized = true;
}

// Allocate a slot for a plugin
void* memory_manager_allocate_slot(uint32_t size, uint8_t* slot_id) {
    if (!manager_initialized) {
        memory_manager_init();
    }

    if (size > SLOT_SIZE || size == 0 || slot_id == NULL) {
        return NULL;
    }

    // Find free slot
    for (int i = 0; i < PLUGIN_SLOTS; i++) {
        if (!slot_table[i].allocated) {
            slot_table[i].allocated = true;
            slot_table[i].size_used = size;
            slot_table[i].plugin_id = i;
            *slot_id = i;

            // Clear the slot memory
            uint8_t* mem = (uint8_t*)slot_table[i].base_address;
            for (uint32_t j = 0; j < SLOT_SIZE; j++) {
                mem[j] = 0;
            }

            return slot_table[i].base_address;
        }
    }

    return NULL;  // No free slots
}

// Free a plugin slot
void memory_manager_free_slot(uint8_t slot_id) {
    if (!manager_initialized || slot_id >= PLUGIN_SLOTS) {
        return;
    }

    // Clear slot memory
    uint8_t* mem = (uint8_t*)slot_table[slot_id].base_address;
    for (uint32_t i = 0; i < SLOT_SIZE; i++) {
        mem[i] = 0;
    }

    // Mark slot as free
    slot_table[slot_id].allocated = false;
    slot_table[slot_id].size_used = 0;
    slot_table[slot_id].plugin_id = 0xFF;
}

// Get slot base address
void* memory_manager_get_slot_base(uint8_t slot_id) {
    if (!manager_initialized || slot_id >= PLUGIN_SLOTS) {
        return NULL;
    }

    if (!slot_table[slot_id].allocated) {
        return NULL;
    }

    return slot_table[slot_id].base_address;
}

// Get slot info
bool memory_manager_get_slot_info(uint8_t slot_id, SlotInfo* info) {
    if (!manager_initialized || slot_id >= PLUGIN_SLOTS || info == NULL) {
        return false;
    }

    // Copy slot info
    info->allocated = slot_table[slot_id].allocated;
    info->size_used = slot_table[slot_id].size_used;
    info->plugin_id = slot_table[slot_id].plugin_id;
    info->base_address = slot_table[slot_id].base_address;

    return true;
}

// Get number of free slots
int memory_manager_get_free_slots(void) {
    if (!manager_initialized) {
        memory_manager_init();
    }

    int free_count = 0;
    for (int i = 0; i < PLUGIN_SLOTS; i++) {
        if (!slot_table[i].allocated) {
            free_count++;
        }
    }

    return free_count;
}

// Get total memory usage
uint32_t memory_manager_get_usage(void) {
    if (!manager_initialized) {
        return 0;
    }

    uint32_t total = 0;
    for (int i = 0; i < PLUGIN_SLOTS; i++) {
        if (slot_table[i].allocated) {
            total += slot_table[i].size_used;
        }
    }

    return total;
}

// Check if slot is allocated
bool memory_manager_is_slot_allocated(uint8_t slot_id) {
    if (!manager_initialized || slot_id >= PLUGIN_SLOTS) {
        return false;
    }

    return slot_table[slot_id].allocated;
}

// Verify slot boundaries
bool memory_manager_verify_address(void* addr, uint32_t size) {
    if (!manager_initialized || addr == NULL || size == 0) {
        return false;
    }

    uintptr_t start = (uintptr_t)addr;
    uintptr_t end = start + size;
    uintptr_t pool_start = (uintptr_t)plugin_memory_pool;
    uintptr_t pool_end = pool_start + sizeof(plugin_memory_pool);

    // Check if address range is within plugin memory pool
    if (start >= pool_start && end <= pool_end) {
        return true;
    }

    return false;
}

// Reset all slots
void memory_manager_reset(void) {
    if (!manager_initialized) {
        memory_manager_init();
        return;
    }

    // Clear all slots
    for (int i = 0; i < PLUGIN_SLOTS; i++) {
        memory_manager_free_slot(i);
    }
}