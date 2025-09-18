#![no_std]
#![no_main]

use core::panic::PanicInfo;

// Import all plugin functions from lib
extern crate sample_math;

// Entry point for binary target
#[no_mangle]
pub unsafe extern "C" fn _start() -> ! {
    // In plugin context, this should never be called directly
    // The host will call exported functions directly
    loop {}
}

// Panic handler for binary
#[panic_handler]
fn panic(_info: &PanicInfo) -> ! {
    loop {}
}