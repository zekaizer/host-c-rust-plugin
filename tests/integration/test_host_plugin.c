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
    void* (*allocate)(size_t size);
    void (*deallocate)(void* ptr);
} HostInterface;

// Standard plugin interface
typedef struct {
    int32_t (*init)(const HostInterface* host);
    int32_t (*execute)(uint32_t cmd, const uint8_t* input, uint8_t* output);
    int32_t (*shutdown)(void);
} PluginInterface;

// Command definitions for test plugins
#define CMD_ADD 1
#define CMD_SUB 2
#define CMD_MUL 3
#define CMD_DIV 4
#define CMD_STATUS 100
#define CMD_INVALID 999

// Function declarations (to be implemented in host)
extern bool load_plugin_from_memory(const uint8_t* plugin_data, size_t size, uint8_t slot);
extern bool init_plugin(uint8_t slot, const HostInterface* host_interface);
extern PluginRegistry* get_plugin_registry(uint8_t slot);
extern bool unload_plugin(uint8_t slot);
extern void reset_plugin_system(void);
extern int32_t call_plugin_function(uint8_t slot, const char* func_name, uint32_t cmd, const uint8_t* input, uint8_t* output);
extern bool plugin_has_function(uint8_t slot, const char* func_name);
extern void* get_plugin_function_ptr(uint8_t slot, const char* func_name);

// Mock host interface state
static char log_buffer[256];
static uint32_t tick_counter = 0;
static bool allocation_allowed = true;

// Mock host interface functions
static void mock_log(const char* msg) {
    strncpy(log_buffer, msg, sizeof(log_buffer) - 1);
    log_buffer[sizeof(log_buffer) - 1] = '\0';
}

static uint32_t mock_get_tick(void) {
    return ++tick_counter;
}

static void* mock_allocate(size_t size) {
    if (!allocation_allowed || size > 1024) {
        return NULL;
    }
    // Simple mock - in real implementation would use proper allocator
    static uint8_t mock_memory[1024];
    static size_t allocated = 0;

    if (allocated + size > sizeof(mock_memory)) {
        return NULL;
    }

    void* ptr = mock_memory + allocated;
    allocated += size;
    return ptr;
}

static void mock_deallocate(void* ptr) {
    // Mock implementation - in real system would properly deallocate
    (void)ptr;
}

// Create comprehensive mock plugin with math functions
static uint8_t create_math_plugin(uint8_t* buffer, size_t buffer_size) {
    if (buffer_size < 512) return 0;

    // Clear buffer
    memset(buffer, 0, buffer_size);

    // Create valid header
    PluginHeader* header = (PluginHeader*)buffer;
    header->magic = PLUGIN_MAGIC;
    header->version = PLUGIN_VERSION;
    header->flags = 0;
    header->size = 512;
    header->code_offset = HEADER_SIZE;
    header->code_size = 256;
    header->data_offset = HEADER_SIZE + 256;
    header->data_size = 224;
    header->checksum = 0x12345678;  // Mock checksum

    // Add mock code section (ARM64 instructions)
    uint8_t* code_section = buffer + HEADER_SIZE;
    for (int i = 0; i < 256; i += 4) {
        // ARM64 NOP instruction: 0xD503201F
        code_section[i] = 0x1F;
        code_section[i+1] = 0x20;
        code_section[i+2] = 0x03;
        code_section[i+3] = 0xD5;
    }

    // Create export table in data section
    ExportTable* exports = (ExportTable*)(buffer + HEADER_SIZE + 256);
    exports->count = 5;

    // Export entries
    exports->entries[0].name_offset = HEADER_SIZE + 256 + sizeof(ExportTable);
    exports->entries[0].func_offset = HEADER_SIZE + 16;  // init function

    exports->entries[1].name_offset = exports->entries[0].name_offset + 5;  // "init" + null
    exports->entries[1].func_offset = HEADER_SIZE + 32;  // execute function

    exports->entries[2].name_offset = exports->entries[1].name_offset + 8;  // "execute" + null
    exports->entries[2].func_offset = HEADER_SIZE + 48;  // shutdown function

    exports->entries[3].name_offset = exports->entries[2].name_offset + 9;  // "shutdown" + null
    exports->entries[3].func_offset = HEADER_SIZE + 64;  // add function

    exports->entries[4].name_offset = exports->entries[3].name_offset + 4;  // "add" + null
    exports->entries[4].func_offset = HEADER_SIZE + 80;  // status function

    // Add function names
    char* names = (char*)(buffer + exports->entries[0].name_offset);
    strcpy(names, "init");
    names += 5;
    strcpy(names, "execute");
    names += 8;
    strcpy(names, "shutdown");
    names += 9;
    strcpy(names, "add");
    names += 4;
    strcpy(names, "status");

    return 1;
}

