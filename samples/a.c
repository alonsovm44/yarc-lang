// Yarc v1.0.0 Generated Code (C Backend)
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct { void* ptr; size_t len; } y_ptr_t;

typedef struct {
  int32_t _0;
} __args_func;

void* __wrapper_func(void* varg) {
  __args_func* a = (__args_func*)varg;
  func(a->_0);
  free(a);
  return NULL;
}

int32_t func(int32_t* x) {
    return (*x) + 1;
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
    int32_t x = 100;
  int32_t val = func(x);
  return val;
}

