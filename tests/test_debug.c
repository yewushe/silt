#include "test_helpers.h"
#include "../src/debug.h"

void run_debug_tests(void) {
    Chunk chunk;
    initChunk(&chunk);

    int c = addConstant(&chunk, NUM_VAL(1.23));
    writeChunk(&chunk, OP_CONSTANT, 10); // offset 0..1 (2 bytes)
    writeChunk(&chunk, (uint8_t)c, 10);
    writeChunk(&chunk, OP_NEG, 10);      // offset 2 (1 byte)
    writeChunk(&chunk, OP_ADD, 11);      // offset 3 (1 byte)
    writeChunk(&chunk, OP_SUB, 11);      // offset 4 (1 byte)
    writeChunk(&chunk, OP_MUL, 11);      // offset 5 (1 byte)
    writeChunk(&chunk, OP_DIV, 11);      // offset 6 (1 byte)
    writeChunk(&chunk, 255, 12);         // offset 7 (unknown opcode -> 1 byte)
    writeChunk(&chunk, OP_RETURN, 12);   // offset 8 (1 byte)

    assert(disassembleInstruction(&chunk, 0) == 2);
    assert(disassembleInstruction(&chunk, 2) == 3);
    assert(disassembleInstruction(&chunk, 7) == 8);
    assert(disassembleInstruction(&chunk, 8) == 9);

    freeChunk(&chunk);
    printf("[PASS] debug.c\n");
}
