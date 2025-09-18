/**
 * Main Host Application for Bare Metal Plugin System
 * ARM AArch64 bare metal entry point and test harness
 */

#include "../include/plugin_header.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// External function declarations
extern void host_interface_init(void);
extern void host_interface_shutdown(void);
extern void host_log(const char* msg);
extern uint32_t host_get_tick(void);
extern void host_tick_increment(void);
extern void host_print_memory_stats(void);
extern void host_delay_ms(uint32_t ms);

extern void plugin_registry_init(void);
extern int32_t plugin_load(const uint8_t* plugin_data, size_t size, int8_t slot_id);
extern int32_t plugin_initialize(uint8_t slot_id);
extern int32_t plugin_unload(uint8_t slot_id);
extern int32_t plugin_execute(uint8_t slot_id, uint32_t cmd, const uint8_t* input, uint8_t* output);
extern uint8_t plugin_get_state(uint8_t slot_id);
extern int32_t plugin_get_info(uint8_t slot_id, char* info);

// System configuration
#define MAIN_LOOP_DELAY_MS 1000
#define TEST_ITERATIONS 3

// Mock plugin binary for testing (minimal valid plugin)
static const uint8_t mock_plugin_data[] = {
    // Plugin header (32 bytes)
    0x46, 0x47, 0x4C, 0x50,  // Magic: "PLGF" (little-endian)
    0x01, 0x00,              // Version: 1
    0x00, 0x00,              // Flags: 0
    0x80, 0x00, 0x00, 0x00,  // Size: 128 bytes
    0x20, 0x00, 0x00, 0x00,  // Code offset: 32
    0x40, 0x00, 0x00, 0x00,  // Code size: 64 bytes
    0x60, 0x00, 0x00, 0x00,  // Data offset: 96
    0x20, 0x00, 0x00, 0x00,  // Data size: 32 bytes
    0x12, 0x34, 0x56, 0x78,  // Checksum (placeholder)

    // Plugin code section (64 bytes) - ARM64 NOP instructions
    0x1f, 0x20, 0x03, 0xd5,  // nop
    0x1f, 0x20, 0x03, 0xd5,  // nop
    0x00, 0x00, 0x80, 0x52,  // mov w0, #0 (return 0)
    0xc0, 0x03, 0x5f, 0xd6,  // ret
    // Padding to 64 bytes
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

    // Plugin data section (32 bytes)
    0x48, 0x65, 0x6C, 0x6C, 0x6F, 0x00, 0x00, 0x00,  // "Hello"
    0x50, 0x6C, 0x75, 0x67, 0x69, 0x6E, 0x00, 0x00,  // "Plugin"
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// Test data buffers
static uint8_t test_input[32];
static uint8_t test_output[32];

/**
 * Initialize test data
 */
static void init_test_data(void) {
    // Initialize input buffer
    for (int i = 0; i < 32; i++) {
        test_input[i] = i & 0xFF;
    }

    // Clear output buffer
    for (int i = 0; i < 32; i++) {
        test_output[i] = 0;
    }
}

/**
 * Run plugin system tests
 */
static void run_plugin_tests(void) {
    host_log("Starting plugin system tests...");

    int32_t result;
    char info_buffer[32];

    // Test 1: Load mock plugin
    host_log("Test 1: Loading mock plugin");
    result = plugin_load(mock_plugin_data, sizeof(mock_plugin_data), 0);
    if (result >= 0) {
        host_log("Plugin loaded successfully in slot 0");
    } else {
        host_log("Plugin load failed");
        return;
    }

    // Test 2: Check plugin state
    host_log("Test 2: Checking plugin state");
    uint8_t state = plugin_get_state(0);
    if (state == PLUGIN_STATE_LOADED) {
        host_log("Plugin state: LOADED");
    } else {
        host_log("Unexpected plugin state");
    }

    // Test 3: Get plugin info
    host_log("Test 3: Getting plugin info");
    result = plugin_get_info(0, info_buffer);
    if (result == 0) {
        host_log("Plugin info: ");
        host_log(info_buffer);
    }

    // Test 4: Initialize plugin
    host_log("Test 4: Initializing plugin");
    result = plugin_initialize(0);
    if (result == 0) {
        host_log("Plugin initialized successfully");
    } else {
        host_log("Plugin initialization failed");
    }

    // Test 5: Check state after initialization
    state = plugin_get_state(0);
    if (state == PLUGIN_STATE_ACTIVE) {
        host_log("Plugin state: ACTIVE");
    } else {
        host_log("Plugin not active after initialization");
    }

    // Test 6: Execute plugin function
    host_log("Test 5: Executing plugin function");
    result = plugin_execute(0, 1, test_input, test_output);
    if (result == 0) {
        host_log("Plugin execution completed");
    } else {
        host_log("Plugin execution failed");
    }

    // Test 7: Test multiple slots
    host_log("Test 6: Testing multiple slots");
    for (int slot = 1; slot < 4; slot++) {
        result = plugin_get_info(slot, info_buffer);
        if (result == 0) {
            host_log(info_buffer);
        }
    }

    // Test 8: Unload plugin
    host_log("Test 7: Unloading plugin");
    result = plugin_unload(0);
    if (result == 0) {
        host_log("Plugin unloaded successfully");
    } else {
        host_log("Plugin unload failed");
    }

    // Verify plugin is unloaded
    state = plugin_get_state(0);
    if (state == PLUGIN_STATE_EMPTY) {
        host_log("Plugin state: EMPTY (unloaded)");
    }

    host_log("Plugin system tests completed");
}

/**
 * Print system banner
 */
static void print_banner(void) {
    host_log("====================================");
    host_log("  Bare Metal Plugin System v1.0    ");
    host_log("  ARM AArch64 - QEMU virt platform  ");
    host_log("====================================");
}

/**
 * Print system information
 */
static void print_system_info(void) {
    host_log("System Information:");
    host_log("  Target: aarch64-unknown-none");
    host_log("  Max plugins: 4 slots");
    host_log("  Plugin size: 2KB per slot");
    host_log("  Total plugin memory: 8KB");

    host_print_memory_stats();
}

/**
 * Main application loop
 */
static void main_loop(void) {
    int iteration = 0;

    host_log("Entering main loop...");

    while (iteration < TEST_ITERATIONS) {
        char msg[64];

        // Simple integer to string conversion for iteration count
        msg[0] = 'M'; msg[1] = 'a'; msg[2] = 'i'; msg[3] = 'n';
        msg[4] = ' '; msg[5] = 'l'; msg[6] = 'o'; msg[7] = 'o';
        msg[8] = 'p'; msg[9] = ' '; msg[10] = 'i'; msg[11] = 't';
        msg[12] = 'e'; msg[13] = 'r'; msg[14] = 'a'; msg[15] = 't';
        msg[16] = 'i'; msg[17] = 'o'; msg[18] = 'n'; msg[19] = ' ';
        msg[20] = '0' + iteration; msg[21] = '\0';

        host_log(msg);

        // Increment system tick manually (in real system would be timer interrupt)
        for (int i = 0; i < MAIN_LOOP_DELAY_MS; i++) {
            host_tick_increment();
            // Simple delay loop (not accurate timing)
            for (volatile int j = 0; j < 1000; j++) {
                // Busy wait
            }
        }

        iteration++;
    }

    host_log("Main loop completed");
}

/**
 * System initialization
 */
static void system_init(void) {
    // Initialize host interface
    host_interface_init();

    // Initialize plugin registry
    plugin_registry_init();

    // Initialize test data
    init_test_data();

    host_log("System initialization completed");
}

/**
 * System shutdown
 */
static void system_shutdown(void) {
    // Unload all plugins
    for (int slot = 0; slot < 4; slot++) {
        if (plugin_get_state(slot) != PLUGIN_STATE_EMPTY) {
            plugin_unload(slot);
        }
    }

    // Shutdown host interface
    host_interface_shutdown();

    host_log("System shutdown completed");
}

/**
 * Bare metal entry point
 * This would typically be called from boot.S after basic CPU setup
 */
void _start(void) {
    // System initialization
    system_init();

    // Print banner and system info
    print_banner();
    print_system_info();

    // Run plugin system tests
    run_plugin_tests();

    // Run main application loop
    main_loop();

    // System shutdown
    system_shutdown();

    // Halt system (in real bare metal, might loop forever or power down)
    host_log("System halted");

    while (1) {
        // Infinite loop - system halted
        for (volatile int i = 0; i < 10000; i++) {
            // Keep CPU busy to prevent QEMU exit
        }
    }
}

/**
 * Alternative main function for hosted environments
 * Can be used for development and testing
 */
int main(void) {
    _start();
    return 0; // Never reached
}

/**
 * Emergency fault handler
 */
void fault_handler(void) {
    host_log("FAULT: System fault detected!");
    host_log("System will halt");

    while (1) {
        // Halt on fault
    }
}

/**
 * Stack overflow detection (if enabled)
 */
void stack_overflow_handler(void) {
    host_log("FAULT: Stack overflow detected!");
    fault_handler();
}

/**
 * Memory protection fault handler
 */
void memory_fault_handler(void) {
    host_log("FAULT: Memory access violation!");
    fault_handler();
}