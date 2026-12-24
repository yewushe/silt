
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "natives.h"
#include "vm.h"
#include "compiler.h"
#include "memory.h"
#include "object.h"
#include "serialize.h"

VM vm;

static void resetStack(void) {
	vm.stackTop = vm.stack;
	vm.frameCount = 0;
	vm.openUpvalues = NULL;
}

static void runtimeError(const char* format, ...) {
	va_list args;
	va_start(args, format);
	vfprintf(stderr, format, args);
	va_end(args);
	fputs("\n", stderr);

	for (int i = vm.frameCount - 1; i >= 0; i--) {
		CallFrame* frame = &vm.frames[i];
		ObjFunction* function = frame->closure->function;
		size_t instruction = frame->ip - function->chunk.code - 1;
		fprintf(stderr, "[line %d] in ", function->chunk.lines[instruction]);
		if (function->name == NULL) {
			fprintf(stderr, "script\n");
		} else {
			fprintf(stderr, "%s()\n", function->name->chars);
		}
	}
	resetStack();
}

static Value peek(int distance) {
	return vm.stackTop[-1 - distance];
}

static bool isFalsey(Value value) {
	return IS_NIL(value) || (IS_BOOL(value) && !AS_BOOL(value));
}

static void concatenate(void) {
	ObjString* b = AS_STRING(peek(0));
	ObjString* a = AS_STRING(peek(1));

	int length = a->length + b->length;
	char* chars = ALLOCATE(char, length + 1);
	memcpy(chars, a->chars, (size_t)a->length);
	memcpy(chars + a->length, b->chars, (size_t)b->length);
	chars[length] = '\0';

	ObjString* result = takeString(chars, length);
	pop();
	pop();
	push(OBJ_VAL(result));
}

static bool call(ObjClosure* closure, int argCount) {
	if (argCount != closure->function->arity) {
		runtimeError("Expected %d arguments but got %d.", closure->function->arity, argCount);
		return false;
	}

	if (vm.frameCount == FRAMES_MAX) {
		runtimeError("Stack overflow.");
		return false;
	}

	CallFrame* frame = &vm.frames[vm.frameCount++];
	frame->closure = closure;
	frame->ip = closure->function->chunk.code;
	frame->slots = vm.stackTop - argCount - 1;
	return true;
}

static bool callValue(Value callee, int argCount) {
	if (IS_OBJ(callee)) {
		switch (OBJ_TYPE(callee)) {
			case OBJ_CLOSURE: {
				return call(AS_CLOSURE(callee), argCount);
			} break;
			case OBJ_NATIVE: {
				NativeFn native = AS_NATIVE(callee);
				Value result = native(argCount, vm.stackTop - argCount);
				vm.stackTop -= argCount + 1;
				push(result);
				return true;
			} break;
			default: {
				break;
			}
		}
	}
	runtimeError("Can only call functions and classes.");
	return false;
}

static ObjUpvalue* captureUpvalue(Value* local) {
	ObjUpvalue* prevUpvalue = NULL;
	ObjUpvalue* upvalue = vm.openUpvalues;
	while (upvalue != NULL && upvalue->location > local) {
		prevUpvalue = upvalue;
		upvalue = upvalue->next;
	}

	if (upvalue != NULL && upvalue->location == local) {
		return upvalue;
	}

	ObjUpvalue* createdUpvalue = newUpvalue(local);
	createdUpvalue->next = upvalue;

	if (prevUpvalue == NULL) {
		vm.openUpvalues = createdUpvalue;
	} else {
		prevUpvalue->next = createdUpvalue;
	}

	return createdUpvalue;
}

static void closeUpvalues(Value* last) {
	while (vm.openUpvalues != NULL && vm.openUpvalues->location >= last) {
		ObjUpvalue* upvalue = vm.openUpvalues;
		upvalue->closed = *upvalue->location;
		upvalue->location = &upvalue->closed;
		vm.openUpvalues = upvalue->next;
	}
}

static bool isValidListIndex(ObjList* list, Value indexVal, int* outIndex) {
	if (!IS_NUM(indexVal)) {
		runtimeError("List index must be a number.");
		return false;
	}
	double num = AS_NUM(indexVal);
	if (floor(num) != num) {
		runtimeError("List index must be an integer.");
		return false;
	}
	int idx = (int)num;
	if (idx < 0 || idx >= list->count) {
		runtimeError("List index %d out of bounds for length %d.", idx, list->count);
		return false;
	}
	*outIndex = idx;
	return true;
}

