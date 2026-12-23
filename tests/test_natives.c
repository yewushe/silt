#include "test_helpers.h"
#include <stdio.h>
#include <string.h>
#include "../src/vm.h"

void run_natives_tests(void) {
    initVM();

    char output[16384];

    // 1. print, len, trim, to_num, to_str, clock
    assert(runAndCapture(
        "print(len(\"hello\"));"
        "print(trim(\"  abc  \"));"
        "print(to_num(\"3.5\") + 1.5);"
        "print(to_num(\"not_a_number\") == nil);"
        "print(to_str(123) + \"!\");"
        "print(to_str(false));"
        "print(to_str(nil));"
        "print(clock() >= 0);",
        output, sizeof(output)) == INTERPRET_OK);

    assert(strstr(output, "5") != NULL);
    assert(strstr(output, "abc") != NULL);
    assert(strstr(output, "5") != NULL);
    assert(strstr(output, "true") != NULL);
    assert(strstr(output, "123!") != NULL);
    assert(strstr(output, "false") != NULL);
    assert(strstr(output, "nil") != NULL);

    // 2. write_file & read_file
    assert(runAndCapture(
        "let ok = write_file(\"/tmp/silt_unit_io.txt\", \"test_payload\");"
        "print(ok);"
        "print(read_file(\"/tmp/silt_unit_io.txt\"));"
        "print(read_file(\"/tmp/silt_nonexistent_file_xyz.txt\") == nil);",
        output, sizeof(output)) == INTERPRET_OK);

    assert(strstr(output, "true") != NULL);
    assert(strstr(output, "test_payload") != NULL);

    remove("/tmp/silt_unit_io.txt");

    freeVM();
    printf("[PASS] natives.c\n");
}
