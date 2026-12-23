#include "test_helpers.h"

int main(void) {
    run_memory_tests();
    run_value_tests();
    run_chunk_tests();
    run_debug_tests();
    run_vm_tests();
    run_lexer_tests();
    run_compiler_tests();
    run_object_tests();
    run_table_tests();
    run_natives_tests();
    
    printf("\nAll tests passed!\n");
    return 0;
}
