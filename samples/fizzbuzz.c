// Yarc v1.0.0 Generated Code (C Backend)
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct { void* ptr; size_t len; } y_ptr_t;
static inline size_t y_bounds_check(size_t idx, size_t len, int line) {
  if (idx >= len) { fprintf(stderr, "Bounds check failed at line %d (index %zu >= len %zu)\n", line, idx, len); exit(1); }
  return idx;
}

typedef struct {
  int32_t _0;
} __args_fizzbuzz;

void* __wrapper_fizzbuzz(void* varg) {
  __args_fizzbuzz* a = (__args_fizzbuzz*)varg;
  fizzbuzz(a->_0);
  free(a);
  return NULL;
}

int32_t fizzbuzz(int32_t i) {
    // Unsupported node kind
}

typedef struct {
} __args_main;

void* __wrapper_main(void* varg) {
  __args_main* a = (__args_main*)varg;
  main();
  free(a);
  return NULL;
}

int32_t main() {
    fizzbuzz(100);
}

