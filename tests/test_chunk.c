#include "test_helpers.h"
#include "../src/chunk.h"

void run_chunk_tests(void) {
    Chunk chunk;
    initChunk(&chunk);
    assert(chunk.count == 0);
    assert(chunk.capacity == 0);
    assert(chunk.code == NULL);
    assert(chunk.lines == NULL);

    int c0 = addConstant(&chunk, NUM_VAL(42.5));
    int c1 = addConstant(&chunk, NUM_VAL(99.25));
    assert(c0 == 0);
    assert(c1 == 1);

    for (int i = 0; i < 12; i++) {
        writeChunk(&chunk, (uint8_t)(i % 2 == 0 ? OP_CONSTANT : OP_RETURN), 100 + i);
    }

    assert(chunk.count == 12);
    assert(chunk.capacity == 16);
    for (int i = 0; i < 12; i++) {
        assert(chunk.lines[i] == 100 + i);
    }

    freeChunk(&chunk);
    assert(chunk.count == 0);
    assert(chunk.capacity == 0);
    assert(chunk.code == NULL);
    assert(chunk.lines == NULL);

    printf("[PASS] chunk.c\n");
}
