/**
 * Host Interface for Bare Metal Plugin System
 * Provides services and callbacks that plugins can use
 */

#include "../include/plugin_header.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// UART base address for QEMU virt machine (ARM)
#define UART0_BASE 0x09000000
#define UART_DR    (*(volatile uint32_t*)(UART0_BASE + 0x00))
#define UART_FR    (*(volatile uint32_t*)(UART0_BASE + 0x18))

// UART flags
#define UART_FR_TXFF 0x20  // Transmit FIFO full
#define UART_FR_BUSY 0x08  // UART busy

// System timer (bare metal - simple counter)
static volatile uint32_t system_tick_counter = 0;

// Static memory pool for plugin allocations (512B total)
#define HOST_MEMORY_POOL_SIZE 512
static uint8_t memory_pool[HOST_MEMORY_POOL_SIZE] __attribute__((aligned(8)));
static size_t memory_pool_offset = 0;
static bool memory_pool_initialized = false;

// Memory allocation tracking (simple free list)
#define MAX_ALLOCATIONS 16
typedef struct {
    void* ptr;
    size_t size;
    bool in_use;
} allocation_entry_t;

static allocation_entry_t allocations[MAX_ALLOCATIONS];

/**
 * Initialize memory pool
 */
static void host_memory_init(void) {
    if (memory_pool_initialized) {
        return;
    }

    // Clear memory pool
    for (size_t i = 0; i < HOST_MEMORY_POOL_SIZE; i++) {
        memory_pool[i] = 0;
    }

    // Clear allocation table
    for (int i = 0; i < MAX_ALLOCATIONS; i++) {
        allocations[i].ptr = NULL;
        allocations[i].size = 0;
        allocations[i].in_use = false;
    }

    memory_pool_offset = 0;
    memory_pool_initialized = true;
}




/**
 * Write a character to UART
 */
static void uart_putc(char c) {
    // Wait for transmit FIFO to have space
    while (UART_FR & UART_FR_TXFF) {
        // Wait
    }
    UART_DR = c;

    // Wait for transmission to complete
    while (UART_FR & UART_FR_BUSY) {
        // Wait
    }
}

/**
 * Write a string to UART
 */
static void uart_puts(const char* str) {
    if (str == NULL) {
        return;
    }

    while (*str) {
        uart_putc(*str);
        str++;
    }
}

/**
 * Convert integer to string (no standard library)
 */
static void int_to_string(uint32_t value, char* buffer, size_t buffer_size) {
    if (buffer == NULL || buffer_size < 2) {
        return;
    }

    if (value == 0) {
        buffer[0] = '0';
        buffer[1] = '\0';
        return;
    }

    char temp[16];
    int temp_index = 0;

    // Extract digits in reverse order
    while (value > 0 && temp_index < 15) {
        temp[temp_index] = '0' + (value % 10);
        value /= 10;
        temp_index++;
    }

    // Copy to output buffer in correct order
    int output_index = 0;
    for (int i = temp_index - 1; i >= 0 && output_index < (int)buffer_size - 1; i--) {
        buffer[output_index] = temp[i];
        output_index++;
    }
    buffer[output_index] = '\0';
}


/**
 * Host logging function - accessible to plugins
 * @param msg Message string to log
 */
void host_log(const char* msg) {
    if (msg == NULL) {
        uart_puts("[HOST] <null message>\n");
        return;
    }

    uart_puts("[HOST] ");
    uart_puts(msg);
    uart_puts("\n");
}

/**
 * Get system tick counter - accessible to plugins
 * @return Current tick count
 */
uint32_t host_get_tick(void) {
    return system_tick_counter;
}

/**
 * Increment system tick (called by timer interrupt or main loop)
 */
void host_tick_increment(void) {
    system_tick_counter++;
}

/**
 * Get system uptime in milliseconds (assuming 1ms tick)
 * @return Uptime in milliseconds
 */
uint32_t host_get_uptime_ms(void) {
    return system_tick_counter;
}

/**
 * Simple memory allocator for plugins - accessible to plugins
 * @param size Number of bytes to allocate
 * @return Pointer to allocated memory, or NULL on failure
 */
void* host_malloc(size_t size) {
    host_memory_init();

    if (size == 0 || size > HOST_MEMORY_POOL_SIZE) {
        host_log("malloc: Invalid size");
        return NULL;
    }

    // Align size to 8-byte boundary
    size = (size + 7) & ~7;

    // Simple linear allocator
    if (memory_pool_offset + size > HOST_MEMORY_POOL_SIZE) {
        host_log("malloc: Out of memory");
        return NULL;
    }

    // Find free allocation entry
    int entry_index = -1;
    for (int i = 0; i < MAX_ALLOCATIONS; i++) {
        if (!allocations[i].in_use) {
            entry_index = i;
            break;
        }
    }

    if (entry_index < 0) {
        host_log("malloc: Too many allocations");
        return NULL;
    }

    // Allocate memory
    void* ptr = &memory_pool[memory_pool_offset];
    memory_pool_offset += size;

    // Record allocation
    allocations[entry_index].ptr = ptr;
    allocations[entry_index].size = size;
    allocations[entry_index].in_use = true;

    return ptr;
}