static char* readImportSource(const char* path) {
	FILE* file = fopen(path, "rb");
	if (file == NULL) return NULL;

	fseek(file, 0L, SEEK_END);
	long size = ftell(file);
	if (size < 0) {
		fclose(file);
		return NULL;
	}
	rewind(file);

	char* buffer = (char*)malloc((size_t)size + 1);
	if (buffer == NULL) {
		fclose(file);
		return NULL;
	}

	size_t bytesRead = fread(buffer, 1, (size_t)size, file);
	fclose(file);
	buffer[bytesRead] = '\0';
	return buffer;
}

static InterpretResult run(void) {
	CallFrame* frame = &vm.frames[vm.frameCount - 1];

#define READ_BYTE() (*frame->ip++)
#define READ_SHORT() \
	(frame->ip += 2, (uint16_t)((frame->ip[-2] << 8) | frame->ip[-1]))
#define READ_CONSTANT() (frame->closure->function->chunk.constants.values[READ_BYTE()])
#define READ_STRING() AS_STRING(READ_CONSTANT())
#define BINARY_OP(valueType, op) \
	do { \
		if (!IS_NUM(peek(0)) || !IS_NUM(peek(1))) { \
			runtimeError("Operands must be numbers."); \
			return INTERPRET_RUNTIME_ERROR; \
		} \
		double b = AS_NUM(pop()); \
		double a = AS_NUM(pop()); \
		push(valueType(a op b)); \
	} while (false)

	for (;;) {
		#ifdef DEBUG_TRACE_EXECUTION
			printf("          ");
			for (Value* slot = vm.stack; slot < vm.stackTop; slot++) {
				printf("[ ");
				printValue(*slot);
				printf(" ]");
			}
			printf("\n");
			disassembleInstruction(&frame->closure->function->chunk, (int)(frame->ip - frame->closure->function->chunk.code));
		#endif

		uint8_t instruction = READ_BYTE();

		switch (instruction) {
			case OP_CONSTANT: {
				push(READ_CONSTANT());
			} break;
			case OP_NIL: {
				push(NIL_VAL);
			} break;
			case OP_TRUE: {
				push(BOOL_VAL(true));
			} break;
			case OP_FALSE: {
				push(BOOL_VAL(false));
			} break;
			case OP_EQ: {
				Value b = pop();
				Value a = pop();
				push(BOOL_VAL(valuesEqual(a, b)));
			} break;
			case OP_GT: {
				BINARY_OP(BOOL_VAL, >);
			} break;
			case OP_LT: {
				BINARY_OP(BOOL_VAL, <);
			} break;
			case OP_ADD: {
				if (IS_STRING(peek(0)) && IS_STRING(peek(1))) {
					concatenate();
				} else if (IS_NUM(peek(0)) && IS_NUM(peek(1))) {
					double b = AS_NUM(pop());
					double a = AS_NUM(pop());
					push(NUM_VAL(a + b));
				} else {
					runtimeError("Operands must be two numbers or two strings.");
					return INTERPRET_RUNTIME_ERROR;
				}
			} break;
			case OP_SUB: {
				BINARY_OP(NUM_VAL, -);
			} break;
			case OP_MUL: {
				BINARY_OP(NUM_VAL, *);
			} break;
			case OP_DIV: {
				BINARY_OP(NUM_VAL, /);
			} break;
			case OP_MOD: {
				if (!IS_NUM(peek(0)) || !IS_NUM(peek(1))) {
					runtimeError("Operands must be numbers.");
					return INTERPRET_RUNTIME_ERROR;
				}
				double b = AS_NUM(pop());
				double a = AS_NUM(pop());
				push(NUM_VAL(fmod(a, b)));
			} break;
			case OP_NOT: {
				push(BOOL_VAL(isFalsey(pop())));
			} break;
			case OP_NEG: {
				if (!IS_NUM(peek(0))) {
					runtimeError("Operand must be a number.");
					return INTERPRET_RUNTIME_ERROR;
				}
				push(NUM_VAL(-AS_NUM(pop())));
			} break;
			case OP_POP: {
				pop();
			} break;
			case OP_DEFINE_GLOBAL: {
				ObjString* name = READ_STRING();
				tableSet(&vm.globals, name, peek(0));
				pop();
			} break;
			case OP_GET_GLOBAL: {
				ObjString* name = READ_STRING();
				Value value;
				if (!tableGet(&vm.globals, name, &value)) {
					runtimeError("Undefined variable '%s'.", name->chars);
					return INTERPRET_RUNTIME_ERROR;
				}
				push(value);
			} break;
			case OP_SET_GLOBAL: {
				ObjString* name = READ_STRING();
				if (tableSet(&vm.globals, name, peek(0))) {
					tableDelete(&vm.globals, name);
					runtimeError("Undefined variable '%s'.", name->chars);
					return INTERPRET_RUNTIME_ERROR;
				}
			} break;
			case OP_GET_LOCAL: {
				uint8_t slot = READ_BYTE();
				push(frame->slots[slot]);
			} break;
			case OP_SET_LOCAL: {
				uint8_t slot = READ_BYTE();
				frame->slots[slot] = peek(0);
			} break;
			case OP_JUMP: {
				uint16_t offset = READ_SHORT();
				frame->ip += offset;
			} break;
			case OP_JUMP_IF_FALSE: {
				uint16_t offset = READ_SHORT();
				if (isFalsey(peek(0))) {
					frame->ip += offset;
				}
			} break;
			case OP_LOOP: {
				uint16_t offset = READ_SHORT();
				frame->ip -= offset;
			} break;
			case OP_CALL: {
				uint8_t argCount = READ_BYTE();
				if (!callValue(peek(argCount), argCount)) {
					return INTERPRET_RUNTIME_ERROR;
				}
				frame = &vm.frames[vm.frameCount - 1];
			} break;
			case OP_GET_UPVALUE: {
				uint8_t slot = READ_BYTE();
				push(*frame->closure->upvalues[slot]->location);
			} break;
			case OP_SET_UPVALUE: {
				uint8_t slot = READ_BYTE();
				*frame->closure->upvalues[slot]->location = peek(0);
			} break;
			case OP_CLOSE_UPVALUE: {
				closeUpvalues(vm.stackTop - 1);
				pop();
			} break;
			case OP_CLOSURE: {
				ObjFunction* function = AS_FUNCTION(READ_CONSTANT());
				ObjClosure* closure = newClosure(function);
				push(OBJ_VAL(closure));
				for (int i = 0; i < closure->upvalueCount; i++) {
					uint8_t isLocal = READ_BYTE();
					uint8_t index = READ_BYTE();
					if (isLocal) {
						closure->upvalues[i] = captureUpvalue(frame->slots + index);
					} else {
						closure->upvalues[i] = frame->closure->upvalues[index];
					}
				}
			} break;
			case OP_BUILD_LIST: {
				uint8_t itemCount = READ_BYTE();
				ObjList* list = newList();
				push(OBJ_VAL(list)); // Keep rooted during appendToList allocations
				for (int i = itemCount; i >= 1; i--) {
					appendToList(list, peek(i));
				}
				vm.stackTop -= itemCount + 1;
				push(OBJ_VAL(list));
			} break;
			case OP_INDEX_GET: {
				Value index = peek(0);
				Value target = peek(1);
				if (IS_LIST(target)) {
					ObjList* list = AS_LIST(target);
					int idx;
					if (!isValidListIndex(list, index, &idx)) {
						return INTERPRET_RUNTIME_ERROR;
					}
					pop();
					pop();
					push(list->items[idx]);
				} else if (IS_MAP(target)) {
					if (!IS_STRING(index)) {
						runtimeError("Map key must be a string.");
						return INTERPRET_RUNTIME_ERROR;
					}
					ObjMap* map = AS_MAP(target);
					Value val = NIL_VAL;
					tableGet(&map->table, AS_STRING(index), &val);
					pop();
					pop();
					push(val);
				} else {
					runtimeError("Only lists and maps can be indexed.");
					return INTERPRET_RUNTIME_ERROR;
				}
			} break;
			case OP_INDEX_SET: {
				Value val = peek(0);
				Value index = peek(1);
				Value target = peek(2);
				if (IS_LIST(target)) {
					ObjList* list = AS_LIST(target);
					int idx;
					if (!isValidListIndex(list, index, &idx)) {
						return INTERPRET_RUNTIME_ERROR;
					}
					list->items[idx] = val;
					pop();
					pop();
					pop();
					push(val);
				} else if (IS_MAP(target)) {
					if (!IS_STRING(index)) {
						runtimeError("Map key must be a string.");
						return INTERPRET_RUNTIME_ERROR;
					}
					ObjMap* map = AS_MAP(target);
					tableSet(&map->table, AS_STRING(index), val);
					pop();
					pop();
					pop();
					push(val);
				} else {
					runtimeError("Only lists and maps can be indexed.");
					return INTERPRET_RUNTIME_ERROR;
				}
			} break;
			case OP_BUILD_MAP: {
				uint8_t pairCount = READ_BYTE();
				ObjMap* map = newMap();
				push(OBJ_VAL(map)); // Keep rooted during tableSet allocations
				for (int i = pairCount; i >= 1; i--) {
					Value keyVal = peek(i * 2);
					Value val = peek(i * 2 - 1);
					if (!IS_STRING(keyVal)) {
						runtimeError("Map keys must be strings.");
						return INTERPRET_RUNTIME_ERROR;
					}
					tableSet(&map->table, AS_STRING(keyVal), val);
				}
				vm.stackTop -= (pairCount * 2) + 1;
				push(OBJ_VAL(map));
			} break;
			case OP_IMPORT: {
				ObjString* path = READ_STRING();
				Value dummy;
				if (tableGet(&vm.imported, path, &dummy)) {
					push(NIL_VAL); // Keep stack balanced for trailing OP_POP
					break;
				}

				tableSet(&vm.imported, path, BOOL_VAL(true));

				ObjFunction* fn = NULL;
				size_t len = (size_t)path->length;
				if (len >= 5 && strcmp(path->chars + len - 5, ".sltc") == 0) {
					fn = readSltcFile(path->chars);
					if (fn == NULL) {
						runtimeError("Could not load compiled module '%s'.", path->chars);
						return INTERPRET_RUNTIME_ERROR;
					}
				} else {
					char* source = readImportSource(path->chars);
					if (source == NULL) {
						runtimeError("Could not open imported file '%s'.", path->chars);
						return INTERPRET_RUNTIME_ERROR;
					}
					fn = compile(source);
					free(source);
					if (fn == NULL) {
						runtimeError("Compile error in imported file '%s'.", path->chars);
						return INTERPRET_RUNTIME_ERROR;
					}
				}

				push(OBJ_VAL(fn));
				ObjClosure* closure = newClosure(fn);
				pop();
				push(OBJ_VAL(closure));
				if (!call(closure, 0)) {
					return INTERPRET_RUNTIME_ERROR;
				}
				frame = &vm.frames[vm.frameCount - 1];
			} break;
			case OP_RETURN: {
				Value result = pop();
				closeUpvalues(frame->slots);
				vm.frameCount--;
				if (vm.frameCount == 0) {
					pop();
					return INTERPRET_OK;
				}

				vm.stackTop = frame->slots;
				push(result);
				frame = &vm.frames[vm.frameCount - 1];
			} break;
		}
	}

#undef READ_BYTE
#undef READ_SHORT
#undef READ_CONSTANT
#undef READ_STRING
#undef BINARY_OP
}

