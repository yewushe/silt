#include <string.h>
#include "test_helpers.h"
#include "../src/vm.h"

void run_vm_tests(void) {
    initVM();

    // Direct stack push/pop checktest_compiler
    push(NUM_VAL(10.0));
    push(NUM_VAL(20.0));
    assert(approxEqual(AS_NUM(pop()), 20.0));
    assert(approxEqual(AS_NUM(pop()), 10.0));

    char output[4096];

    // 1. Left-associativity & subtraction order: 10 - 3 - 2 = 5
    assert(runAndCapture("10 - 3 - 2", output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "5") != NULL);

    // 2. Operator precedence: 2 + 3 * 4 = 14 (not 20)
    assert(runAndCapture("2 + 3 * 4", output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "14") != NULL);

    // 3. Grouping & unary negation: -((1.2 + 3.4) / 5.6) = -0.821429
    assert(runAndCapture("-((1.2 + 3.4) / 5.6)", output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "-0.821429") != NULL);

    // 4. Modulo operator: 10 % 3 = 1
    assert(runAndCapture("10 % 3", output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "1") != NULL);

    // 5. Complex boolean/comparison precedence: !(5 - 4 > 3 * 2 == !nil) = true
    assert(runAndCapture("!(5 - 4 > 3 * 2 == !nil)", output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "true") != NULL);

    // 6. Desugared comparisons (!=, <=, >=)
    assert(runAndCapture("3 <= 3", output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "true") != NULL);

    assert(runAndCapture("4 >= 5", output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "false") != NULL);

    assert(runAndCapture("1 != 2", output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "true") != NULL);

    // 7. Compile error: syntax error -> INTERPRET_COMPILE_ERROR
    assert(runAndCapture("(1 + 2", output, sizeof(output)) == INTERPRET_COMPILE_ERROR);
    assert(runAndCapture("1 + * 2", output, sizeof(output)) == INTERPRET_COMPILE_ERROR);

    // 8. Runtime type errors -> INTERPRET_RUNTIME_ERROR
    assert(runAndCapture("-true", output, sizeof(output)) == INTERPRET_RUNTIME_ERROR);
    assert(runAndCapture("1 + nil", output, sizeof(output)) == INTERPRET_RUNTIME_ERROR);
    assert(runAndCapture("true > 1", output, sizeof(output)) == INTERPRET_RUNTIME_ERROR);

    freeVM();
    printf("[PASS] vm.c\n");
}
