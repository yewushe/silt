#include <string.h>
#include "test_helpers.h"
#include "../src/vm.h"

void run_vm_tests(void) {
    initVM();

    push(10.0);
    push(20.0);
    assert(approxEqual(pop(), 20.0));
    assert(approxEqual(pop(), 10.0));

    char output[4096];

    // Subtraction order: 10 - 3 = 7
    {
        Chunk chunk;
        initChunk(&chunk);
        int a = addConstant(&chunk, 10.0);
        int b = addConstant(&chunk, 3.0);
        writeChunk(&chunk, OP_CONSTANT, 1);
        writeChunk(&chunk, (uint8_t)a, 1);
        writeChunk(&chunk, OP_CONSTANT, 1);
        writeChunk(&chunk, (uint8_t)b, 1);
        writeChunk(&chunk, OP_SUB, 1);
        writeChunk(&chunk, OP_RETURN, 1);

        assert(runAndCapture(&chunk, output, sizeof(output)) == INTERPRET_OK);
        assert(strstr(output, "7") != NULL);
        assert(strstr(output, "-7") == NULL);
        freeChunk(&chunk);
    }

    // Division & multiplication: (20 / 4) * 3 = 15
    {
        Chunk chunk;
        initChunk(&chunk);
        int c20 = addConstant(&chunk, 20.0);
        int c4  = addConstant(&chunk, 4.0);
        int c3  = addConstant(&chunk, 3.0);
        writeChunk(&chunk, OP_CONSTANT, 2);
        writeChunk(&chunk, (uint8_t)c20, 2);
        writeChunk(&chunk, OP_CONSTANT, 2);
        writeChunk(&chunk, (uint8_t)c4, 2);
        writeChunk(&chunk, OP_DIV, 2);
        writeChunk(&chunk, OP_CONSTANT, 2);
        writeChunk(&chunk, (uint8_t)c3, 2);
        writeChunk(&chunk, OP_MUL, 2);
        writeChunk(&chunk, OP_RETURN, 2);

        assert(runAndCapture(&chunk, output, sizeof(output)) == INTERPRET_OK);
        assert(strstr(output, "15") != NULL);
        freeChunk(&chunk);
    }

    // Compound expression: -((1.2 + 3.4) / 5.6) = -0.821429
    {
        Chunk chunk;
        initChunk(&chunk);
        int c1 = addConstant(&chunk, 1.2);
        int c2 = addConstant(&chunk, 3.4);
        int c3 = addConstant(&chunk, 5.6);
        writeChunk(&chunk, OP_CONSTANT, 3);
        writeChunk(&chunk, (uint8_t)c1, 3);
        writeChunk(&chunk, OP_CONSTANT, 3);
        writeChunk(&chunk, (uint8_t)c2, 3);
        writeChunk(&chunk, OP_ADD, 3);
        writeChunk(&chunk, OP_CONSTANT, 3);
        writeChunk(&chunk, (uint8_t)c3, 3);
        writeChunk(&chunk, OP_DIV, 3);
        writeChunk(&chunk, OP_NEG, 3);
        writeChunk(&chunk, OP_RETURN, 3);

        assert(runAndCapture(&chunk, output, sizeof(output)) == INTERPRET_OK);
        assert(strstr(output, "-0.821429") != NULL);
        freeChunk(&chunk);
    }

    freeVM();
    printf("[PASS] vm.c\n");
}
