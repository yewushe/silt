#ifndef TEST_HELPERS_H
#define TEST_HELPERS_H

#define _POSIX_C_SOURCE 200809L

#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

#include "../src/chunk.h"
#include "../src/vm.h"

static inline bool approxEqual(double a, double b) {
    return fabs(a - b) < 1e-6;
}

static inline InterpretResult runAndCapture(const char* source, char* outBuf, size_t bufSize) {
    fflush(stdout);
    FILE* tmp = tmpfile();
    assert(tmp != NULL);

    int savedStdout = dup(fileno(stdout));
    dup2(fileno(tmp), fileno(stdout));

    InterpretResult res = interpret(source);

    fflush(stdout);
    dup2(savedStdout, fileno(stdout));
    close(savedStdout);

    rewind(tmp);
    size_t n = fread(outBuf, 1, bufSize - 1, tmp);
    outBuf[n] = '\0';
    fclose(tmp);

    return res;
}

void run_memory_tests(void);
void run_value_tests(void);
void run_chunk_tests(void);
void run_debug_tests(void);
void run_lexer_tests(void);
void run_compiler_tests(void);
void run_vm_tests(void);
void run_object_tests(void);
void run_table_tests(void);
void run_natives_tests(void);
void run_gc_tests(void);
void run_serialize_tests(void);

#endif // TEST_HELPERS_H
