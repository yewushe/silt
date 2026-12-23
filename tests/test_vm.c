#include "test_helpers.h"
#include <string.h>
#include "../src/vm.h"

void run_vm_tests(void) {
    initVM();

    char output[16384];

    // 1. Precedence, strings, & control flow (using print() native)
    assert(runAndCapture(
        "print(!(5 - 4 > 3 * 2 == !nil));"
        "let c = \"Hello, \" + \"Silt!\";"
        "print(c);",
        output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "true") != NULL);
    assert(strstr(output, "Hello, Silt!") != NULL);

    // 2. Recursive function call (Fibonacci)
    assert(runAndCapture(
        "fn fib(n) {"
        "  if (n <= 1) return n;"
        "  return fib(n - 1) + fib(n - 2);"
        "}"
        "print(fib(8));", // 21
        output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "21") != NULL);

    // 3. Implicit return returns nil
    assert(runAndCapture(
        "fn noReturn() { let x = 1; }"
        "print(noReturn() == nil);",
        output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "true") != NULL);

    // 4. Lexical closure with heap-hoisted upvalues (outliving outer CallFrame)
    assert(runAndCapture(
        "fn makeCounter() {"
        "  let count = 0;"
        "  fn inc() {"
        "    count = count + 1;"
        "    return count;"
        "  }"
        "  return inc;"
        "}"
        "let counter = makeCounter();"
        "print(counter());"
        "print(counter());"
        "print(counter());",
        output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "3") != NULL);

    // 5. Block-scoped captured upvalue hoisted on block exit (OP_CLOSE_UPVALUE)
    assert(runAndCapture(
        "let reader;"
        "{"
        "  let msg = \"block_closed\";"
        "  fn f() { return msg; }"
        "  reader = f;"
        "}"
        "print(reader());",
        output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "block_closed") != NULL);

    // 6. Runtime errors: wrong arity & calling non-callable
    assert(runAndCapture(
        "fn two(a, b) { return a + b; }"
        "two(1);",
        output, sizeof(output)) == INTERPRET_RUNTIME_ERROR);

    assert(runAndCapture(
        "let notFn = 123;"
        "notFn();",
        output, sizeof(output)) == INTERPRET_RUNTIME_ERROR);

    freeVM();
    printf("[PASS] vm.c\n");
}
