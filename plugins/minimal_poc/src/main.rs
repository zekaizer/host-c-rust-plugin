#![no_std]
#![no_main]

use core::panic::PanicInfo;

// Minimal plugin with just init and execute functions
#[no_mangle]
pub extern "C" fn plugin_init() -> i32 {
    // Minimal initialization
    0 // Success
}

#[no_mangle]
pub extern "C" fn plugin_execute(command: u32, _arg1: i32, _arg2: i32) -> i32 {
    // Simple command handler
    match command {
        0 => 42,      // Return magic number
        1 => 0x1337,  // Return another magic number
        _ => -1,      // Invalid command
    }
}

#[no_mangle]
pub extern "C" fn plugin_shutdown() -> i32 {
    // Clean shutdown
    0 // Success
}

// Entry point (required for binary)
#[no_mangle]
pub unsafe extern "C" fn _start() -> ! {
    loop {}
}

#[panic_handler]
fn panic(_info: &PanicInfo) -> ! {
    loop {}
}