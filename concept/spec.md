# Yarc
Yet Another Rust Clone

# The goal

The minimalistic, non turing tarpit, turing complete, systems programming language. Can do all C can do.
Design to be cryptic, hard and non begginer friendly, but easy to implement and for machines to parse. 

# Inspiration
- Rust
- Go
- C
- Erlang

# Features

- Assembly backend for v1
- No data sharing betwween threads. No mutexes, locks, deadlocks or data races
- Data is owned by ONE thread only, the one that created it, unless ownership (affinity) is explicitly passed to another thread.
- Data passed to other subroutines/threads cannot be reused by the parent thread
- Syntax can be cryptic and not necessarily begginer friendly
- Go/Erlang like concurrency (goroutines)
- All pointers are fat by default 16 bytes (pointer + length) (in 2026 memory is not that of a problem)
- Memory safety
- No GC
- No OOP
- Procedural
- Indentation does not matter
- No colon, semicolon shenanigans
- Declared uninitialized objects (variables, constants, arrays) default to 0 
- Declared uninitialized objects with not type default to i32 and 0
- Functions without explicit return value default to void
- Functions have one return value only
- No shadowing
- No function nesting
- Yarc does not know what IO is by default

## Comments
Inline: (/...)
Multiline (/... /)


## Primitives

- Built in Types

void,
i8,
i16,
i32,
i64,
u8,
u16,
u32,
u64,
f32,
f64,
bit { 0 or 1},
str,

## Custom types

### struct
example:

struct Point{
    x i32 
    y i32
}


### union

union Myunion{
    a i32
    b f32
    c u8
}

No typedef struct value; C insanity
No enums for 1.0.0, use constants

## Typedefs
type <target> = <new>
Example:

type i32 = int32


## data

### Math

+
-
*
/
%

### Mutable variables
Mutable variables are owned by only ONE thread at a time

mut x (/ defaults to x i32 = 0)

### Immutable constants
Can be passed safely between threads since it is read only

con x

### pinning

pin x (/ makes mutable variable immutable)

pin x               (/ mut -> con, irreversible /)

Useful to make mutable data accessable by many other threads.

### Moving

mov x (/makes immutable constants mutable/)

## Fat pointers everywhere

Every pointer in safe Yarc is a fat pointer – 16 bytes consisting of (ptr, len).

| Operation | Syntax | What happens |
|-----------|--------|--------------|
| Declare array | mut arr i32[10] | arr = (ptr to 10×4 bytes, len=10) |
| Take address | p = &arr | p = (same ptr, same len) |
| Take slice | p = $arr[2..5] | p = (ptr+8, len=3) |
| Index | arr[3] | Checks 3 < len, then reads offset |
| Rebind | p = p[1..] | Drops first element, p.len--, p.ptr += 4 |

No separate slice type. A slice is a pointer. A pointer is a slice.

rut main() {
    mut arr i32[10]          (/ arr: (ptr, len=10) /)
    mut p = &arr             (/ p: (ptr, len=10) /)
    mut q = &arr[3..7]       (/ q: (ptr+12, len=4) /)
    
    arr[5] = 42              (/ bounds checked /)
    p[5] = 42                (/ same /)
    q[2] = 99                (/ pos 5 in original arr /)
    
    (/ rebinding /)
    q = q[1..]               (/ q now ptr+16, len=3 /)
}

- String literals:

mut msg = "hello"            (/ msg: [i32], ptr to 5×4 bytes, len=5 /)
mut c = msg[2]               (/ c = 'l' as i32, 108 /)

## Operations table
```
Operation|	Safe?|	Bounds checked?|	Returns|
arr[i]|     Yes|    Yes| 	T
arr[i] = x|	Yes|	Yes|	void
$arr | Yes|	N/A|	[T]|    (fat, full length)
$arr[i]|	Yes|	Yes|	[T] (fat, len-i)
$arr[i..j]|	Yes|	Yes|    (both bounds)	[T] (fat, len=j-i)
p = p[1..]|	Yes|	Yes|    (non-empty)	[T] (new fat)
p.len|	    Yes|	N/A|	|i32
p.ptr|	    No |	N/A|	*T (compiler internal)
sizeof(p)|	Yes|	N/A|	16 (constant)
```

## Conversion

Conversion between fat and raw:

