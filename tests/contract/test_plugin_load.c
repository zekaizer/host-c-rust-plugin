#include <stdint.h>
#include <stdbool.h>
#include <string.h>

// Test framework minimal implementation
#define TEST_ASSERT(cond) if (!(cond)) return -1
#define TEST_PASS 0
#define TEST_FAIL -1

// Plugin constants and structures (from contract)
#define PLUGIN_MAGIC 0x504C4746  // "PLGF"
#define PLUGIN_VERSION 0x01000000  // v1.0.0
#define MAX_PLUGIN_SIZE 2048  // 2KB per slot
#define PLUGIN_SLOT_COUNT 4

typedef enum {
    PLUGIN_STATE_EMPTY = 0,
    PLUGIN_STATE_LOADING = 1,
    PLUGIN_STATE_READY = 2,
    PLUGIN_STATE_ERROR = 3
} plugin_state_t;

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t size;
    uint32_t entry;
    uint32_t exports;
    uint32_t code_size;
    uint32_t data_size;
    uint32_t checksum;
} __attribute__((packed)) plugin_header_t;

// Function declarations (to be implemented in host)
extern int32_t plugin_load(const uint8_t* data, size_t size, uint8_t slot);
extern int32_t plugin_unload(uint8_t slot);
extern plugin_state_t plugin_get_state(uint8_t slot);
extern int32_t plugin_validate_header(const plugin_header_t* header);
extern uint32_t plugin_calculate_checksum(const uint8_t* data, size_t size);
extern void plugin_system_reset(void);  // Reset all slots for testing

// Helper function to create valid test plugin data
void create_test_plugin(uint8_t* buffer, size_t size) {
    plugin_header_t* header = (plugin_header_t*)buffer;

    header->magic = PLUGIN_MAGIC;
    header->version = PLUGIN_VERSION;
    header->size = (uint32_t)size;
    header->entry = sizeof(plugin_header_t);
    header->exports = sizeof(plugin_header_t) + 64;  // After code
    header->code_size = 64;
    header->data_size = size - sizeof(plugin_header_t) - 64 - 32;  // Rest minus export table

    // Fill code section with test pattern
    for (size_t i = sizeof(plugin_header_t); i < sizeof(plugin_header_t) + 64; i++) {
        buffer[i] = 0x90;  // NOP instruction
    }

    // Fill data section with test pattern
    for (size_t i = sizeof(plugin_header_t) + 64; i < size - 4; i++) {
        buffer[i] = i & 0xFF;
    }

    // Calculate and set checksum
    header->checksum = plugin_calculate_checksum(buffer, size);
}

// Test: Load valid plugin into empty slot
int test_load_valid_plugin(void) {
    plugin_system_reset();

    uint8_t plugin_data[512];
    create_test_plugin(plugin_data, sizeof(plugin_data));

    int32_t result = plugin_load(plugin_data, sizeof(plugin_data), 0);
    TEST_ASSERT(result == 0);  // Success

    plugin_state_t state = plugin_get_state(0);
    TEST_ASSERT(state == PLUGIN_STATE_READY);

    return TEST_PASS;
}

// Test: Load multiple plugins into different slots
int test_load_multiple_plugins(void) {
    plugin_system_reset();

    uint8_t plugin_data1[512];
    uint8_t plugin_data2[768];
    uint8_t plugin_data3[1024];

    create_test_plugin(plugin_data1, sizeof(plugin_data1));
    create_test_plugin(plugin_data2, sizeof(plugin_data2));
    create_test_plugin(plugin_data3, sizeof(plugin_data3));

    // Load into different slots
    TEST_ASSERT(plugin_load(plugin_data1, sizeof(plugin_data1), 0) == 0);
    TEST_ASSERT(plugin_load(plugin_data2, sizeof(plugin_data2), 1) == 0);
    TEST_ASSERT(plugin_load(plugin_data3, sizeof(plugin_data3), 2) == 0);

    // Verify all are ready
    TEST_ASSERT(plugin_get_state(0) == PLUGIN_STATE_READY);
    TEST_ASSERT(plugin_get_state(1) == PLUGIN_STATE_READY);
    TEST_ASSERT(plugin_get_state(2) == PLUGIN_STATE_READY);
    TEST_ASSERT(plugin_get_state(3) == PLUGIN_STATE_EMPTY);

    return TEST_PASS;
}

// Test: Plugin slot management (4 slots max)
int test_plugin_slot_management(void) {
    plugin_system_reset();

    uint8_t plugin_data[512];
    create_test_plugin(plugin_data, sizeof(plugin_data));

    // Fill all 4 slots
    for (int slot = 0; slot < PLUGIN_SLOT_COUNT; slot++) {
        int32_t result = plugin_load(plugin_data, sizeof(plugin_data), slot);
        TEST_ASSERT(result == 0);
        TEST_ASSERT(plugin_get_state(slot) == PLUGIN_STATE_READY);
    }

    // Try to load into invalid slot (slot 4 doesn't exist)
    int32_t result = plugin_load(plugin_data, sizeof(plugin_data), 4);
    TEST_ASSERT(result != 0);  // Should fail

    // Try to overload existing slot
    result = plugin_load(plugin_data, sizeof(plugin_data), 0);
    TEST_ASSERT(result != 0);  // Should fail if slot occupied

    return TEST_PASS;
}

