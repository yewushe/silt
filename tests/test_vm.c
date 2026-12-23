#include "test_helpers.h"
#include <string.h>
#include "../src/vm.h"

void run_vm_tests(void) {
    initVM();

    char output[16384];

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

    // 3. Lexical scoping & shadowing
    assert(runAndCapture(
        "let x = \"global\";"
        "{"
        "  let x = \"local\";"
        "  print x;"
        "}"
        "print x;",
        output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "local") != NULL);
    assert(strstr(output, "global") != NULL);

    // 4. If / else & ternary operator
    assert(runAndCapture(
        "let n = 7;"
        "if (n % 2 == 0) print \"even\"; else print \"odd\";"
        "print (n > 5) ? 100 : 200;",
        output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "odd") != NULL);
    assert(strstr(output, "100") != NULL);

    // 5. Short-circuit 'and' / 'or' (verifies right-hand side is skipped)
    assert(runAndCapture(
        "let triggered = false;"
        "let res1 = false and (triggered = true);"
        "let res2 = \"kept\" or (triggered = true);"
        "print triggered;"
        "print res2;",
        output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "false") != NULL);
    assert(strstr(output, "kept") != NULL);

    // 6. While loop + break & continue + inner block local cleanup
    assert(runAndCapture(
        "let i = 0;"
        "let total = 0;"
        "while (i < 10) {"
        "  i = i + 1;"
        "  let inner = i * 10;"
        "  if (i == 3) continue;"
        "  if (i == 6) break;"
        "  total = total + inner;"
        "}"
        "print total;", // 10 + 20 + 40 + 50 = 120
        output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "120") != NULL);

    // 7. For loop with scoped initializer and increment
    assert(runAndCapture(
        "let fact = 1;"
        "for (let k = 1; k <= 5; k = k + 1) {"
        "  fact = fact * k;"
        "}"
        "print fact;",
        output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "120") != NULL);

    // 8. Runtime errors: undefined variable & invalid '+' operands
    assert(runAndCapture("print doesNotExist;", output, sizeof(output)) == INTERPRET_RUNTIME_ERROR);
    assert(runAndCapture("print \"abc\" + 123;", output, sizeof(output)) == INTERPRET_RUNTIME_ERROR);

    freeVM();
    printf("[PASS] vm.c\n");
}
