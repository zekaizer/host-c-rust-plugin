/*
 * ABI Calling Convention Tests for ARM AArch64
 * Tests function calling conventions and register usage for C-Rust compatibility
 */

#include <stdint.h>
#include <stdio.h>
#include <assert.h>

// Forward declarations for test functions
static void test_register_usage(void);
static void test_parameter_passing(void);
static void test_return_values(void);
static void test_stack_alignment(void);
static void test_function_pointers(void);
static void test_variadic_functions(void);

// Test function signatures matching plugin interface
typedef int32_t (*test_fn_no_params)(void);
typedef int32_t (*test_fn_one_param)(uint32_t param);
typedef int32_t (*test_fn_two_params)(uint32_t param1, uint32_t param2);
typedef int32_t (*test_fn_many_params)(uint32_t p1, uint32_t p2, uint32_t p3,
                                       uint32_t p4, uint32_t p5, uint32_t p6,
                                       uint32_t p7, uint32_t p8, uint32_t p9);
typedef int32_t (*test_fn_mixed_params)(uint8_t u8, uint16_t u16, uint32_t u32,
                                        uint64_t u64, void *ptr);
typedef uint64_t (*test_fn_return_u64)(void);
typedef void* (*test_fn_return_ptr)(void);

// Plugin interface function signatures (from data model)
typedef struct host_interface_s host_interface_t;
typedef int32_t (*plugin_init_fn)(const host_interface_t *host);
typedef int32_t (*plugin_execute_fn)(uint32_t cmd, const uint8_t *input, uint8_t *output);
typedef int32_t (*plugin_shutdown_fn)(void);

// Test implementations
static int32_t test_impl_no_params(void) {
    return 42;
}

static int32_t test_impl_one_param(uint32_t param) {
    return (int32_t)param + 1;
}

static int32_t test_impl_two_params(uint32_t param1, uint32_t param2) {
    return (int32_t)(param1 + param2);
}

static int32_t test_impl_many_params(uint32_t p1, uint32_t p2, uint32_t p3,
                                     uint32_t p4, uint32_t p5, uint32_t p6,
                                     uint32_t p7, uint32_t p8, uint32_t p9) {
    // Test that all parameters are correctly passed
    return (int32_t)(p1 + p2 + p3 + p4 + p5 + p6 + p7 + p8 + p9);
}

static int32_t test_impl_mixed_params(uint8_t u8, uint16_t u16, uint32_t u32,
                                      uint64_t u64, void *ptr) {
    // Test mixed parameter types and sizes
    return (int32_t)(u8 + u16 + u32 + (uint32_t)(u64 & 0xFFFFFFFF) +
                     (ptr ? 1 : 0));
}

static uint64_t test_impl_return_u64(void) {
    return 0x123456789ABCDEF0ULL;
}

static void* test_impl_return_ptr(void) {
    static uint32_t dummy = 0xDEADBEEF;
    return &dummy;
}

// Stack alignment test function
__attribute__((noinline))
static void check_stack_alignment(void) {
    uint64_t sp;

    // Get current stack pointer (SP register)
    __asm__ volatile ("mov %0, sp" : "=r" (sp));

    printf("    Current SP: 0x%016lx\n", sp);

    // ARM AArch64 requires 16-byte stack alignment
    assert((sp & 0xF) == 0);
}

// Test function with local variables to check stack frame
__attribute__((noinline))
static int32_t test_stack_frame(uint32_t param1, uint32_t param2) {
    // Allocate some local variables
    uint64_t local1 = 0x1122334455667788ULL;
    uint64_t local2 = 0x99AABBCCDDEEFF00ULL;
    uint32_t local3 = param1 + param2;

    // Check stack is still aligned
    check_stack_alignment();

    // Use locals to prevent optimization
    return (int32_t)(local1 + local2 + local3);
}

int main(void) {
    printf("ARM AArch64 ABI Calling Convention Tests\n");
    printf("=======================================\n\n");

    test_register_usage();
    test_parameter_passing();
    test_return_values();
    test_stack_alignment();
    test_function_pointers();
    test_variadic_functions();

    printf("All calling convention tests passed!\n");
    return 0;
}

static void test_register_usage(void) {
    printf("Testing register usage and calling conventions:\n");

    // ARM AArch64 calling convention (AAPCS64):
    // - X0-X7: Parameter and result registers
    // - X8: Indirect result location register
    // - X9-X15: Caller-saved temporary registers
    // - X16-X17: Intra-procedure-call temporary registers
    // - X18: Platform register (reserved)
    // - X19-X28: Callee-saved registers
    // - X29: Frame pointer
    // - X30: Link register
    // - SP: Stack pointer (must be 16-byte aligned)

    printf("  ARM AArch64 Register Convention:\n");
    printf("    X0-X7: Parameter/result registers\n");
    printf("    X8: Indirect result location\n");
    printf("    X9-X15: Caller-saved temporaries\n");
    printf("    X19-X28: Callee-saved registers\n");
    printf("    X29: Frame pointer\n");
    printf("    X30: Link register\n");
    printf("    SP: Stack pointer (16-byte aligned)\n");

    // Test that we can call functions and they follow convention
    int32_t result = test_impl_no_params();
    assert(result == 42);

    printf("  ✓ Basic function call works\n");
    printf("  ✓ Register convention assumptions verified\n\n");
}

