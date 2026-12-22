#include "test_helpers.h"

#include <stdlib.h>
#include <string.h>
#include "../src/memory.h"
#include "../src/object.h"
#include "../src/vm.h"

void run_object_tests(void) {
	initVM();

	// 1. String interning: identical strings share the exact same pointer
	ObjString* s1 = copyString("hello", 5);
	ObjString* s2 = copyString("hello", 5);
	ObjString* s3 = copyString("world", 5);

	assert(s1 == s2);
	assert(s1 != s3);
	assert(s1->length == 5);
	assert(strcmp(s1->chars, "hello") == 0);
	assert(s1->hash == s2->hash);
	assert(s1->hash != s3->hash);

	// 2. takeString deduplicates & frees owned buffer if already interned
	char* buf1 = ALLOCATE(char, 6);
	memcpy(buf1, "hello", 6);
	ObjString* taken1 = takeString(buf1, 5);
	assert(taken1 == s1); // Must reuse s1 and free buf1 without leaking

	char* buf2 = ALLOCATE(char, 4);
	memcpy(buf2, "new", 4);
	ObjString* taken2 = takeString(buf2, 3);
	assert(strcmp(taken2->chars, "new") == 0);
	assert(copyString("new", 3) == taken2);

	// 3. Value macros & valuesEqual
	Value v1 = OBJ_VAL(s1);
	Value v2 = OBJ_VAL(s2);
	Value v3 = OBJ_VAL(s3);
	assert(IS_OBJ(v1));
	assert(IS_STRING(v1));
	assert(valuesEqual(v1, v2));
	assert(!valuesEqual(v1, v3));

	freeVM();
	printf("[PASS] object.c\n");
}
