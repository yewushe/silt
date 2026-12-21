#include "test_helpers.h"
#include "../src/compiler.h"

void run_compiler_tests(void) {
    // 1. Valid expression emits expected opcodes in postfix order: 1 + 2 * 3
    {
        Chunk chunk;
        initChunk(&chunk);

        assert(compile("1 + 2 * 3", &chunk) == true);
        // Bytecode should be:
        // [0..1] OP_CONSTANT 0 (1)
        // [2..3] OP_CONSTANT 1 (2)
        // [4..5] OP_CONSTANT 2 (3)
        // [6]    OP_MUL
        // [7]    OP_ADD
        // [8]    OP_RETURN
        assert(chunk.count == 9);
        assert(chunk.code[0] == OP_CONSTANT);
        assert(chunk.code[2] == OP_CONSTANT);
        assert(chunk.code[4] == OP_CONSTANT);
        assert(chunk.code[6] == OP_MUL);
        assert(chunk.code[7] == OP_ADD);
        assert(chunk.code[8] == OP_RETURN);

        freeChunk(&chunk);
    }

    // 2. Desugared != emits OP_EQ followed by OP_NOT
    {
        Chunk chunk;
        initChunk(&chunk);

        assert(compile("true != false", &chunk) == true);
        assert(chunk.count == 5);
        assert(chunk.code[0] == OP_TRUE);
        assert(chunk.code[1] == OP_FALSE);
        assert(chunk.code[2] == OP_EQ);
        assert(chunk.code[3] == OP_NOT);
        assert(chunk.code[4] == OP_RETURN);

        freeChunk(&chunk);
    }

    // 3. Invalid expressions return false without leaking memory
    {
        Chunk chunk;
        initChunk(&chunk);
        assert(compile("", &chunk) == false);
        freeChunk(&chunk);

        initChunk(&chunk);
        assert(compile("1 + (2 * 3", &chunk) == false);
        freeChunk(&chunk);

        initChunk(&chunk);
        assert(compile("1 2", &chunk) == false);
        freeChunk(&chunk);
    }

    printf("[PASS] compiler.c\n");
}