void initVM(void) {
	resetStack();
	vm.objects = NULL;
	vm.bytesAllocated = 0;
	vm.nextGC = 1024 * 1024;

	vm.grayCount = 0;
	vm.grayCapacity = 0;
	vm.grayStack = NULL;

	initTable(&vm.globals);
	initTable(&vm.strings);
	initTable(&vm.imported);
	registerNatives();
}

void freeObject(Obj* object) {
	switch (object->type) {
		case OBJ_STRING: {
			ObjString* string = (ObjString*)object;
			FREE_ARRAY(char, string->chars, string->length + 1);
			FREE(ObjString, object);
		} break;
		case OBJ_FUNCTION: {
			ObjFunction* function = (ObjFunction*)object;
			freeChunk(&function->chunk);
			FREE(ObjFunction, object);
		} break;
		case OBJ_NATIVE: {
			FREE(ObjNative, object);
		}	break;
		case OBJ_CLOSURE: {
		    ObjClosure* closure = (ObjClosure*)object;
		    FREE_ARRAY(ObjUpvalue*, closure->upvalues, closure->upvalueCount);
		    FREE(ObjClosure, object);
		} break;
		case OBJ_UPVALUE: {
			FREE(ObjUpvalue, object);
		} break;
		case OBJ_LIST: {
			ObjList* list = (ObjList*)object;
			FREE_ARRAY(Value, list->items, list->capacity);
			FREE(ObjList, object);
		} break;
		case OBJ_MAP: {
			ObjMap* map = (ObjMap*)object;
			freeTable(&map->table);
			FREE(ObjMap, object);
		} break;
	}
}

void freeVM(void) {
	freeTable(&vm.globals);
	freeTable(&vm.strings);
	freeTable(&vm.imported);

	Obj* object = vm.objects;
	while (object != NULL) {
		Obj* next = object->next;
		freeObject(object);
		object = next;
	}
	vm.objects = NULL;
	free(vm.grayStack);
}

void push(Value value) {
	*vm.stackTop = value;
	vm.stackTop++;
}

Value pop(void) {
	vm.stackTop--;
	return *vm.stackTop;
}

InterpretResult interpretFunction(ObjFunction* function) {
	if (function == NULL) {
		return INTERPRET_COMPILE_ERROR;
	}

	push(OBJ_VAL(function));
	ObjClosure* closure = newClosure(function);
	pop();
	push(OBJ_VAL(closure));
	call(closure, 0);

	return run();
}

InterpretResult interpret(const char* source) {
	ObjFunction* function = compile(source);
	if (function == NULL) {
		return INTERPRET_COMPILE_ERROR;
	}

	return interpretFunction(function);
}

