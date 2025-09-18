#![no_std]
#![no_main]

use core::panic::PanicInfo;

#[link_section = ".text.plugin_init"]
#[no_mangle]
#[inline(never)]
pub extern "C" fn plugin_init() -> i32 {
    0
}

#[link_section = ".text.plugin_execute"]
#[no_mangle]
#[inline(never)]
pub extern "C" fn plugin_execute(command: u32, _arg1: i32, _arg2: i32) -> i32 {
    match command {
        0 => 42,
        1 => 0x1337,
        _ => -1,
    }
}

#[link_section = ".text.plugin_shutdown"]
#[no_mangle]
#[inline(never)]
pub extern "C" fn plugin_shutdown() -> i32 {
    0
}

// Entry point that references plugin functions to prevent removal
#[no_mangle]
pub unsafe extern "C" fn _start() -> ! {
    // Reference functions to prevent dead code elimination
    let _ = plugin_init as *const ();
    let _ = plugin_execute as *const ();
    let _ = plugin_shutdown as *const ();
    loop {}
}

#[panic_handler]
fn panic(_info: &PanicInfo) -> ! {
    loop {}
}