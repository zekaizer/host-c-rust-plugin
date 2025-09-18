#include <stdint.h>
#include <stdbool.h>
#include <string.h>

// Test framework minimal implementation
#define TEST_ASSERT(cond) if (!(cond)) return -1
#define TEST_PASS 0
#define TEST_FAIL -1

// Plugin header structure (from contract)
#define PLUGIN_MAGIC 0x504C4746  // "PLGF"
#define PLUGIN_VERSION 1
#define HEADER_SIZE 32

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

// Function declarations (to be implemented in host)
extern bool validate_plugin_header(const PluginHeader* header);
extern uint32_t calculate_crc32(const void* data, size_t len);
extern bool verify_plugin_checksum(const void* plugin, size_t size);

// Test: Valid header should pass validation
int test_valid_header(void) {
    PluginHeader header = {
        .magic = PLUGIN_MAGIC,
        .version = PLUGIN_VERSION,
        .flags = 0,
        .size = 256,
        .code_offset = HEADER_SIZE,
        .code_size = 128,
        .data_offset = HEADER_SIZE + 128,
        .data_size = 96,
        .checksum = 0x12345678
    };

    TEST_ASSERT(validate_plugin_header(&header) == true);
    return TEST_PASS;
}

// Test: Invalid magic should fail
int test_invalid_magic(void) {
    PluginHeader header = {
        .magic = 0xDEADBEEF,  // Wrong magic
        .version = PLUGIN_VERSION,
        .flags = 0,
        .size = 256,
        .code_offset = HEADER_SIZE,
        .code_size = 128,
        .data_offset = HEADER_SIZE + 128,
        .data_size = 96,
        .checksum = 0x12345678
    };

    TEST_ASSERT(validate_plugin_header(&header) == false);
    return TEST_PASS;
}

// Test: Invalid version should fail
int test_invalid_version(void) {
    PluginHeader header = {
        .magic = PLUGIN_MAGIC,
        .version = 999,  // Unsupported version
        .flags = 0,
        .size = 256,
        .code_offset = HEADER_SIZE,
        .code_size = 128,
        .data_offset = HEADER_SIZE + 128,
        .data_size = 96,
        .checksum = 0x12345678
    };

    TEST_ASSERT(validate_plugin_header(&header) == false);
    return TEST_PASS;
}

// Test: Size exceeding 2KB should fail
int test_size_limit(void) {
    PluginHeader header = {
        .magic = PLUGIN_MAGIC,
        .version = PLUGIN_VERSION,
        .flags = 0,
        .size = 3000,  // > 2048 bytes
        .code_offset = HEADER_SIZE,
        .code_size = 2000,
        .data_offset = HEADER_SIZE + 2000,
        .data_size = 968,
        .checksum = 0x12345678
    };

    TEST_ASSERT(validate_plugin_header(&header) == false);
    return TEST_PASS;
}

// Test: Misaligned offsets should fail
int test_misaligned_offsets(void) {
    PluginHeader header = {
        .magic = PLUGIN_MAGIC,
        .version = PLUGIN_VERSION,
        .flags = 0,
        .size = 256,
        .code_offset = 33,  // Not aligned to header size
        .code_size = 128,
        .data_offset = HEADER_SIZE + 128,
        .data_size = 96,
        .checksum = 0x12345678
    };

    TEST_ASSERT(validate_plugin_header(&header) == false);
    return TEST_PASS;
}

// Test: Checksum verification
int test_checksum_verification(void) {
    uint8_t plugin_data[256] = {0};
    PluginHeader* header = (PluginHeader*)plugin_data;

    header->magic = PLUGIN_MAGIC;
    header->version = PLUGIN_VERSION;
    header->flags = 0;
    header->size = 256;
    header->code_offset = HEADER_SIZE;
    header->code_size = 128;
    header->data_offset = HEADER_SIZE + 128;
    header->data_size = 96;

    // Fill with test pattern
    for (int i = HEADER_SIZE; i < 256; i++) {
        plugin_data[i] = i & 0xFF;
    }

    // Calculate correct checksum
    uint32_t checksum = calculate_crc32(plugin_data, 28);  // Header without checksum
    checksum = calculate_crc32(plugin_data + HEADER_SIZE, 224);  // Code + data
    header->checksum = checksum;

    TEST_ASSERT(verify_plugin_checksum(plugin_data, 256) == true);

    // Corrupt data
    plugin_data[100] ^= 0xFF;
    TEST_ASSERT(verify_plugin_checksum(plugin_data, 256) == false);

    return TEST_PASS;
}

// Main test runner
int main(void) {
    int failed = 0;

    if (test_valid_header() != TEST_PASS) {
        failed++;
    }

    if (test_invalid_magic() != TEST_PASS) {
        failed++;
    }

    if (test_invalid_version() != TEST_PASS) {
        failed++;
    }

    if (test_size_limit() != TEST_PASS) {
        failed++;
    }

    if (test_misaligned_offsets() != TEST_PASS) {
        failed++;
    }

    if (test_checksum_verification() != TEST_PASS) {
        failed++;
    }

    return failed;
}