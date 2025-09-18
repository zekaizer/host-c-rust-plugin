#include <stdint.h>
#include <stdbool.h>
#include <string.h>

// Test framework minimal implementation
#define TEST_ASSERT(cond) if (!(cond)) return -1
#define TEST_PASS 0
#define TEST_FAIL -1

// Plugin header structure (from data model)
#define PLUGIN_MAGIC 0x504C4746  // "PLGF"
#define PLUGIN_VERSION 1
#define HEADER_SIZE 32
#define MAX_PLUGIN_SIZE 2048
#define MAX_EXPORTS 32

typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    uint32_t size;
    uint32_t code_offset;
    uint32_t code_size;
    uint32_t data_offset;
    uint32_t data_size;
    uint32_t checksum;
} __attribute__((packed)) PluginHeader;

// Export table structures
typedef struct {
    uint32_t name_offset;
    uint32_t func_offset;
} ExportEntry;

typedef struct {
    uint32_t count;
    ExportEntry entries[MAX_EXPORTS];
} ExportTable;

// Plugin states
typedef enum {
    PLUGIN_EMPTY = 0,
    PLUGIN_LOADING = 1,
    PLUGIN_READY = 2,
    PLUGIN_ERROR = 3
} PluginState;

// Plugin registry entry
typedef struct {
    uint8_t slot;
    PluginState state;
    uintptr_t base_addr;
    PluginHeader header;
    ExportTable* exports;
} PluginRegistry;

// Host interface provided to plugins
typedef struct {
    uint32_t version;
    void (*log)(const char* msg);
    uint32_t (*get_tick)(void);
} HostInterface;

// Standard plugin interface
typedef struct {
    int32_t (*init)(const HostInterface* host);
    int32_t (*execute)(uint32_t cmd, const uint8_t* input, uint8_t* output);
    int32_t (*shutdown)(void);
} PluginInterface;

// Function declarations (to be implemented in host)
extern bool load_plugin_from_memory(const uint8_t* plugin_data, size_t size, uint8_t slot);
extern bool init_plugin(uint8_t slot, const HostInterface* host_interface);
extern PluginRegistry* get_plugin_registry(uint8_t slot);
extern bool unload_plugin(uint8_t slot);
extern void reset_plugin_system(void);

// Mock host interface functions
static void mock_log(const char* msg) {
    // Mock implementation - in real system would output to debug console
    (void)msg;
}

static uint32_t mock_get_tick(void) {
    // Mock implementation - in real system would return system tick counter
    return 0x12345678;
}

// Mock plugin data with valid header
static uint8_t create_mock_plugin(uint8_t* buffer, size_t buffer_size) {
    if (buffer_size < 256) return 0;

    // Clear buffer
    memset(buffer, 0, buffer_size);

    // Create valid header
    PluginHeader* header = (PluginHeader*)buffer;
    header->magic = PLUGIN_MAGIC;
    header->version = PLUGIN_VERSION;
    header->flags = 0;
    header->size = 256;
    header->code_offset = HEADER_SIZE;
    header->code_size = 128;
    header->data_offset = HEADER_SIZE + 128;
    header->data_size = 96;
    header->checksum = 0x12345678;  // Mock checksum

    // Add mock code section (NOP instructions for ARM64)
    for (int i = HEADER_SIZE; i < HEADER_SIZE + 128; i += 4) {
        // ARM64 NOP instruction: 0xD503201F
        buffer[i] = 0x1F;
        buffer[i+1] = 0x20;
        buffer[i+2] = 0x03;
        buffer[i+3] = 0xD5;
    }

    // Add mock export table in data section
    ExportTable* exports = (ExportTable*)(buffer + HEADER_SIZE + 128);
    exports->count = 3;
    exports->entries[0].name_offset = HEADER_SIZE + 128 + 64;  // After export table
    exports->entries[0].func_offset = HEADER_SIZE + 16;        // Function in code section
    exports->entries[1].name_offset = HEADER_SIZE + 128 + 69;
    exports->entries[1].func_offset = HEADER_SIZE + 32;
    exports->entries[2].name_offset = HEADER_SIZE + 128 + 77;
    exports->entries[2].func_offset = HEADER_SIZE + 48;

    // Add function names
    strcpy((char*)(buffer + HEADER_SIZE + 128 + 64), "init");
    strcpy((char*)(buffer + HEADER_SIZE + 128 + 69), "execute");
    strcpy((char*)(buffer + HEADER_SIZE + 128 + 77), "shutdown");

    return 1;
}

