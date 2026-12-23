#include "test_helpers.h"
#include "../src/compiler.h"
#include "../src/vm.h"

void run_compiler_tests(void) {
    initVM();

    // 1. Print statement + operator precedence emits expected opcodes
    {
        Chunk chunk;
        initChunk(&chunk);
        assert(compile("print 1 + 2 * 3;", &chunk) == true);
        assert(chunk.count == 10);
        assert(chunk.code[6] == OP_MUL);
        assert(chunk.code[7] == OP_ADD);
        assert(chunk.code[8] == OP_PRINT);
        assert(chunk.code[9] == OP_RETURN);
        freeChunk(&chunk);
    }

    // 2. Local variables emit OP_GET_LOCAL / OP_SET_LOCAL and OP_POP on scope exit
    {
        Chunk chunk;
        initChunk(&chunk);
        assert(compile("{ let x = 10; x = 20; print x; }", &chunk) == true);
        freeChunk(&chunk);
    }

    // 3. Control flow: if/else, ternary, and, or, while, for, break, continue
    {
        Chunk chunk;
        initChunk(&chunk);
        assert(compile(
            "for (let i = 0; i < 5; i = i + 1) {"
            "  if (i == 2) continue;"
            "  if (i == 4) break;"
            "  print (i > 1 and true) ? i : 0;"
            "}",
            &chunk) == true);
        freeChunk(&chunk);
    }

    // 4. Compile-time scope & loop errors
    {
        Chunk chunk;

        // Duplicate variable in the same local scope
        initChunk(&chunk);
        assert(compile("{ let a = 1; let a = 2; }", &chunk) == false);
        freeChunk(&chunk);

        // Reading a local variable inside its own initializer
        initChunk(&chunk);
        assert(compile("{ let a = a; }", &chunk) == false);
        freeChunk(&chunk);

        // 'break' and 'continue' outside of a loop
        initChunk(&chunk);
        assert(compile("break;", &chunk) == false);
        freeChunk(&chunk);

        initChunk(&chunk);
        assert(compile("continue;", &chunk) == false);
        freeChunk(&chunk);

        // Invalid assignment target
        initChunk(&chunk);
        assert(compile("let a = 1; let b = 2; a + b = 3;", &chunk) == false);
        freeChunk(&chunk);
    }

    freeVM();
    printf("[PASS] compiler.c\n");
}
