#include "value.h"
#include "memory.h"
#include "object.h"
#include <stdio.h>

void initValueArray(ValueArray* array) {
	array->capacity = 0;
	array->count = 0;
	array->values = NULL;
}

void writeValueArray(ValueArray* array, Value value) {
	if (array->capacity < array->count + 1) {
		int new_capacity = GROW_CAPACITY(array->capacity);
		array->values = GROW_ARRAY(Value, array->values, array->capacity, new_capacity);
		array->capacity = new_capacity;
	}
	array->values[array->count] = value;
	array->count++;
}

void freeValueArray(ValueArray* array) {
	FREE_ARRAY(Value, array->values, array->capacity);
	initValueArray(array);
}

void printValue(Value value) {
	switch (value.type) {
		case VAL_BOOL: {
			printf(AS_BOOL(value) ? "true" : "false");
		} break;
		case VAL_NIL: {
			printf("nil");
		} break;
		case VAL_NUM: {
			printf("%g", AS_NUM(value));
		} break;
		case VAL_OBJ: {
			printObject(value);
		} break;
	}
}

bool valuesEqual(Value a, Value b) {
	if (a.type != b.type) {
		return false;
	}

	switch (a.type) {
		case VAL_BOOL: {
			return AS_BOOL(a) == AS_BOOL(b);
		} break;
		case VAL_NIL: {
			return true;
		} break;
		case VAL_NUM: {
			return AS_NUM(a) == AS_NUM(b);
		} break;
		case VAL_OBJ: {
			return AS_OBJ(a) == AS_OBJ(b);
		} break;
		default: {
			return false;
		}
	}
}