// Test: Load valid plugin into empty slot
int test_load_valid_plugin(void) {
    uint8_t plugin_buffer[512];
    uint8_t slot = 0;

    // Reset system
    reset_plugin_system();

    // Create mock plugin
    TEST_ASSERT(create_mock_plugin(plugin_buffer, sizeof(plugin_buffer)) == 1);

    // Load plugin
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer, 256, slot) == true);

    // Check registry state
    PluginRegistry* registry = get_plugin_registry(slot);
    TEST_ASSERT(registry != NULL);
    TEST_ASSERT(registry->slot == slot);
    TEST_ASSERT(registry->state == PLUGIN_LOADING || registry->state == PLUGIN_READY);
    TEST_ASSERT(registry->header.magic == PLUGIN_MAGIC);

    return TEST_PASS;
}

// Test: Initialize loaded plugin with host interface
int test_init_plugin_with_host_interface(void) {
    uint8_t plugin_buffer[512];
    uint8_t slot = 1;

    // Reset system
    reset_plugin_system();

    // Create and load plugin
    TEST_ASSERT(create_mock_plugin(plugin_buffer, sizeof(plugin_buffer)) == 1);
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer, 256, slot) == true);

    // Create host interface
    HostInterface host_interface = {
        .version = 0x00010000,  // v1.0.0
        .log = mock_log,
        .get_tick = mock_get_tick
    };

    // Initialize plugin
    TEST_ASSERT(init_plugin(slot, &host_interface) == true);

    // Check final state
    PluginRegistry* registry = get_plugin_registry(slot);
    TEST_ASSERT(registry != NULL);
    TEST_ASSERT(registry->state == PLUGIN_READY);

    return TEST_PASS;
}

// Test: Fail to load plugin into occupied slot
int test_load_into_occupied_slot(void) {
    uint8_t plugin_buffer1[512];
    uint8_t plugin_buffer2[512];
    uint8_t slot = 2;

    // Reset system
    reset_plugin_system();

    // Create mock plugins
    TEST_ASSERT(create_mock_plugin(plugin_buffer1, sizeof(plugin_buffer1)) == 1);
    TEST_ASSERT(create_mock_plugin(plugin_buffer2, sizeof(plugin_buffer2)) == 1);

    // Load first plugin
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer1, 256, slot) == true);

    // Try to load second plugin into same slot (should fail)
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer2, 256, slot) == false);

    // Check that first plugin is still there
    PluginRegistry* registry = get_plugin_registry(slot);
    TEST_ASSERT(registry != NULL);
    TEST_ASSERT(registry->state != PLUGIN_EMPTY);

    return TEST_PASS;
}

// Test: Load plugin with invalid magic number
int test_load_invalid_magic(void) {
    uint8_t plugin_buffer[512];
    uint8_t slot = 3;

    // Reset system
    reset_plugin_system();

    // Create mock plugin with invalid magic
    TEST_ASSERT(create_mock_plugin(plugin_buffer, sizeof(plugin_buffer)) == 1);
    PluginHeader* header = (PluginHeader*)plugin_buffer;
    header->magic = 0xDEADBEEF;  // Invalid magic

    // Try to load plugin (should fail)
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer, 256, slot) == false);

    // Check that slot remains empty
    PluginRegistry* registry = get_plugin_registry(slot);
    TEST_ASSERT(registry == NULL || registry->state == PLUGIN_EMPTY);

    return TEST_PASS;
}

// Test: Load oversized plugin
int test_load_oversized_plugin(void) {
    uint8_t plugin_buffer[512];
    uint8_t slot = 0;

    // Reset system
    reset_plugin_system();

    // Create mock plugin with excessive size
    TEST_ASSERT(create_mock_plugin(plugin_buffer, sizeof(plugin_buffer)) == 1);
    PluginHeader* header = (PluginHeader*)plugin_buffer;
    header->size = MAX_PLUGIN_SIZE + 1;  // Exceed size limit

    // Try to load plugin (should fail)
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer, 256, slot) == false);

    // Check that slot remains empty
    PluginRegistry* registry = get_plugin_registry(slot);
    TEST_ASSERT(registry == NULL || registry->state == PLUGIN_EMPTY);

    return TEST_PASS;
}

