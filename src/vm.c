
#include <math.h>
#include <stdarg.h>
#include <stdio.h>

#include "common.h"
#include "debug.h"
#include "vm.h"
#include "compiler.h"

#define READ_BYTE() (*vm.ip++)
#define READ_CONSTANT() (vm.chunk->constants.values[READ_BYTE()])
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


VM vm;

static void resetStack(void) {
	vm.stackTop = vm.stack;
}

static void runtimeError(const char* format, ...) {
	va_list args;
	va_start(args, format);
	vfprintf(stderr, format, args);
	va_end(args);
	fputs("\n", stderr);

	size_t instruction = vm.ip - vm.chunk->code - 1;
	int line = vm.chunk->lines[instruction];
	fprintf(stderr, "[line %d] in script\n", line);
	resetStack();
}

static Value peek(int distance) {
	return vm.stackTop[-1 - distance];
}

static bool isFalsey(Value value) {
	return IS_NIL(value) || (IS_BOOL(value) && !AS_BOOL(value));
}

static InterpretResult run(void) {
	for (;;) {
		#ifdef DEBUG_TRACE_EXECUTION
			printf("          ");
			for (Value* slot = vm.stack; slot < vm.stackTop; slot++) {
				printf("[ ");
				printValue(*slot);
				printf(" ]");
			}
			printf("\n");
			disassembleInstruction(vm.chunk, (int)(vm.ip - vm.chunk->code));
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
				BINARY_OP(NUM_VAL, +);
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
			case OP_RETURN: {
				printValue(pop());
				printf("\n");
				return INTERPRET_OK;
			} break;
		}
	}
}

void initVM(void) {
	resetStack();
	vm.chunk = NULL;
	vm.ip = NULL;
}

void freeVM(void) {

}

void push(Value value) {
	*vm.stackTop = value;
	vm.stackTop++;
}

Value pop(void) {
	vm.stackTop--;
	return *vm.stackTop;
}

InterpretResult interpret(const char* source) {
	Chunk chunk;
	initChunk(&chunk);

	if (!compile(source, &chunk)) {
		freeChunk(&chunk);
		return INTERPRET_COMPILE_ERROR;
	}

	vm.chunk = &chunk;
	vm.ip = vm.chunk->code;

	InterpretResult result = run();

	freeChunk(&chunk);
	return result;
}

