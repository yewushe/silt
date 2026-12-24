#include "test_helpers.h"
#include "../src/memory.h"
#include "../src/object.h"
#include "../src/vm.h"
#include <string.h>

void run_gc_tests(void) {
    initVM();

    // 1. Unreachable objects are freed & bytesAllocated drops after collectGarbage()
    for (int i = 0; i < 100; i++) {
        ObjList* tempList = newList();
        push(OBJ_VAL(tempList));
        appendToList(tempList, NUM_VAL((double)i));
        appendToList(tempList, OBJ_VAL(copyString("ephemeral_gc_string", 19)));
        pop(); // No longer rooted
    }

    size_t beforeGC = vm.bytesAllocated;
    collectGarbage();
    size_t afterGC = vm.bytesAllocated;
    assert(afterGC < beforeGC);

    // 2. Reachable objects (globals, nested lists/maps, closures) survive GC intact
    char output[4096];
    assert(runAndCapture(
        "fn makeHolder() {"
        "  let secret = { tag: \"survive\", nums: [1, 2, 3] };"
        "  fn get() { return secret.tag + \":\" + to_str(secret.nums[2]); }"
        "  return get;"
        "}"
        "let holder = makeHolder();"
        "for (let i = 0; i < 200; i = i + 1) {"
        "  let junk = [i, { k: \"temp_\" + to_str(i) }];"
        "}"
        "print(holder());",
        output, sizeof(output)) == INTERPRET_OK);
    assert(strstr(output, "survive:3") != NULL);

    collectGarbage();

    freeVM();
    printf("[PASS] gc (memory.c)\n");
}
