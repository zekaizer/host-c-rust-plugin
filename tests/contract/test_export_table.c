#include <stdint.h>
#include <stdbool.h>
#include <string.h>

// Test framework
#define TEST_ASSERT(cond) if (!(cond)) return -1
#define TEST_PASS 0
#define TEST_FAIL -1

// Export table structures
#define MAX_EXPORTS 16
#define MAX_NAME_LEN 32

typedef struct {
    char name[MAX_NAME_LEN];
    uint32_t offset;
    uint32_t size;
} ExportEntry;

typedef struct {
    uint32_t count;
    ExportEntry entries[MAX_EXPORTS];
} ExportTable;

// Function declarations (to be implemented)
extern bool parse_export_table(const void* plugin, size_t size, ExportTable* table);
extern void* find_export(const void* plugin, const char* name);
extern bool validate_export_offsets(const ExportTable* table, size_t plugin_size);

// Test: Parse valid export table
int test_parse_valid_exports(void) {
    // Mock plugin data with export table
    uint8_t plugin[512];
    ExportTable table;

    // Setup mock export data in plugin
    // Format: count(4) + [name(32) + offset(4) + size(4)] * count
    uint32_t* count_ptr = (uint32_t*)(plugin + 32);  // After header
    *count_ptr = 3;  // 3 exports

    struct {
        char name[32];
        uint32_t offset;
        uint32_t size;
    } *export_data = (void*)(plugin + 36);

    strcpy(export_data[0].name, "plugin_init");
    export_data[0].offset = 0x100;
    export_data[0].size = 64;

    strcpy(export_data[1].name, "plugin_process");
    export_data[1].offset = 0x140;
    export_data[1].size = 128;

    strcpy(export_data[2].name, "plugin_cleanup");
    export_data[2].offset = 0x1C0;
    export_data[2].size = 32;

    TEST_ASSERT(parse_export_table(plugin, 512, &table) == true);
    TEST_ASSERT(table.count == 3);
    TEST_ASSERT(strcmp(table.entries[0].name, "plugin_init") == 0);
    TEST_ASSERT(table.entries[0].offset == 0x100);
    TEST_ASSERT(table.entries[0].size == 64);

    return TEST_PASS;
}

// Test: Find export by name
int test_find_export(void) {
    uint8_t plugin[512];

    // Setup plugin with exports (simplified)
    // Assume parse_export_table has been called

    void* func = find_export(plugin, "plugin_init");
    TEST_ASSERT(func != NULL);
    TEST_ASSERT(func == (plugin + 0x100));

    func = find_export(plugin, "nonexistent");
    TEST_ASSERT(func == NULL);

    return TEST_PASS;
}

// Test: Validate export offsets
int test_validate_offsets(void) {
    ExportTable table = {
        .count = 2,
        .entries = {
            {"func1", 0x100, 64},
            {"func2", 0x140, 128}
        }
    };

    TEST_ASSERT(validate_export_offsets(&table, 512) == true);

    // Invalid offset (beyond plugin size)
    table.entries[1].offset = 0x500;
    TEST_ASSERT(validate_export_offsets(&table, 512) == false);

    return TEST_PASS;
}

// Test: Empty export table
int test_empty_export_table(void) {
    uint8_t plugin[256];
    ExportTable table;

    uint32_t* count_ptr = (uint32_t*)(plugin + 32);
    *count_ptr = 0;  // No exports

    TEST_ASSERT(parse_export_table(plugin, 256, &table) == true);
    TEST_ASSERT(table.count == 0);

    return TEST_PASS;
}

// Test: Too many exports
int test_too_many_exports(void) {
    uint8_t plugin[1024];
    ExportTable table;

    uint32_t* count_ptr = (uint32_t*)(plugin + 32);
    *count_ptr = MAX_EXPORTS + 1;  // Too many

    TEST_ASSERT(parse_export_table(plugin, 1024, &table) == false);

    return TEST_PASS;
}

// Test: Duplicate export names
int test_duplicate_names(void) {
    uint8_t plugin[512];
    ExportTable table;

    uint32_t* count_ptr = (uint32_t*)(plugin + 32);
    *count_ptr = 2;

    struct {
        char name[32];
        uint32_t offset;
        uint32_t size;
    } *export_data = (void*)(plugin + 36);

    strcpy(export_data[0].name, "plugin_init");
    export_data[0].offset = 0x100;
    export_data[0].size = 64;

    strcpy(export_data[1].name, "plugin_init");  // Duplicate!
    export_data[1].offset = 0x140;
    export_data[1].size = 64;

    TEST_ASSERT(parse_export_table(plugin, 512, &table) == false);

    return TEST_PASS;
}

// Main test runner
int main(void) {
    int failed = 0;

    if (test_parse_valid_exports() != TEST_PASS) {
        failed++;
    }

    if (test_find_export() != TEST_PASS) {
        failed++;
    }

    if (test_validate_offsets() != TEST_PASS) {
        failed++;
    }

    if (test_empty_export_table() != TEST_PASS) {
        failed++;
    }

    if (test_too_many_exports() != TEST_PASS) {
        failed++;
    }

    if (test_duplicate_names() != TEST_PASS) {
        failed++;
    }

    return failed;
}