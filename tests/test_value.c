#include "test_helpers.h"
#include "../src/value.h"

void run_value_tests(void) {
    ValueArray array;
    initValueArray(&array);
    assert(array.count == 0);
    assert(array.capacity == 0);
    assert(array.values == NULL);

    for (int i = 0; i < 20; i++) {
        writeValueArray(&array, (Value)(i * 1.5));
    }

    assert(array.count == 20);
    assert(array.capacity == 32);
    for (int i = 0; i < 20; i++) {
        assert(approxEqual(array.values[i], i * 1.5));
    }

    freeValueArray(&array);
    assert(array.count == 0);
    assert(array.capacity == 0);
    assert(array.values == NULL);

    printf("[PASS] value.c\n");
}
