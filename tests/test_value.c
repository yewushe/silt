#include "test_helpers.h"
#include "../src/value.h"

void run_value_tests(void) {
    ValueArray array;
    initValueArray(&array);
    assert(array.count == 0);
    assert(array.capacity == 0);
    assert(array.values == NULL);

    for (int i = 0; i < 20; i++) {
        writeValueArray(&array, NUM_VAL(i * 1.5));
    }

    assert(array.count == 20);
    assert(array.capacity == 32);
    for (int i = 0; i < 20; i++) {
        assert(IS_NUM(array.values[i]));
        assert(approxEqual(AS_NUM(array.values[i]), i * 1.5));
    }

    // Test tagged union constructors & equality
    assert(valuesEqual(NUM_VAL(5.0), NUM_VAL(5.0)));
    assert(!valuesEqual(NUM_VAL(5.0), NUM_VAL(6.0)));
    assert(valuesEqual(BOOL_VAL(true), BOOL_VAL(true)));
    assert(!valuesEqual(BOOL_VAL(true), BOOL_VAL(false)));
    assert(valuesEqual(NIL_VAL, NIL_VAL));
    assert(!valuesEqual(NUM_VAL(0.0), BOOL_VAL(false)));
    assert(!valuesEqual(NUM_VAL(0.0), NIL_VAL));
    assert(!valuesEqual(BOOL_VAL(false), NIL_VAL));

    freeValueArray(&array);
    assert(array.count == 0);
    assert(array.capacity == 0);
    assert(array.values == NULL);

    printf("[PASS] value.c\n");
}