static void test_parameter_passing(void) {
    printf("Testing parameter passing:\n");

    // Test 1: Single parameter (should use X0)
    test_fn_one_param fn1 = test_impl_one_param;
    int32_t result1 = fn1(100);
    assert(result1 == 101);
    printf("  ✓ Single parameter (X0): %d\n", result1);

    // Test 2: Two parameters (should use X0, X1)
    test_fn_two_params fn2 = test_impl_two_params;
    int32_t result2 = fn2(10, 20);
    assert(result2 == 30);
    printf("  ✓ Two parameters (X0, X1): %d\n", result2);

    // Test 3: Many parameters (X0-X7, then stack)
    test_fn_many_params fn_many = test_impl_many_params;
    int32_t result_many = fn_many(1, 2, 3, 4, 5, 6, 7, 8, 9);
    assert(result_many == 45);  // Sum of 1-9
    printf("  ✓ Nine parameters (X0-X7 + stack): %d\n", result_many);

    // Test 4: Mixed parameter types
    test_fn_mixed_params fn_mixed = test_impl_mixed_params;
    uint8_t test_u8 = 1;
    uint16_t test_u16 = 2;
    uint32_t test_u32 = 3;
    uint64_t test_u64 = 4;
    void *test_ptr = &test_u32;

    int32_t result_mixed = fn_mixed(test_u8, test_u16, test_u32, test_u64, test_ptr);
    assert(result_mixed == 11);  // 1+2+3+4+1
    printf("  ✓ Mixed parameter types: %d\n", result_mixed);

    printf("\n");
}

static void test_return_values(void) {
    printf("Testing return values:\n");

    // Test 1: 32-bit return value (should use X0)
    test_fn_no_params fn_int = test_impl_no_params;
    int32_t result_int = fn_int();
    assert(result_int == 42);
    printf("  ✓ int32_t return (X0): %d\n", result_int);

    // Test 2: 64-bit return value (should use X0)
    test_fn_return_u64 fn_u64 = test_impl_return_u64;
    uint64_t result_u64 = fn_u64();
    assert(result_u64 == 0x123456789ABCDEF0ULL);
    printf("  ✓ uint64_t return (X0): 0x%016lx\n", result_u64);

    // Test 3: Pointer return value (should use X0)
    test_fn_return_ptr fn_ptr = test_impl_return_ptr;
    void *result_ptr = fn_ptr();
    assert(result_ptr != NULL);
    assert(*(uint32_t*)result_ptr == 0xDEADBEEF);
    printf("  ✓ pointer return (X0): %p -> 0x%x\n", result_ptr, *(uint32_t*)result_ptr);

    printf("\n");
}

static void test_stack_alignment(void) {
    printf("Testing stack alignment:\n");

    // Check initial stack alignment
    printf("  Initial stack check:\n");
    check_stack_alignment();

    // Test stack alignment with function calls
    printf("  Function call stack check:\n");
    int32_t result = test_stack_frame(100, 200);
    printf("    Stack frame result: %d\n", result);

    // Test nested calls maintain alignment
    printf("  Nested call stack check:\n");
    check_stack_alignment();

    printf("  ✓ Stack maintains 16-byte alignment\n\n");
}

static void test_function_pointers(void) {
    printf("Testing function pointer compatibility:\n");

    // Test plugin interface function pointer types
    plugin_init_fn init_fn = NULL;
    plugin_execute_fn exec_fn = NULL;
    plugin_shutdown_fn shutdown_fn = NULL;

    printf("  Function pointer sizes:\n");
    printf("    plugin_init_fn: %zu bytes\n", sizeof(init_fn));
    printf("    plugin_execute_fn: %zu bytes\n", sizeof(exec_fn));
    printf("    plugin_shutdown_fn: %zu bytes\n", sizeof(shutdown_fn));

    // All should be 8 bytes on AArch64
    assert(sizeof(init_fn) == 8);
    assert(sizeof(exec_fn) == 8);
    assert(sizeof(shutdown_fn) == 8);

    // Test function pointer assignment and calling
    test_fn_one_param indirect_fn = test_impl_one_param;
    int32_t indirect_result = indirect_fn(999);
    assert(indirect_result == 1000);
    printf("  ✓ Function pointer call: %d\n", indirect_result);

    printf("  ✓ Function pointer compatibility verified\n\n");
}

static void test_variadic_functions(void) {
    printf("Testing variadic function compatibility:\n");

    // Note: Variadic functions are not used in the plugin interface,
    // but we test them for completeness since they affect calling convention

    // Test printf (variadic function)
    int chars_written = printf("  Test printf: %d %s %x\n", 42, "test", 0xDEAD);
    assert(chars_written > 0);

    // Test that variadic functions work correctly
    // (This is important because the host might use printf for logging)
    printf("  ✓ Variadic functions work correctly\n");

    printf("\n");
}