// Test: Initialize plugin with incompatible host interface version
int test_init_incompatible_version(void) {
    uint8_t plugin_buffer[512];
    uint8_t slot = 1;

    // Reset system
    reset_plugin_system();

    // Create and load plugin
    TEST_ASSERT(create_mock_plugin(plugin_buffer, sizeof(plugin_buffer)) == 1);
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer, 256, slot) == true);

    // Create host interface with incompatible version
    HostInterface host_interface = {
        .version = 0x00020000,  // v2.0.0 (incompatible)
        .log = mock_log,
        .get_tick = mock_get_tick
    };

    // Try to initialize plugin (should fail)
    TEST_ASSERT(init_plugin(slot, &host_interface) == false);

    // Check that plugin is in error state
    PluginRegistry* registry = get_plugin_registry(slot);
    TEST_ASSERT(registry != NULL);
    TEST_ASSERT(registry->state == PLUGIN_ERROR);

    return TEST_PASS;
}

// Test: Unload initialized plugin
int test_unload_plugin(void) {
    uint8_t plugin_buffer[512];
    uint8_t slot = 2;

    // Reset system
    reset_plugin_system();

    // Create, load, and initialize plugin
    TEST_ASSERT(create_mock_plugin(plugin_buffer, sizeof(plugin_buffer)) == 1);
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer, 256, slot) == true);

    HostInterface host_interface = {
        .version = 0x00010000,
        .log = mock_log,
        .get_tick = mock_get_tick
    };
    TEST_ASSERT(init_plugin(slot, &host_interface) == true);

    // Verify plugin is ready
    PluginRegistry* registry = get_plugin_registry(slot);
    TEST_ASSERT(registry != NULL);
    TEST_ASSERT(registry->state == PLUGIN_READY);

    // Unload plugin
    TEST_ASSERT(unload_plugin(slot) == true);

    // Check that slot is now empty
    registry = get_plugin_registry(slot);
    TEST_ASSERT(registry == NULL || registry->state == PLUGIN_EMPTY);

    return TEST_PASS;
}

// Test: Plugin state transitions
int test_plugin_state_transitions(void) {
    uint8_t plugin_buffer[512];
    uint8_t slot = 3;

    // Reset system
    reset_plugin_system();

    // Initial state should be EMPTY
    PluginRegistry* registry = get_plugin_registry(slot);
    TEST_ASSERT(registry == NULL || registry->state == PLUGIN_EMPTY);

    // Load plugin -> LOADING/READY
    TEST_ASSERT(create_mock_plugin(plugin_buffer, sizeof(plugin_buffer)) == 1);
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer, 256, slot) == true);

    registry = get_plugin_registry(slot);
    TEST_ASSERT(registry != NULL);
    TEST_ASSERT(registry->state == PLUGIN_LOADING || registry->state == PLUGIN_READY);

    // Initialize plugin -> READY
    HostInterface host_interface = {
        .version = 0x00010000,
        .log = mock_log,
        .get_tick = mock_get_tick
    };
    TEST_ASSERT(init_plugin(slot, &host_interface) == true);

    registry = get_plugin_registry(slot);
    TEST_ASSERT(registry->state == PLUGIN_READY);

    // Unload plugin -> EMPTY
    TEST_ASSERT(unload_plugin(slot) == true);

    registry = get_plugin_registry(slot);
    TEST_ASSERT(registry == NULL || registry->state == PLUGIN_EMPTY);

    return TEST_PASS;
}

// Main test runner
int main(void) {
    int failed = 0;

    if (test_load_valid_plugin() != TEST_PASS) {
        failed++;
    }

    if (test_init_plugin_with_host_interface() != TEST_PASS) {
        failed++;
    }

    if (test_load_into_occupied_slot() != TEST_PASS) {
        failed++;
    }

    if (test_load_invalid_magic() != TEST_PASS) {
        failed++;
    }

    if (test_load_oversized_plugin() != TEST_PASS) {
        failed++;
    }

    if (test_init_incompatible_version() != TEST_PASS) {
        failed++;
    }

    if (test_unload_plugin() != TEST_PASS) {
        failed++;
    }

    if (test_plugin_state_transitions() != TEST_PASS) {
        failed++;
    }

    return failed;
}