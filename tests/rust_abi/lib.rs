// SPDX-License-Identifier: GPL-3.0-only
//! Rust half of the pi32v2 C ABI test (tests/rust_abi.py): every function here has a twin in abi.c,
//! and each language calls the other's. JieLi's conventions (github.com/jvitkauskas/pi32v2-isa docs/ABI.md): arguments as 32-bit
//! words in r0-r3 then the stack, 64-bit values split anywhere, a struct by value as a pointer to a
//! copy, a struct result through a pointer in r0.
#![no_std]

use core::sync::atomic::{AtomicU32, Ordering};

#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! {
    loop {}
}

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Voice {
    pub phase: u32,
    pub inc: i32,
    pub level: i16,
    pub flags: u8,
}

#[repr(C)]
pub struct Big {
    pub w: [i32; 5],
}

unsafe extern "C" {
    fn c_shape(x: i32) -> i32;
    fn c_voice_sum(v: Voice, k: i32) -> i32;
    fn c_make_big(seed: i32) -> Big;
    fn c_many(a: i32, b: i32, c: i32, d: i64, e: i32, f: u8, g: i16) -> i64;
}

/// a block of saturating mixing, as the synth does it (Q12 gain)
#[unsafe(no_mangle)]
pub unsafe extern "C" fn rs_mix(out: *mut i32, a: *const i32, b: *const i32, n: u32, gain_q12: i32) {
    let (out, a, b) = unsafe {
        (core::slice::from_raw_parts_mut(out, n as usize), core::slice::from_raw_parts(a, n as usize),
         core::slice::from_raw_parts(b, n as usize))
    };
    for i in 0..n as usize {
        let s = ((a[i] as i64 + b[i] as i64) * gain_q12 as i64) >> 12;
        out[i] = s.clamp(-32768, 32767) as i32;
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn rs_many(a: i32, b: i32, c: i32, d: i64, e: i32, f: u8, g: i16) -> i64 {
    (a as i64) * 3 + (b as i64) - (c as i64) * 7 + d * 5 + ((e as i64) << 20) + (f as i64) * 11 + (g as i64)
}

#[unsafe(no_mangle)]
pub extern "C" fn rs_voice_sum(v: Voice, k: i32) -> i32 {
    (v.phase >> 8) as i32 + v.inc * k + v.level as i32 * 3 + v.flags as i32
}

#[unsafe(no_mangle)]
pub extern "C" fn rs_make_big(seed: i32) -> Big {
    let mut b = Big { w: [0; 5] };
    for i in 0..5 {
        b.w[i] = seed.wrapping_mul(i as i32 + 1) ^ (i as i32 * 0x1111);
    }
    b
}

#[unsafe(no_mangle)]
pub extern "C" fn rs_fmul(a: f32, b: f32, c: f64) -> f64 {
    (a * b) as f64 + c * 0.5
}

#[unsafe(no_mangle)]
pub extern "C" fn rs_apply(f: extern "C" fn(i32) -> i32, x: i32) -> i32 {
    f(x) + f(x + 1)
}

static COUNTER: AtomicU32 = AtomicU32::new(0);

#[unsafe(no_mangle)]
pub extern "C" fn rs_count(k: u32) -> u32 {
    COUNTER.fetch_add(k, Ordering::SeqCst) + k
}

/// Rust calling C: the same conventions from this side
#[unsafe(no_mangle)]
pub extern "C" fn rs_calls_c(seed: i32) -> i32 {
    let v = Voice { phase: 0x12345678, inc: seed, level: -1234, flags: 0xA5 };
    let big = unsafe { c_make_big(seed) };
    let many = unsafe { c_many(seed, -2, 3, 0x1_0000_0007 * seed as i64, -5, 200, -300) };
    unsafe { c_shape(seed) }
        .wrapping_add(unsafe { c_voice_sum(v, 3) })
        .wrapping_add(big.w[0] ^ big.w[4])
        .wrapping_add((many ^ (many >> 32)) as i32)
}