// Test: Load and communicate with math plugin
int test_load_and_call_math_plugin(void) {
    uint8_t plugin_buffer[1024];
    uint8_t slot = 0;

    // Reset system
    reset_plugin_system();
    memset(log_buffer, 0, sizeof(log_buffer));
    tick_counter = 0;

    // Create and load math plugin
    TEST_ASSERT(create_math_plugin(plugin_buffer, sizeof(plugin_buffer)) == 1);
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer, 512, slot) == true);

    // Initialize with host interface
    HostInterface host_interface = {
        .version = 0x00010000,
        .log = mock_log,
        .get_tick = mock_get_tick,
        .allocate = mock_allocate,
        .deallocate = mock_deallocate
    };
    TEST_ASSERT(init_plugin(slot, &host_interface) == true);

    // Check plugin is ready
    PluginRegistry* registry = get_plugin_registry(slot);
    TEST_ASSERT(registry != NULL);
    TEST_ASSERT(registry->state == PLUGIN_READY);

    // Test function existence
    TEST_ASSERT(plugin_has_function(slot, "init") == true);
    TEST_ASSERT(plugin_has_function(slot, "execute") == true);
    TEST_ASSERT(plugin_has_function(slot, "add") == true);
    TEST_ASSERT(plugin_has_function(slot, "nonexistent") == false);

    return TEST_PASS;
}

// Test: Call plugin functions with different commands
int test_plugin_function_calls(void) {
    uint8_t plugin_buffer[1024];
    uint8_t slot = 1;
    uint8_t input_data[64];
    uint8_t output_data[64];

    // Reset system
    reset_plugin_system();

    // Setup plugin
    TEST_ASSERT(create_math_plugin(plugin_buffer, sizeof(plugin_buffer)) == 1);
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer, 512, slot) == true);

    HostInterface host_interface = {
        .version = 0x00010000,
        .log = mock_log,
        .get_tick = mock_get_tick,
        .allocate = mock_allocate,
        .deallocate = mock_deallocate
    };
    TEST_ASSERT(init_plugin(slot, &host_interface) == true);

    // Test ADD command
    memset(input_data, 0, sizeof(input_data));
    memset(output_data, 0, sizeof(output_data));
    *(uint32_t*)input_data = 10;  // First operand
    *(uint32_t*)(input_data + 4) = 20;  // Second operand

    int32_t result = call_plugin_function(slot, "execute", CMD_ADD, input_data, output_data);
    TEST_ASSERT(result == 0);  // Success

    // Test STATUS command
    memset(output_data, 0, sizeof(output_data));
    result = call_plugin_function(slot, "execute", CMD_STATUS, NULL, output_data);
    TEST_ASSERT(result == 0);

    // Test invalid command
    result = call_plugin_function(slot, "execute", CMD_INVALID, input_data, output_data);
    TEST_ASSERT(result != 0);  // Should fail with invalid command

    return TEST_PASS;
}

// Test: Plugin error handling and recovery
int test_plugin_error_handling(void) {
    uint8_t plugin_buffer[1024];
    uint8_t slot = 2;

    // Reset system
    reset_plugin_system();

    // Setup plugin
    TEST_ASSERT(create_math_plugin(plugin_buffer, sizeof(plugin_buffer)) == 1);
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer, 512, slot) == true);

    HostInterface host_interface = {
        .version = 0x00010000,
        .log = mock_log,
        .get_tick = mock_get_tick,
        .allocate = mock_allocate,
        .deallocate = mock_deallocate
    };
    TEST_ASSERT(init_plugin(slot, &host_interface) == true);

    // Test call to non-existent function
    uint8_t dummy_data[32] = {0};
    int32_t result = call_plugin_function(slot, "nonexistent", CMD_ADD, dummy_data, dummy_data);
    TEST_ASSERT(result != 0);  // Should fail

    // Test call with NULL parameters
    result = call_plugin_function(slot, "execute", CMD_ADD, NULL, NULL);
    TEST_ASSERT(result != 0);  // Should handle gracefully

    // Plugin should still be operational after errors
    PluginRegistry* registry = get_plugin_registry(slot);
    TEST_ASSERT(registry != NULL);
    TEST_ASSERT(registry->state == PLUGIN_READY);

    // Test valid call still works
    result = call_plugin_function(slot, "execute", CMD_STATUS, dummy_data, dummy_data);
    TEST_ASSERT(result == 0);

    return TEST_PASS;
}

