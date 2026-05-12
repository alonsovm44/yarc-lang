# Yarc v1.0.0 Roadmap

## 1. Frontend (Lexer & Parser)
- [x] **Lexer**: Support for Yarc-specific tokens, `(/ ... /)` comments, and multi-char operators (`..`, `!=`).
- [x] **Expression Parsing**: Pratt parser for binary operators, unary operators, and grouping.
- [x] **Statements**: Variable declarations (`mut`, `con`), assignments, and routine calls.
- [x] **Control Flow**: `if/else` chains, `while` loops, and `loop i start..end` syntax.
- [x] **Routines**: `rut` definitions with parameters, return types, and reference indicators (`&`).
- [x] **Data Structures**: `struct` and `union` definitions.
- [x] **Pattern Matching**: `match` statement with wildcard `_` support.
- [x] **Type System Syntax**: Array types `i32[10]`, type aliases, and return types.
- [x] **Fat Pointer Syntax**: Slice operator `$` and range syntax `..` within brackets.

## 1.5. Intermediate Representation (IR)
- [x] **IR Definition**: Linear instruction set for semantic lowering.
- [x] **Lowering Pass**: Flattening AST into linear IR.
- [x] **IR Printer**: `--emit-ir` capability for debugging.

## 2. Semantic Analysis & Lowering
- [x] **Forward Declarations**: Automatic generation of C prototypes to support out-of-order calls.
- [x] **Symbol Table**: Tracking variable scopes and reference types.
- [x] **Reference Lowering**: Automatic addressing (`&x`) at call sites and dereferencing (`*x`) in routine bodies.
- [x] **Async Infrastructure**: Generation of argument packages and pthread wrappers for `@rut`.
- [ ] **Ownership Tracking**: Enforce affinity (only one thread owns data).
- [x] **Move Semantics**: Prevent variable reuse after ownership is transferred via `@`.
- [ ] **Shadowing Prevention**: Enforce "No shadowing" rule at the semantic level.
- [ ] **Type Validation**: Verify that async functions do not return values or have return types.

## 3. Backend (C Transpiler)
- [x] **Core Runtime**: Definition of `y_ptr_t` (16-byte fat pointer).
- [x] **Bounds Checking**: Injection of `y_bounds_check` for all indexing operations.
- [x] **Slicing Logic**: Implementation of `$arr[i..j]` logic with pointer arithmetic and length calculation.
- [x] **Concurrency**: Pthread-based routine spawning and detached thread management.
- [x] **Primitive Mapping**: Mapping Yarc types (`i32`, `f64`, `str`) to C fixed-width types.
- [ ] **Unsafe Blocks**: Support for `unsafe { ... }` where raw pointers and pointer arithmetic are permitted.
- [ ] **Initialization**: Ensure uninitialized objects default to 0/null as per spec.

## 4. Tooling & Standard Library
- [x] **CLI Driver**: Implementation of `--lex`, `--ast`, `--c`, and binary compilation `-c`.
- [x] **Build System**: Makefile for the compiler itself.
- [ ] **Standard IO**: Minimalist `io.yr` implementation (wrapping `printf`/`scanf`).
- [ ] **Built-ins**: Implement `sizeof`, `typeof`, and `cast`.
- [ ] **Module System**: Implement `use` keyword for cross-file imports and `pub` visibility checks.

## 5. Deployment (v1.0.0)
- [ ] Self-hosting (writing the Yarc compiler in Yarc).
- [ ] Comprehensive test suite (FizzBuzz, Matrix Math, Async Workers).
- [ ] Documentation for the "Cryptic" syntax.

---

## Current Status: Semantic Lowering Phase
The compiler can currently parse almost all Yarc syntax and generate valid, thread-safe (via pthreads) C code. The next major architectural challenge is moving from a syntax-driven generator to a **type-and-ownership-driven** generator to ensure memory safety without a GC.