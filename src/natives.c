#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "memory.h"
#include "natives.h"
#include "object.h"
#include "table.h"
#include "value.h"
#include "vm.h"

static void defineNative(const char* name, NativeFn function) {
	push(OBJ_VAL(copyString(name, (int)strlen(name))));
	push(OBJ_VAL(newNative(function)));
	tableSet(&vm.globals, AS_STRING(vm.stack[0]), vm.stack[1]);
	pop();
	pop();
}

static Value clockNative(int argCount, Value* args) {
	(void)argCount;
	(void)args;
	return NUM_VAL((double)clock() / CLOCKS_PER_SEC);
}

static Value printNative(int argCount, Value* args) {
	for (int i = 0; i < argCount; i++) {
		if (i > 0) printf(" ");
		printValue(args[i]);
	}
	printf("\n");
	return NIL_VAL;
}

static Value lenNative(int argCount, Value* args) {
	if (argCount != 1 || !IS_STRING(args[0])) {
		return NIL_VAL;
	}
	return NUM_VAL((double)AS_STRING(args[0])->length);
}

static Value toNumNative(int argCount, Value* args) {
	if (argCount != 1) return NIL_VAL;
	if (IS_NUM(args[0])) return args[0];
	if (IS_BOOL(args[0])) return NUM_VAL(AS_BOOL(args[0]) ? 1.0 : 0.0);
	if (IS_STRING(args[0])) {
		char* end = NULL;
		double val = strtod(AS_CSTRING(args[0]), &end);
		if (end != AS_CSTRING(args[0]) && *end == '\0') {
			return NUM_VAL(val);
		}
	}
	return NIL_VAL;
}

static Value toStrNative(int argCount, Value* args) {
	if (argCount != 1) return NIL_VAL;
	if (IS_STRING(args[0])) return args[0];
	if (IS_NIL(args[0])) return OBJ_VAL(copyString("nil", 3));
	if (IS_BOOL(args[0])) {
		return AS_BOOL(args[0])
			? OBJ_VAL(copyString("true", 4))
			: OBJ_VAL(copyString("false", 5));
	}
	if (IS_NUM(args[0])) {
		char buf[64];
		int len = snprintf(buf, sizeof(buf), "%g", AS_NUM(args[0]));
		return OBJ_VAL(copyString(buf, len));
	}
	return OBJ_VAL(copyString("<object>", 8));
}

static Value trimNative(int argCount, Value* args) {
	if (argCount != 1 || !IS_STRING(args[0])) return NIL_VAL;
	ObjString* str = AS_STRING(args[0]);
	int start = 0;
	int end = str->length;

	while (start < end && isspace((unsigned char)str->chars[start])) start++;
	while (end > start && isspace((unsigned char)str->chars[end - 1])) end--;

	return OBJ_VAL(copyString(str->chars + start, end - start));
}

static Value readFileNative(int argCount, Value* args) {
	if (argCount != 1 || !IS_STRING(args[0])) return NIL_VAL;
	FILE* file = fopen(AS_CSTRING(args[0]), "rb");
	if (file == NULL) return NIL_VAL;

	fseek(file, 0L, SEEK_END);
	long size = ftell(file);
	if (size < 0) {
		fclose(file);
		return NIL_VAL;
	}
	rewind(file);

	char* buf = ALLOCATE(char, (size_t)size + 1);
	size_t bytesRead = fread(buf, 1, (size_t)size, file);
	buf[bytesRead] = '\0';
	fclose(file);

	return OBJ_VAL(takeString(buf, (int)bytesRead));
}

static Value writeFileNative(int argCount, Value* args) {
	if (argCount != 2 || !IS_STRING(args[0]) || !IS_STRING(args[1])) {
		return BOOL_VAL(false);
	}
	FILE* file = fopen(AS_CSTRING(args[0]), "wb");
	if (file == NULL) return BOOL_VAL(false);

	ObjString* content = AS_STRING(args[1]);
	size_t written = fwrite(content->chars, 1, (size_t)content->length, file);
	fclose(file);
	return BOOL_VAL(written == (size_t)content->length);
}

static Value exitNative(int argCount, Value* args) {
	int code = (argCount >= 1 && IS_NUM(args[0])) ? (int)AS_NUM(args[0]) : 0;
	exit(code);
	return NIL_VAL;
}

void registerNatives(void) {
	defineNative("clock",      clockNative);
	defineNative("print",      printNative);
	defineNative("len",        lenNative);
	defineNative("to_num",     toNumNative);
	defineNative("to_str",     toStrNative);
	defineNative("trim",       trimNative);
	defineNative("read_file",  readFileNative);
	defineNative("write_file", writeFileNative);
	defineNative("exit",       exitNative);
}
