#![no_std]

use core::panic::PanicInfo;


// Plugin interface functions
#[no_mangle]
pub extern "C" fn plugin_init() -> i32 {
    // Initialize plugin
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
        0 // Return 0 on divide by zero
    }
}

#[no_mangle]
pub extern "C" fn plugin_factorial(n: u32) -> u32 {
    if n <= 1 {
        1
    } else {
        let mut result = 1u32;
        for i in 2..=n {
            result = result.wrapping_mul(i);
        }
        result
    }
}

#[no_mangle]
pub extern "C" fn plugin_is_prime(n: u32) -> i32 {
    if n < 2 {
        return 0; // false
    }
    if n == 2 {
        return 1; // true
    }
    if n % 2 == 0 {
        return 0; // false
    }

    let mut i = 3;
    while i * i <= n {
        if n % i == 0 {
            return 0; // false
        }
        i += 2;
    }
    1 // true
}

#[no_mangle]
pub extern "C" fn plugin_gcd(mut a: u32, mut b: u32) -> u32 {
    while b != 0 {
        let temp = b;
        b = a % b;
        a = temp;
    }
    a
}

#[no_mangle]
pub extern "C" fn plugin_power(base: i32, exp: u32) -> i32 {
    let mut result = 1i32;
    for _ in 0..exp {
        result = result.wrapping_mul(base);
    }
    result
}

#[no_mangle]
pub extern "C" fn plugin_abs(n: i32) -> i32 {
    if n < 0 {
        n.wrapping_neg()
    } else {
        n
    }
}

#[no_mangle]
pub extern "C" fn plugin_min(a: i32, b: i32) -> i32 {
    if a < b { a } else { b }
}

#[no_mangle]
pub extern "C" fn plugin_max(a: i32, b: i32) -> i32 {
    if a > b { a } else { b }
}

#[no_mangle]
pub extern "C" fn plugin_execute(command: u32, arg1: i32, arg2: i32) -> i32 {
    match command {
        0 => plugin_add(arg1, arg2),
        1 => plugin_subtract(arg1, arg2),
        2 => plugin_multiply(arg1, arg2),
        3 => plugin_divide(arg1, arg2),
        4 => plugin_factorial(arg1 as u32) as i32,
        5 => plugin_is_prime(arg1 as u32),
        6 => plugin_gcd(arg1 as u32, arg2 as u32) as i32,
        7 => plugin_power(arg1, arg2 as u32),
        8 => plugin_abs(arg1),
        9 => plugin_min(arg1, arg2),
        10 => plugin_max(arg1, arg2),
        _ => -1, // Invalid command
    }
}

#[no_mangle]
pub extern "C" fn plugin_shutdown() -> i32 {
    // Clean up plugin
    0 // Success
}

// Panic handler for lib
#[panic_handler]
fn panic(_info: &PanicInfo) -> ! {
    loop {}
}

