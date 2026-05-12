# Yarc
![Status](https://img.shields.io/badge/status-experimental-orange)
![License](https://img.shields.io/badge/license-MIT-blue)
![Backend](https://img.shields.io/badge/backend-assembly-red)
![Safety](https://img.shields.io/badge/safety-fat--pointers-green)

**Yet Another Rust Clone**

Yarc is a minimalistic, turing-complete systems programming language designed for developers who find modern languages too "friendly." It combines the low-level control of C with the safety and concurrency paradigms of Rust and Erlang, all while maintaining a cryptic syntax that favors machine parsing.

## 核心 (Core Philosophy)

- **Minimalistic Tarpit**: Non-turing tarpit, but designed to be "hard" and non-beginner friendly.
- **Machine-First Syntax**: Optimized for easy implementation and parsing.
- **Memory Safety without GC**: Achieved through fat pointers and strict ownership.
- **No-Sharing Concurrency**: Zero mutexes, zero locks, and zero data races by design.

## Features

### Fat Pointers by Default
In Yarc, every pointer is "fat" (16 bytes), containing both the address and the length. This enables native bounds checking for all memory access in the safe zone.
```yarc
mut arr i32[10]
mut p = $arr[2..5] (/ p is a fat pointer: ptr + len=3, $ is the slice operator /)
p[0] = 42          (/ bounds checked access /)
```

### Ownership-Based Concurrency
Data is owned by exactly one thread (affinity). Ownership must be explicitly transferred using the `@` operator.

- **No Data Sharing**: Threads cannot access each other's memory.
- **Async Routines**: Functions can be spawned as routines using `@`.

```yarc
rut worker(data i32) { ... }

rut main() {
    mut x = 100
    @worker(@x) (/ @x transfers ownership; x is now dead in main's scope /)
}
```

### Mutability Control
Yarc provides granular control over data state:
- `mut`: Mutable variable.
- `con`: Immutable constant.
- `pin`: Irreversibly turn a mutable variable into a constant (ideal for cross-thread sharing).
- `mov`: Re-enable mutability for a constant.

### Technical Specs
- **Backend**: Assembly (v1).
- **Types**: `i8-i64`, `u8-u64`, `f32-f64`, `bit` (0 or 1), `str`.
- **Structures**: `struct`, `union`, and `type` aliases.
- **Formatting**: Indentation and semicolons are ignored.
- **Standard IO**: Yarc is IO-agnostic by default.

## Syntax at a Glance

```yarc
(/ This is a routine /)
pub rut add(a i32, b i32) i32 {
    ret a + b
}

rut main() {
    mut x i32 = 10
    con y = 20
    
    if (x < y) {
        loop i 0..5 {
            (/ Bounded loop /)
        }
    }
}
```

## Memory Model
| Type | Size | Notes |
| :--- | :--- | :--- |
| Fat Pointer | 16 bytes | (ptr, len) - Default in Safe Yarc |
| Raw Pointer | 8 bytes | Only allowed in `unsafe` blocks |

## Project Goals
1. [ ] v1.0 Assembly Backend
2. [ ] Memory safety enforcement
3. [ ] Routine scheduler (Goroutine-style)
4. [ ] Standard library for basic types