// Test: Loading oversized plugin should fail
int test_load_oversized_plugin(void) {
    plugin_system_reset();

    // Create plugin larger than 2KB
    uint8_t oversized_plugin[3000];
    plugin_header_t* header = (plugin_header_t*)oversized_plugin;

    header->magic = PLUGIN_MAGIC;
    header->version = PLUGIN_VERSION;
    header->size = sizeof(oversized_plugin);
    header->entry = sizeof(plugin_header_t);
    header->exports = sizeof(plugin_header_t) + 1000;
    header->code_size = 1000;
    header->data_size = sizeof(oversized_plugin) - sizeof(plugin_header_t) - 1000;
    header->checksum = plugin_calculate_checksum(oversized_plugin, sizeof(oversized_plugin));

    // Should fail due to size limit
    int32_t result = plugin_load(oversized_plugin, sizeof(oversized_plugin), 0);
    TEST_ASSERT(result != 0);

    // Slot should remain empty
    TEST_ASSERT(plugin_get_state(0) == PLUGIN_STATE_EMPTY);

    return TEST_PASS;
}

// Test: Unload plugin
int test_unload_plugin(void) {
    plugin_system_reset();

    uint8_t plugin_data[512];
    create_test_plugin(plugin_data, sizeof(plugin_data));

    // Load plugin
    TEST_ASSERT(plugin_load(plugin_data, sizeof(plugin_data), 0) == 0);
    TEST_ASSERT(plugin_get_state(0) == PLUGIN_STATE_READY);

    // Unload plugin
    int32_t result = plugin_unload(0);
    TEST_ASSERT(result == 0);
    TEST_ASSERT(plugin_get_state(0) == PLUGIN_STATE_EMPTY);

    // Try to unload empty slot
    result = plugin_unload(0);
    TEST_ASSERT(result != 0);  // Should fail

    // Try to unload invalid slot
    result = plugin_unload(10);
    TEST_ASSERT(result != 0);  // Should fail

    return TEST_PASS;
}

// Test: Reload plugin into same slot
int test_reload_plugin(void) {
    plugin_system_reset();

    uint8_t plugin_data1[512];
    uint8_t plugin_data2[768];

    create_test_plugin(plugin_data1, sizeof(plugin_data1));
    create_test_plugin(plugin_data2, sizeof(plugin_data2));

    // Load first plugin
    TEST_ASSERT(plugin_load(plugin_data1, sizeof(plugin_data1), 0) == 0);
    TEST_ASSERT(plugin_get_state(0) == PLUGIN_STATE_READY);

    // Unload first plugin
    TEST_ASSERT(plugin_unload(0) == 0);
    TEST_ASSERT(plugin_get_state(0) == PLUGIN_STATE_EMPTY);

    // Load different plugin into same slot
    TEST_ASSERT(plugin_load(plugin_data2, sizeof(plugin_data2), 0) == 0);
    TEST_ASSERT(plugin_get_state(0) == PLUGIN_STATE_READY);

    return TEST_PASS;
}

// Test: Load plugin with invalid header should fail
int test_load_invalid_header(void) {
    plugin_system_reset();

    uint8_t plugin_data[512];
    create_test_plugin(plugin_data, sizeof(plugin_data));

    // Corrupt magic number
    plugin_header_t* header = (plugin_header_t*)plugin_data;
    header->magic = 0xDEADBEEF;

    int32_t result = plugin_load(plugin_data, sizeof(plugin_data), 0);
    TEST_ASSERT(result != 0);  // Should fail
    TEST_ASSERT(plugin_get_state(0) == PLUGIN_STATE_EMPTY);

    return TEST_PASS;
}

// Test: Load plugin with corrupted checksum should fail
int test_load_corrupted_checksum(void) {
    plugin_system_reset();

    uint8_t plugin_data[512];
    create_test_plugin(plugin_data, sizeof(plugin_data));

    // Corrupt data after creating valid checksum
    plugin_data[100] ^= 0xFF;

    int32_t result = plugin_load(plugin_data, sizeof(plugin_data), 0);
    TEST_ASSERT(result != 0);  // Should fail due to checksum mismatch
    TEST_ASSERT(plugin_get_state(0) == PLUGIN_STATE_EMPTY);

    return TEST_PASS;
}

// Main test runner
int main(void) {
    int failed = 0;

    if (test_load_valid_plugin() != TEST_PASS) {
        failed++;
    }

    if (test_load_multiple_plugins() != TEST_PASS) {
        failed++;
    }

    if (test_plugin_slot_management() != TEST_PASS) {
        failed++;
    }

    if (test_load_oversized_plugin() != TEST_PASS) {
        failed++;
    }

    if (test_unload_plugin() != TEST_PASS) {
        failed++;
    }

    if (test_reload_plugin() != TEST_PASS) {
        failed++;
    }

    if (test_load_invalid_header() != TEST_PASS) {
        failed++;
    }

    if (test_load_corrupted_checksum() != TEST_PASS) {
        failed++;
    }

    return failed;
}