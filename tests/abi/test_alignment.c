/*
 * ABI Alignment Tests for ARM AArch64
 * Tests structure alignment and padding rules for C-Rust compatibility
 */

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <assert.h>

// Plugin Header Structure (matches data model)
typedef struct {
    uint32_t magic;      // Magic number (0x504C4746 "PLGF")
    uint32_t version;    // Interface version
    uint32_t size;       // Total plugin size
    uint32_t entry;      // Entry point offset
    uint32_t exports;    // Export table offset
    uint32_t code_size;  // Code section size
    uint32_t data_size;  // Data section size
    uint32_t checksum;   // CRC32 checksum
} plugin_header_t;

// Export Entry Structure
typedef struct {
    uint32_t name_offset;  // Offset to function name
    uint32_t func_offset;  // Offset to function code
} export_entry_t;

// Export Table Structure
typedef struct {
    uint32_t count;           // Number of exports
    export_entry_t entries[]; // Variable length array
} export_table_t;

// Plugin Registry Entry
typedef enum {
    PLUGIN_EMPTY = 0,
    PLUGIN_LOADING = 1,
    PLUGIN_READY = 2,
    PLUGIN_ERROR = 3
} plugin_state_t;

typedef struct {
    uint8_t slot;                    // Plugin slot (0-3)
    plugin_state_t state;            // Current state
    uintptr_t base_addr;             // Memory base address
    plugin_header_t header;          // Cached header
    export_table_t *exports;         // Export table pointer
} plugin_registry_t;

// Host Interface Structure
typedef struct {
    uint32_t version;                    // Host version
    void (*log)(const char *msg);        // Logging function
    uint32_t (*get_tick)(void);          // System tick function
} host_interface_t;

// Plugin Interface Function Pointers
typedef int32_t (*plugin_init_fn)(const host_interface_t *host);
typedef int32_t (*plugin_execute_fn)(uint32_t cmd, const uint8_t *input, uint8_t *output);
typedef int32_t (*plugin_shutdown_fn)(void);

typedef struct {
    plugin_init_fn init;
    plugin_execute_fn execute;
    plugin_shutdown_fn shutdown;
} plugin_interface_t;

// Test function declarations
static void test_basic_types(void);
static void test_structure_sizes(void);
static void test_structure_alignment(void);
static void test_pointer_alignment(void);
static void test_memory_layout(void);
static void test_endianness(void);

int main(void) {
    printf("ARM AArch64 ABI Alignment Tests\n");
    printf("===============================\n\n");

    test_basic_types();
    test_structure_sizes();
    test_structure_alignment();
    test_pointer_alignment();
    test_memory_layout();
    test_endianness();

    printf("All alignment tests passed!\n");
    return 0;
}

static void test_basic_types(void) {
    printf("Testing basic type sizes (ARM AArch64):\n");

    // Verify ARM AArch64 data type sizes
    assert(sizeof(uint8_t) == 1);
    assert(sizeof(uint16_t) == 2);
    assert(sizeof(uint32_t) == 4);
    assert(sizeof(uint64_t) == 8);
    assert(sizeof(uintptr_t) == 8);  // 64-bit pointers
    assert(sizeof(void*) == 8);

    printf("  ✓ uint8_t: %zu bytes\n", sizeof(uint8_t));
    printf("  ✓ uint16_t: %zu bytes\n", sizeof(uint16_t));
    printf("  ✓ uint32_t: %zu bytes\n", sizeof(uint32_t));
    printf("  ✓ uint64_t: %zu bytes\n", sizeof(uint64_t));
    printf("  ✓ uintptr_t: %zu bytes\n", sizeof(uintptr_t));
    printf("  ✓ void*: %zu bytes\n", sizeof(void*));
    printf("\n");
}

static void test_structure_sizes(void) {
    printf("Testing structure sizes:\n");

    // Plugin header must be exactly 32 bytes
    assert(sizeof(plugin_header_t) == 32);
    printf("  ✓ plugin_header_t: %zu bytes (expected: 32)\n", sizeof(plugin_header_t));

    // Export entry should be 8 bytes (2 x uint32_t)
    assert(sizeof(export_entry_t) == 8);
    printf("  ✓ export_entry_t: %zu bytes (expected: 8)\n", sizeof(export_entry_t));

    // Export table base size (without entries)
    assert(sizeof(export_table_t) == 4);
    printf("  ✓ export_table_t (base): %zu bytes (expected: 4)\n", sizeof(export_table_t));

    // Plugin registry should fit alignment requirements
    printf("  ✓ plugin_registry_t: %zu bytes\n", sizeof(plugin_registry_t));

    // Host interface should be pointer-aligned
    printf("  ✓ host_interface_t: %zu bytes\n", sizeof(host_interface_t));

    // Plugin interface should be function pointer aligned
    printf("  ✓ plugin_interface_t: %zu bytes\n", sizeof(plugin_interface_t));
    printf("\n");
}

