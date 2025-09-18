#![no_std]
#![no_main]

use core::panic::PanicInfo;

// Plugin interface functions
#[no_mangle]
pub extern "C" fn plugin_init() -> i32 {
    0 // Success
}

#[no_mangle]
pub extern "C" fn plugin_add(a: i32, b: i32) -> i32 {
    a.wrapping_add(b)
}

#[no_mangle]
pub extern "C" fn plugin_subtract(a: i32, b: i32) -> i32 {
    a.wrapping_sub(b)
}

#[no_mangle]
pub extern "C" fn plugin_multiply(a: i32, b: i32) -> i32 {
    a.wrapping_mul(b)
}

#[no_mangle]
pub extern "C" fn plugin_divide(a: i32, b: i32) -> i32 {
    if b != 0 {
        a / b
    } else {
        0
    }
}

#[no_mangle]
pub extern "C" fn plugin_execute(command: u32, arg1: i32, arg2: i32) -> i32 {
    match command {
        0 => plugin_add(arg1, arg2),
        1 => plugin_subtract(arg1, arg2),
        2 => plugin_multiply(arg1, arg2),
        3 => plugin_divide(arg1, arg2),
        _ => -1,
    }
}

#[no_mangle]
pub extern "C" fn plugin_shutdown() -> i32 {
    0 // Success
}

// Entry point
#[no_mangle]
pub unsafe extern "C" fn _start() -> ! {
    loop {}
}

#[panic_handler]
fn panic(_info: &PanicInfo) -> ! {
    loop {}
}