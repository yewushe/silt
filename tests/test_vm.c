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

    // 7. Lists: literals, indexing, mutation, push, pop, split, len
    assert(runAndCapture(
        "let nums = [10, 20, 30,];" // trailing comma allowed
        "nums[1] = 25;"
        "push(nums, 40);"
        "print(nums[0], nums[1], len(nums));"
        "print(pop(nums), len(nums));"
        "let parts = split(\"a,b,c\", \",\");"
        "print(len(parts), parts[2]);",
        output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "10 25 4") != NULL);
    assert(strstr(output, "40 3") != NULL);
    assert(strstr(output, "3 c") != NULL);

    // 8. List runtime errors: non-integer index & out-of-bounds
    assert(runAndCapture(
        "let a = [1, 2];"
        "print(a[5]);",
        output, sizeof(output)) == INTERPRET_RUNTIME_ERROR);

    assert(runAndCapture(
        "let a = [1, 2];"
        "print(a[0.5]);",
        output, sizeof(output)) == INTERPRET_RUNTIME_ERROR);

    // 9. Maps: literals (ident & string keys), dot & bracket access/mutation, len
    assert(runAndCapture(
        "let user = { name: \"Alice\", \"role\": \"admin\", };"
        "user.age = 30;"
        "user[\"role\"] = \"owner\";"
        "print(user.name, user[\"age\"], user.role, len(user));"
        "print(user.missing == nil);",
        output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "Alice 30 owner 3") != NULL);
    assert(strstr(output, "true") != NULL);

    freeVM();
    printf("[PASS] vm.c\n");
}
