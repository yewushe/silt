
#include <stdio.h>

#include "common.h"
#include "debug.h"
#include "vm.h"

#define READ_BYTE() (*vm.ip++)
#define READ_CONSTANT() (vm.chunk->constants.values[READ_BYTE()])
#define BINARY_OP(op) \
	do { \
		double b = pop(); \
		double a = pop(); \
		push(a op b); \
 	} while (false)

VM vm;

static void resetStack(void) {
	vm.stackTop = vm.stack;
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
			case OP_NEG: {
				push(-pop());
			} break;
			case OP_ADD: {
				BINARY_OP(+);
			} break;
			case OP_SUB: {
				BINARY_OP(-);
			} break;
			case OP_MUL: {
				BINARY_OP(*);
			} break;
			case OP_DIV: {
				BINARY_OP(/);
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

InterpretResult interpret(Chunk* chunk) {
	vm.chunk = chunk;
	vm.ip = vm.chunk->code;
	return run();
}