unsafe {
    mut arr i32[10] = {0}
    mut fat = &arr            (/ fat pointer, len=10 /)
    
    (/ fat → raw: drop length /)
    mut raw *i32 = fat        (/ allowed in unsafe /)
    
    (/ raw → fat: MUST provide length /)
    mut back [i32] = (raw, 10)   (/ explicit tuple: (ptr, len) /)
    
    (/ wrong length = UB /)
    mut wrong [i32] = (raw, 99)  (/ UNSAFE even in unsafe block! /)
}

## Implicit pointers

mut p = &x (/ assigning an address to a variable declaration makes p a fat pointer in the safe zone, and raw in the unsafe)


## Raw Pointers (Unsafe Only)

unsafe {
    mut x = 10
    p *i32 = &x
    print(p*)     (/ dereference, prints 10 /)
    p* = 20       (/ assign through pointer /)
}

Safe code cannot dereference raw pointers. Fat pointers not allowed in unsafe (regular C pointers).

unsafe{

    mut x = 10
    p *i32 = &x 
    print(p*) (/dereferences)
    p* = 10 (/modifies the value at p*)
}

Bad:
p* i32 
print(*p)

## function pointers

rut foo(a i32, b i32) i32{
    ret a + b
}

rut main(){ (/ defaults to void)

    fp (i32,i32)i32 = foo
    
}

## Arrays

myarray i32[10] = {1,2,3,4,5,6,7,8,9,10}
matrix i32[3][3] ; all members default to 0
Matrix f64[3][3] = {{0.0f,0.0f,0.0f},{1.2f,3.4f,5.4f},{6.7f,8.9f,10.1f}}

mut arr i32[10]          (/ all zeros /)
mut matrix i32[3][3]     (/ 3x3 zeroed /)

arr[0] = 42
matrix[1][2] = 99

(/ string literal is array of i32 /)
mut msg = "hello"        (/ msg: [5]i32 /)


## functions/routines
Routines because nostalgia, normies don't know what a routine is.

(/ rut stands for rutina = routine)

rut name(param type, ...) return-type {

    ret n
}

Functions without return value default to void

- Passing by reference

rut foo(x& i32) i32 {
    x = 10 (/ updates the original value)
}
 
## Concurrency and Affinity / Ownership

rut foo() i32 {
    ret x
}

rut main() void {
    foo() (/ call function sync)
    @foo() (/@ stands for async)
}

- passing data

rut foo(x i32) i32 {
    ret x
}

rut main(){
    mut x 
    foo()
    @foo(x) (/ error, x is owned by main())
    @foo(@x) (/ @ transfers ownership to foo)

    bar(x) (/ error, x is dead on main's scope and cannot be reused)

    con y = 100
    @sam(y) (/ legal since y is a constant, no ownership needs to be transfered)
}

### async functions
Functions prefixed with @ are async by default, they don't have return values

@rut foo(){ (/ asynced by default when called)
 
}

Bad:

@rut bar(){
    ret 0 (/ error, async funcs cannot have a return value)
}

Bad:

@rut baz() i32{ (/ error, async functions cannot have return type)

}

rut main(){
    @foo() (/ error, foo is already async)
}

## Modules and visibility

Each Yarc file is a module.
A yarc file without an entry point is a lib.
A yarc file with an anetry point is an app.
### Importing

use "math.yr"
use "io.yr"
use "path/to/lib.yr"

### Public
By default all objects are private unless specified with `pub`

rut helper(){

}

pub rut foo(){

}

@pub rut bar(){ (/ async public function)

}

## Control flow

## if else 

if (x > 0) {
    print("positive")
} else if (x < 0) {
    print("negative")
} else {
    print("zero")
}

loop i 0..10 {         (/ from 0 to 9 /) Hardcoded values, checked at compile time
    print(i)
}

loop i 10..0{ (/ compiler checks if first loop argument is greater than the second and it automatically loops from higher to lower)

}

loop i 0..n {          (/ n must be mutable, checked at runtime /)
    (/ bounded loop /)
}

while (x > 0) {          (/ only unbounded loop /)
    x = x - 1
}

match val {
    0 { print("zero") }
    1 { print("one") }
    _ { print("many") }
}

## Built in utilities

sizeof (n)
typeof (n)
cast(source,target_type)

