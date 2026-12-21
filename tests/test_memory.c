#include "test_helpers.h"
#include "../src/memory.h"

void run_memory_tests(void) {
    assert(GROW_CAPACITY(0) == 8);
    assert(GROW_CAPACITY(7) == 8);
    assert(GROW_CAPACITY(8) == 16);
    assert(GROW_CAPACITY(16) == 32);

    int* arr = NULL;
    arr = GROW_ARRAY(int, arr, 0, 8);
    assert(arr != NULL);
    for (int i = 0; i < 8; i++) arr[i] = i * 10;

    arr = GROW_ARRAY(int, arr, 8, 16);
    assert(arr != NULL);
    for (int i = 0; i < 8; i++) assert(arr[i] == i * 10);

    arr = FREE_ARRAY(int, arr, 16);
    assert(arr == NULL);

    printf("[PASS] memory.c\n");
}
