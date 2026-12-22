#include "test_helpers.h"

#include <stdio.h>
#include <string.h>

#include "../src/object.h"
#include "../src/table.h"
#include "../src/vm.h"

void run_table_tests(void) {
	initVM();

	Table table;
	initTable(&table);

	ObjString* k1 = copyString("alpha", 5);
	ObjString* k2 = copyString("beta", 4);
	ObjString* k3 = copyString("gamma", 5);

	// 1. Insert & lookup
	assert(tableSet(&table, k1, NUM_VAL(10.0)) == true);
	assert(tableSet(&table, k2, BOOL_VAL(true)) == true);
	assert(tableSet(&table, k1, NUM_VAL(99.0)) == false); // Overwrite existing

	Value out;
	assert(tableGet(&table, k1, &out) && approxEqual(AS_NUM(out), 99.0));
	assert(tableGet(&table, k2, &out) && AS_BOOL(out) == true);
	assert(!tableGet(&table, k3, &out));

	// 2. Tombstone deletion preserves probe chains
	assert(tableDelete(&table, k1) == true);
	assert(tableDelete(&table, k1) == false); // Already deleted
	assert(!tableGet(&table, k1, &out));
	assert(tableGet(&table, k2, &out) && AS_BOOL(out) == true);

	// Re-inserting into a tombstone slot works cleanly
	assert(tableSet(&table, k1, NUM_VAL(42.0)) == true);
	assert(tableGet(&table, k1, &out) && approxEqual(AS_NUM(out), 42.0));

	// 3. Force multiple table resizes (load factor > 0.75)
	for (int i = 0; i < 30; i++) {
		char name[16];
		int len = snprintf(name, sizeof(name), "key_%d", i);
		ObjString* key = copyString(name, len);
		tableSet(&table, key, NUM_VAL((double)i));
	}
	assert(table.capacity >= 64);

	for (int i = 0; i < 30; i++) {
		char name[16];
		int len = snprintf(name, sizeof(name), "key_%d", i);
		ObjString* key = copyString(name, len);
		assert(tableGet(&table, key, &out) && approxEqual(AS_NUM(out), (double)i));
	}

	// 4. tableAddAll copies entries cleanly
	Table copy;
	initTable(&copy);
	tableAddAll(&table, &copy);
	assert(tableGet(&copy, k1, &out) && approxEqual(AS_NUM(out), 42.0));

	freeTable(&copy);
	freeTable(&table);
	freeVM();
	printf("[PASS] table.c\n");
}