// Test: Host service calls from plugin
int test_host_service_calls(void) {
    uint8_t plugin_buffer[1024];
    uint8_t slot = 3;

    // Reset system and mock state
    reset_plugin_system();
    memset(log_buffer, 0, sizeof(log_buffer));
    tick_counter = 0;
    allocation_allowed = true;

    // Setup plugin
    TEST_ASSERT(create_math_plugin(plugin_buffer, sizeof(plugin_buffer)) == 1);
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer, 512, slot) == true);

    HostInterface host_interface = {
        .version = 0x00010000,
        .log = mock_log,
        .get_tick = mock_get_tick,
        .allocate = mock_allocate,
        .deallocate = mock_deallocate
    };
    TEST_ASSERT(init_plugin(slot, &host_interface) == true);

    // Test plugin can call host logging (simulated)
    uint8_t log_test_data[64];
    strcpy((char*)log_test_data, "Plugin test message");

    int32_t result = call_plugin_function(slot, "execute", CMD_STATUS, log_test_data, NULL);
    TEST_ASSERT(result == 0);
    // In real implementation, plugin would call host->log() and we could check log_buffer

    // Test plugin can get tick count (simulated)
    uint8_t tick_data[64] = {0};
    result = call_plugin_function(slot, "execute", CMD_STATUS, NULL, tick_data);
    TEST_ASSERT(result == 0);
    // In real implementation, plugin would call host->get_tick() and return value

    return TEST_PASS;
}

// Test: Multiple plugins loaded simultaneously
int test_multiple_plugins(void) {
    uint8_t plugin_buffer1[1024];
    uint8_t plugin_buffer2[1024];
    uint8_t slot1 = 0, slot2 = 1;

    // Reset system
    reset_plugin_system();

    // Create and load first plugin
    TEST_ASSERT(create_math_plugin(plugin_buffer1, sizeof(plugin_buffer1)) == 1);
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer1, 512, slot1) == true);

    // Create and load second plugin
    TEST_ASSERT(create_math_plugin(plugin_buffer2, sizeof(plugin_buffer2)) == 1);
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer2, 512, slot2) == true);

    // Initialize both plugins
    HostInterface host_interface = {
        .version = 0x00010000,
        .log = mock_log,
        .get_tick = mock_get_tick,
        .allocate = mock_allocate,
        .deallocate = mock_deallocate
    };

    TEST_ASSERT(init_plugin(slot1, &host_interface) == true);
    TEST_ASSERT(init_plugin(slot2, &host_interface) == true);

    // Both should be ready
    PluginRegistry* registry1 = get_plugin_registry(slot1);
    PluginRegistry* registry2 = get_plugin_registry(slot2);

    TEST_ASSERT(registry1 != NULL && registry1->state == PLUGIN_READY);
    TEST_ASSERT(registry2 != NULL && registry2->state == PLUGIN_READY);

    // Test calls to both plugins
    uint8_t test_data[64] = {0};

    TEST_ASSERT(call_plugin_function(slot1, "execute", CMD_STATUS, test_data, test_data) == 0);
    TEST_ASSERT(call_plugin_function(slot2, "execute", CMD_STATUS, test_data, test_data) == 0);

    return TEST_PASS;
}

