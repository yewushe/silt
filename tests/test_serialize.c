#include "test_helpers.h"
#include <stdio.h>
#include <string.h>
#include "../src/compiler.h"
#include "../src/serialize.h"
#include "../src/vm.h"

void run_serialize_tests(void) {
    initVM();

    const char* sltcPath = "/tmp/silt_test_bundle.sltc";
    const char* badPath  = "/tmp/silt_test_corrupt.sltc";

    // 1. Compile script with numbers, strings, bools, nil, lists, maps, and functions
    const char* src =
        "fn square(x) { return x * x; }"
        "let cfg = { label: \"res\", active: true, empty: nil };"
        "if (cfg.active and cfg.empty == nil) {"
        "  print(cfg.label + \":\" + to_str(square(7)));"
        "}";

    ObjFunction* compiled = compile(src);
    assert(compiled != NULL);
    push(OBJ_VAL(compiled));
    assert(writeSltcFile(sltcPath, compiled) == true);
    pop();

    // 2. Reload from .sltc and execute in a fresh VM
    freeVM();
    initVM();

    ObjFunction* loaded = readSltcFile(sltcPath);
    assert(loaded != NULL);

    fflush(stdout);
    FILE* tmp = tmpfile();
    assert(tmp != NULL);
    int savedStdout = dup(fileno(stdout));
    dup2(fileno(tmp), fileno(stdout));

    InterpretResult res = interpretFunction(loaded);

    fflush(stdout);
    dup2(savedStdout, fileno(stdout));
    close(savedStdout);

    char output[1024];
    rewind(tmp);
    size_t n = fread(output, 1, sizeof(output) - 1, tmp);
    output[n] = '\0';
    fclose(tmp);

    assert(res == INTERPRET_OK);
    assert(strstr(output, "res:49") != NULL);

    // 3. Reject corrupted files (bad magic, unsupported version, truncated payload)
    {
        FILE* f = fopen(badPath, "wb");
        assert(f != NULL);
        fwrite("NOPE\x00\x01", 1, 6, f);
        fclose(f);
        assert(readSltcFile(badPath) == NULL);
    }
    {
        FILE* f = fopen(badPath, "wb");
        assert(f != NULL);
        fwrite("SLTC\x99\x00", 1, 6, f); // Bad major version
        fclose(f);
        assert(readSltcFile(badPath) == NULL);
    }
    {
        FILE* f = fopen(badPath, "wb");
        assert(f != NULL);
        fwrite("SLTC\x00\x01\x05\x00\x00\x00", 1, 10, f); // Claims 5 constants, EOF immediately
        fclose(f);
        assert(readSltcFile(badPath) == NULL);
    }

    remove(sltcPath);
    remove(badPath);

    freeVM();
    printf("[PASS] serialize.c\n");
}
