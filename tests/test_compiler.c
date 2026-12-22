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
        // [0..1] OP_CONSTANT 0 (1)
        // [2..3] OP_CONSTANT 1 (2)
        // [4..5] OP_CONSTANT 2 (3)
        // [6]    OP_MUL
        // [7]    OP_ADD
        // [8]    OP_PRINT
        // [9]    OP_RETURN
        assert(chunk.count == 10);
        assert(chunk.code[6] == OP_MUL);
        assert(chunk.code[7] == OP_ADD);
        assert(chunk.code[8] == OP_PRINT);
        assert(chunk.code[9] == OP_RETURN);

        freeChunk(&chunk);
    }

    // 2. Global variable declaration, read, and assignment
    {
        Chunk chunk;
        initChunk(&chunk);

        assert(compile("let x = 10; x = 20; print x;", &chunk) == true);
        freeChunk(&chunk);
    }

    // 3. Invalid syntax & invalid assignment target (canAssign check)
    {
        Chunk chunk;
        initChunk(&chunk);
        assert(compile("let a = 1; let b = 2; a + b = 3;", &chunk) == false);
        freeChunk(&chunk);

        initChunk(&chunk);
        assert(compile("print 1 + 2", &chunk) == false); // Missing ';'
        freeChunk(&chunk);
    }

    freeVM();
    printf("[PASS] compiler.c\n");
}
