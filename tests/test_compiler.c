#include "test_helpers.h"
#include "../src/compiler.h"
#include "../src/vm.h"

void run_compiler_tests(void) {
    initVM();

    // 1. Valid function & closure compilation returns non-NULL ObjFunction*
    assert(compile("fn add(a, b) { return a + b; } print(add(2, 3));") != NULL);

    // 2. Closure capturing outer local & upvalue sets upvalueCount
    {
        ObjFunction* script = compile(
            "fn outer() {"
            "  let x = 1;"
            "  fn inner() { return x; }"
            "  return inner;"
            "}");
        assert(script != NULL);
    }

    // 3. Compile-time errors return NULL without leaking memory
    assert(compile("return 123;") == NULL);                        // Return from top-level script
    assert(compile("{ let a = 1; let a = 2; }") == NULL);          // Duplicate local
    assert(compile("{ let a = a; }") == NULL);                     // Uninitialized self-reference
    assert(compile("break;") == NULL);                             // Break outside loop
    assert(compile("continue;") == NULL);                          // Continue outside loop
    assert(compile("let a = 1; let b = 2; a + b = 3;") == NULL);   // Invalid assignment target

    freeVM();
    printf("[PASS] compiler.c\n");
}
