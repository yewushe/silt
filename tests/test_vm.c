#include "test_helpers.h"
#include <string.h>
#include "../src/vm.h"

void run_vm_tests(void) {
    initVM();

    char output[4096];

    // 1. Precedence & boolean logic
    assert(runAndCapture("print !(5 - 4 > 3 * 2 == !nil);", output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "true") != NULL);

    // 2. String concatenation & interned equality
    assert(runAndCapture(
        "let a = \"Hello, \";"
        "let b = \"Silt!\";"
        "let c = a + b;"
        "print c;"
        "print c == \"Hello, Silt!\";",
        output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "Hello, Silt!") != NULL);
    assert(strstr(output, "true") != NULL);

    // 3. Uninitialized let defaults to nil & global mutation
    assert(runAndCapture(
        "let x;"
        "print x;"
        "x = 10 * 2 + 5;"
        "print x;",
        output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "nil") != NULL);
    assert(strstr(output, "25") != NULL);

    // 4. Runtime errors: undefined variable & invalid '+' operands
    assert(runAndCapture("print doesNotExist;", output, sizeof(output)) == INTERPRET_RUNTIME_ERROR);
    assert(runAndCapture("print \"abc\" + 123;", output, sizeof(output)) == INTERPRET_RUNTIME_ERROR);

    // 5. Compile error
    assert(runAndCapture("let = 10;", output, sizeof(output)) == INTERPRET_COMPILE_ERROR);

    freeVM();
    printf("[PASS] vm.c\n");
}