/**
 * Free memory allocated by host_malloc - accessible to plugins
 * @param ptr Pointer to memory to free
 */
void host_free(void* ptr) {
    if (ptr == NULL) {
        return;
    }

    // Find allocation entry
    for (int i = 0; i < MAX_ALLOCATIONS; i++) {
        if (allocations[i].in_use && allocations[i].ptr == ptr) {
            allocations[i].in_use = false;
            allocations[i].ptr = NULL;
            allocations[i].size = 0;
            return;
        }
    }

    host_log("free: Invalid pointer");
}

/**
 * Get available memory - accessible to plugins
 * @return Number of bytes available for allocation
 */
size_t host_get_free_memory(void) {
    host_memory_init();
    return HOST_MEMORY_POOL_SIZE - memory_pool_offset;
}

/**
 * Debug: Print memory usage statistics
 */
void host_print_memory_stats(void) {
    char buffer[32];

    uart_puts("[HOST] Memory Stats:\n");

    // Total pool size
    uart_puts("  Pool size: ");
    int_to_string(HOST_MEMORY_POOL_SIZE, buffer, sizeof(buffer));
    uart_puts(buffer);
    uart_puts(" bytes\n");

    // Used memory
    uart_puts("  Used: ");
    int_to_string(memory_pool_offset, buffer, sizeof(buffer));
    uart_puts(buffer);
    uart_puts(" bytes\n");

    // Free memory
    uart_puts("  Free: ");
    int_to_string(HOST_MEMORY_POOL_SIZE - memory_pool_offset, buffer, sizeof(buffer));
    uart_puts(buffer);
    uart_puts(" bytes\n");

    // Active allocations
    int active_count = 0;
    for (int i = 0; i < MAX_ALLOCATIONS; i++) {
        if (allocations[i].in_use) {
            active_count++;
        }
    }
    uart_puts("  Active allocations: ");
    int_to_string(active_count, buffer, sizeof(buffer));
    uart_puts(buffer);
    uart_puts("\n");
}

/**
 * Memory copy function for host use
 */
void host_memcpy(void* dest, const void* src, size_t n) {
    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;

    for (size_t i = 0; i < n; i++) {
        d[i] = s[i];
    }
}

/**
 * Memory set function for host use
 */
void host_memset(void* ptr, int value, size_t n) {
    uint8_t* p = (uint8_t*)ptr;
    uint8_t val = (uint8_t)value;

    for (size_t i = 0; i < n; i++) {
        p[i] = val;
    }
}

/**
 * Simple delay function (busy wait)
 * @param ms Milliseconds to delay
 */
void host_delay_ms(uint32_t ms) {
    uint32_t start_tick = system_tick_counter;
    while ((system_tick_counter - start_tick) < ms) {
        // Busy wait
    }
}

/**
 * Check if a pointer is within plugin memory space
 * @param ptr Pointer to check
 * @return true if valid plugin pointer, false otherwise
 */
bool host_is_valid_plugin_ptr(const void* ptr) {
    if (ptr == NULL) {
        return false;
    }

    // Check if pointer is within memory pool
    uintptr_t addr = (uintptr_t)ptr;
    uintptr_t pool_start = (uintptr_t)memory_pool;
    uintptr_t pool_end = pool_start + HOST_MEMORY_POOL_SIZE;

    return (addr >= pool_start && addr < pool_end);
}

/**
 * Safe string copy with bounds checking
 * @param dest Destination buffer
 * @param src Source string
 * @param dest_size Size of destination buffer
 * @return Number of characters copied (excluding null terminator)
 */
size_t host_safe_strcpy(char* dest, const char* src, size_t dest_size) {
    if (dest == NULL || src == NULL || dest_size == 0) {
        return 0;
    }

    size_t i = 0;
    while (i < dest_size - 1 && src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';

    return i;
}

/**
 * Initialize host interface system
 */
void host_interface_init(void) {
    host_memory_init();
    system_tick_counter = 0;

    host_log("Host interface initialized");
}

/**
 * QEMU system shutdown using semihosting
 */
void host_qemu_shutdown(void) {
    host_log("Initiating QEMU shutdown...");

    // ARM semihosting SYS_EXIT call
    // SYS_EXIT (0x18) with exit code 0
    __asm__ volatile (
        "mov x0, #0x18\n"           // SYS_EXIT semihosting call
        "mov x1, #0\n"              // Exit code 0 (success)
        "hlt #0xf000\n"             // ARM64 semihosting breakpoint
        :
        :
        : "x0", "x1"
    );
}

/**
 * Shutdown host interface system
 */
void host_interface_shutdown(void) {
    // Free all remaining allocations
    for (int i = 0; i < MAX_ALLOCATIONS; i++) {
        if (allocations[i].in_use) {
            allocations[i].in_use = false;
            allocations[i].ptr = NULL;
            allocations[i].size = 0;
        }
    }

    memory_pool_offset = 0;
    host_log("Host interface shutdown");

    // Shutdown QEMU
    host_qemu_shutdown();
}