// Test: Plugin memory isolation
int test_plugin_memory_isolation(void) {
    uint8_t plugin_buffer[1024];
    uint8_t slot = 0;

    // Reset system
    reset_plugin_system();

    // Setup plugin
    TEST_ASSERT(create_math_plugin(plugin_buffer, sizeof(plugin_buffer)) == 1);
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer, 512, slot) == true);

    HostInterface host_interface = {
        .version = 0x00010000,
        .log = mock_log,
        .get_tick = mock_get_tick,
        .allocate = mock_allocate,
        .deallocate = mock_deallocate
    };
    TEST_ASSERT(init_plugin(slot, &host_interface) == true);

    // Test plugin has isolated memory space
    PluginRegistry* registry = get_plugin_registry(slot);
    TEST_ASSERT(registry != NULL);
    TEST_ASSERT(registry->base_addr != 0);

    // Verify plugin memory boundaries
    uintptr_t plugin_start = registry->base_addr;
    uintptr_t plugin_end = plugin_start + registry->header.size;

    TEST_ASSERT(plugin_end - plugin_start <= MAX_PLUGIN_SIZE);
    TEST_ASSERT((plugin_start & 0xF) == 0);  // 16-byte aligned

    return TEST_PASS;
}

// Test: Resource management and cleanup
int test_resource_cleanup(void) {
    uint8_t plugin_buffer[1024];
    uint8_t slot = 1;

    // Reset system
    reset_plugin_system();
    allocation_allowed = true;

    // Setup and use plugin
    TEST_ASSERT(create_math_plugin(plugin_buffer, sizeof(plugin_buffer)) == 1);
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer, 512, slot) == true);

    HostInterface host_interface = {
        .version = 0x00010000,
        .log = mock_log,
        .get_tick = mock_get_tick,
        .allocate = mock_allocate,
        .deallocate = mock_deallocate
    };
    TEST_ASSERT(init_plugin(slot, &host_interface) == true);

    // Test plugin uses host allocator
    uint8_t alloc_data[64] = {0};
    *(uint32_t*)alloc_data = 100;  // Request 100 bytes

    int32_t result = call_plugin_function(slot, "execute", CMD_STATUS, alloc_data, alloc_data);
    TEST_ASSERT(result == 0);

    // Test cleanup on unload
    TEST_ASSERT(unload_plugin(slot) == true);

    // Slot should be empty
    PluginRegistry* registry = get_plugin_registry(slot);
    TEST_ASSERT(registry == NULL || registry->state == PLUGIN_EMPTY);

    return TEST_PASS;
}

// Test: Plugin shutdown sequence
int test_plugin_shutdown_sequence(void) {
    uint8_t plugin_buffer[1024];
    uint8_t slot = 2;

    // Reset system
    reset_plugin_system();

    // Setup plugin
    TEST_ASSERT(create_math_plugin(plugin_buffer, sizeof(plugin_buffer)) == 1);
    TEST_ASSERT(load_plugin_from_memory(plugin_buffer, 512, slot) == true);

    HostInterface host_interface = {
        .version = 0x00010000,
        .log = mock_log,
        .get_tick = mock_get_tick,
        .allocate = mock_allocate,
        .deallocate = mock_deallocate
    };
    TEST_ASSERT(init_plugin(slot, &host_interface) == true);

    // Plugin should be ready
    PluginRegistry* registry = get_plugin_registry(slot);
    TEST_ASSERT(registry != NULL && registry->state == PLUGIN_READY);

    // Call shutdown function explicitly
    int32_t result = call_plugin_function(slot, "shutdown", 0, NULL, NULL);
    TEST_ASSERT(result == 0);

    // Unload should succeed after shutdown
    TEST_ASSERT(unload_plugin(slot) == true);

    return TEST_PASS;
}

// Main test runner
int main(void) {
    int failed = 0;

    if (test_load_and_call_math_plugin() != TEST_PASS) {
        failed++;
    }

    if (test_plugin_function_calls() != TEST_PASS) {
        failed++;
    }

    if (test_plugin_error_handling() != TEST_PASS) {
        failed++;
    }

    if (test_host_service_calls() != TEST_PASS) {
        failed++;
    }

    if (test_multiple_plugins() != TEST_PASS) {
        failed++;
    }

    if (test_plugin_memory_isolation() != TEST_PASS) {
        failed++;
    }

    if (test_resource_cleanup() != TEST_PASS) {
        failed++;
    }

    if (test_plugin_shutdown_sequence() != TEST_PASS) {
        failed++;
    }

    return failed;
}