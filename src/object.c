#include <stdio.h>
#include <string.h>

#include "object.h"
#include "memory.h"
#include "value.h"
#include "vm.h"
#include "table.h"

#define ALLOCATE_OBJ(type, objectType) \
	(type*)allocateObject(sizeof(type), objectType)

static Obj* allocateObject(size_t size, ObjType type) {
	Obj* object = (Obj*)reallocate(NULL, 0, size);
	object->type = type;
	object->isMarked = false;
	object->next = vm.objects;
	vm.objects = object;

#ifdef DEBUG_LOG_GC
	printf("%p allocate %zu for %d\n", (void*)object, size, type);
#endif

	return object;
}

static uint32_t hashString(const char* key, int length) {
	uint32_t hash = 2166136261u;
	for (int i = 0; i < length; i++) {
		hash ^= (uint8_t)key[i];
		hash *= 16777619;
	}
	return hash;
}

static ObjString* allocateString(char* chars, int length, uint32_t hash) {
	ObjString* string = ALLOCATE_OBJ(ObjString, OBJ_STRING);
	string->length = length;
	string->chars = chars;
	string->hash = hash;

	push(OBJ_VAL(string));
	tableSet(&vm.strings, string, NIL_VAL);
	pop();

	return string;
}

ObjString* takeString(char* chars, int length) {
	uint32_t hash = hashString(chars, length);
	ObjString* interned = tableFindString(&vm.strings, chars, length, hash);
	if (interned != NULL) {
		FREE_ARRAY(char, chars, length + 1);
		return interned;
	}
	return allocateString(chars, length, hash);
}

ObjString* copyString(const char* chars, int length) {
	uint32_t hash = hashString(chars, length);
	ObjString* interned = tableFindString(&vm.strings, chars, length, hash);
	if (interned != NULL) {
		return interned;
	}

	char* heapChars = ALLOCATE(char, length + 1);
	memcpy(heapChars, chars, (size_t)length);
	heapChars[length] = '\0';
	return allocateString(heapChars, length, hash);
}

ObjFunction* newFunction(void) {
	ObjFunction* function = ALLOCATE_OBJ(ObjFunction, OBJ_FUNCTION);
	function->arity = 0;
	function->upvalueCount = 0;
	function->name = NULL;
	initChunk(&function->chunk);
	return function;
}

ObjNative* newNative(NativeFn function) {
	ObjNative* native = ALLOCATE_OBJ(ObjNative, OBJ_NATIVE);
	native->function = function;
	return native;
}

ObjClosure* newClosure(ObjFunction* function) {
	ObjUpvalue** upvalues = ALLOCATE(ObjUpvalue*, function->upvalueCount);
	for (int i = 0; i < function->upvalueCount; i++) {
		upvalues[i] = NULL;
	}

	ObjClosure* closure = ALLOCATE_OBJ(ObjClosure, OBJ_CLOSURE);
	closure->function = function;
	closure->upvalues = upvalues;
	closure->upvalueCount = function->upvalueCount;
	return closure;
}

ObjUpvalue* newUpvalue(Value* slot) {
	ObjUpvalue* upvalue = ALLOCATE_OBJ(ObjUpvalue, OBJ_UPVALUE);
	upvalue->closed = NIL_VAL;
	upvalue->location = slot;
	upvalue->next = NULL;
	return upvalue;
}

ObjList* newList(void) {
	ObjList* list = ALLOCATE_OBJ(ObjList, OBJ_LIST);
	list->count = 0;
	list->capacity = 0;
	list->items = NULL;
	return list;
}

ObjMap* newMap(void) {
	ObjMap* map = ALLOCATE_OBJ(ObjMap, OBJ_MAP);
	initTable(&map->table);
	return map;
}

void appendToList(ObjList* list, Value value) {
	if (list->capacity < list->count + 1) {
		int oldCapacity = list->capacity;
		list->capacity = GROW_CAPACITY(oldCapacity);
		list->items = GROW_ARRAY(Value, list->items, oldCapacity, list->capacity);
	}
	list->items[list->count] = value;
	list->count++;
}

static void printMap(ObjMap* map) {
	printf("{");
	bool first = true;
	for (int i = 0; i < map->table.capacity; i++) {
		Entry* entry = &map->table.entries[i];
		if (entry->key != NULL) {
			if (!first) printf(", ");
			printf("\"%s\": ", entry->key->chars);
			printValue(entry->value);
			first = false;
		}
	}
	printf("}");
}

static void printList(ObjList* list) {
	printf("[");
	for (int i = 0; i < list->count; i++) {
		if (i > 0) printf(", ");
		printValue(list->items[i]);
	}
	printf("]");
}

static void printFunction(ObjFunction* function) {
	if (function->name == NULL) {
		printf("<script>");
		return;
	}
	printf("<fn %s>", function->name->chars);
}

void printObject(Value value) {
	switch (OBJ_TYPE(value)) {
		case OBJ_FUNCTION: {
			printFunction(AS_FUNCTION(value));
		}	break;
		case OBJ_STRING: {
			printf("%s", AS_CSTRING(value));
		}	break;
		case OBJ_NATIVE: {
			printf("<native fn>");
		}	break;
		case OBJ_CLOSURE: {
			printFunction(AS_CLOSURE(value)->function);
		}	break;
		case OBJ_UPVALUE: {
			printf("upvalue");
		} break;
		case OBJ_LIST: {
			printList(AS_LIST(value));
		} break;
		case OBJ_MAP: {
			printMap(AS_MAP(value));
		} break;
	}
}