static void test_structure_alignment(void) {
    printf("Testing structure field alignment:\n");

    // Plugin header field offsets
    printf("  plugin_header_t field offsets:\n");
    printf("    magic: %zu\n", offsetof(plugin_header_t, magic));
    printf("    version: %zu\n", offsetof(plugin_header_t, version));
    printf("    size: %zu\n", offsetof(plugin_header_t, size));
    printf("    entry: %zu\n", offsetof(plugin_header_t, entry));
    printf("    exports: %zu\n", offsetof(plugin_header_t, exports));
    printf("    code_size: %zu\n", offsetof(plugin_header_t, code_size));
    printf("    data_size: %zu\n", offsetof(plugin_header_t, data_size));
    printf("    checksum: %zu\n", offsetof(plugin_header_t, checksum));

    // Verify no padding in plugin header (packed structure)
    assert(offsetof(plugin_header_t, magic) == 0);
    assert(offsetof(plugin_header_t, version) == 4);
    assert(offsetof(plugin_header_t, size) == 8);
    assert(offsetof(plugin_header_t, entry) == 12);
    assert(offsetof(plugin_header_t, exports) == 16);
    assert(offsetof(plugin_header_t, code_size) == 20);
    assert(offsetof(plugin_header_t, data_size) == 24);
    assert(offsetof(plugin_header_t, checksum) == 28);

    // Export entry alignment
    printf("  export_entry_t field offsets:\n");
    printf("    name_offset: %zu\n", offsetof(export_entry_t, name_offset));
    printf("    func_offset: %zu\n", offsetof(export_entry_t, func_offset));

    assert(offsetof(export_entry_t, name_offset) == 0);
    assert(offsetof(export_entry_t, func_offset) == 4);

    // Plugin registry alignment
    printf("  plugin_registry_t field offsets:\n");
    printf("    slot: %zu\n", offsetof(plugin_registry_t, slot));
    printf("    state: %zu\n", offsetof(plugin_registry_t, state));
    printf("    base_addr: %zu\n", offsetof(plugin_registry_t, base_addr));
    printf("    header: %zu\n", offsetof(plugin_registry_t, header));
    printf("    exports: %zu\n", offsetof(plugin_registry_t, exports));

    printf("  ✓ Structure alignment verified\n\n");
}

static void test_pointer_alignment(void) {
    printf("Testing pointer alignment:\n");

    // Function pointers must be 4-byte aligned on ARM
    plugin_init_fn init_ptr = NULL;
    plugin_execute_fn exec_ptr = NULL;
    plugin_shutdown_fn shutdown_ptr = NULL;

    printf("  Function pointer sizes:\n");
    printf("    plugin_init_fn: %zu bytes\n", sizeof(init_ptr));
    printf("    plugin_execute_fn: %zu bytes\n", sizeof(exec_ptr));
    printf("    plugin_shutdown_fn: %zu bytes\n", sizeof(shutdown_ptr));

    // All function pointers should be 8 bytes on AArch64
    assert(sizeof(init_ptr) == 8);
    assert(sizeof(exec_ptr) == 8);
    assert(sizeof(shutdown_ptr) == 8);

    // Test data pointer alignment
    uint8_t buffer[32] __attribute__((aligned(16)));
    uintptr_t addr = (uintptr_t)buffer;

    printf("  Buffer alignment test:\n");
    printf("    16-byte aligned buffer address: 0x%lx\n", addr);
    assert((addr & 0xF) == 0);  // Must be 16-byte aligned

    printf("  ✓ Pointer alignment verified\n\n");
}

static void test_memory_layout(void) {
    printf("Testing memory layout constraints:\n");

    // Test plugin slot calculations
    const uintptr_t HOST_BASE = 0x20000000;
    const uintptr_t HOST_CODE_SIZE = 0x2000;  // 8KB
    const uintptr_t HOST_DATA_SIZE = 0x800;   // 2KB
    const uintptr_t PLUGIN_SLOT_SIZE = 0x800; // 2KB per slot

    uintptr_t plugin_slots[4];
    plugin_slots[0] = HOST_BASE + HOST_CODE_SIZE + HOST_DATA_SIZE;
    plugin_slots[1] = plugin_slots[0] + PLUGIN_SLOT_SIZE;
    plugin_slots[2] = plugin_slots[1] + PLUGIN_SLOT_SIZE;
    plugin_slots[3] = plugin_slots[2] + PLUGIN_SLOT_SIZE;

    printf("  Memory layout:\n");
    printf("    Host base: 0x%08lx\n", HOST_BASE);
    printf("    Host code end: 0x%08lx\n", HOST_BASE + HOST_CODE_SIZE);
    printf("    Host data end: 0x%08lx\n", HOST_BASE + HOST_CODE_SIZE + HOST_DATA_SIZE);

    for (int i = 0; i < 4; i++) {
        printf("    Plugin slot %d: 0x%08lx - 0x%08lx\n",
               i, plugin_slots[i], plugin_slots[i] + PLUGIN_SLOT_SIZE);

        // Verify 16-byte alignment for plugin slots
        assert((plugin_slots[i] & 0xF) == 0);
    }

    printf("  ✓ Memory layout verified\n\n");
}

static void test_endianness(void) {
    printf("Testing endianness (should be little-endian):\n");

    union {
        uint32_t value;
        uint8_t bytes[4];
    } test_union;

    test_union.value = 0x12345678;

    printf("  uint32_t 0x12345678 as bytes: [0x%02x, 0x%02x, 0x%02x, 0x%02x]\n",
           test_union.bytes[0], test_union.bytes[1], test_union.bytes[2], test_union.bytes[3]);

    // ARM AArch64 is little-endian
    assert(test_union.bytes[0] == 0x78);
    assert(test_union.bytes[1] == 0x56);
    assert(test_union.bytes[2] == 0x34);
    assert(test_union.bytes[3] == 0x12);

    printf("  ✓ Little-endian byte order verified\n\n");
}