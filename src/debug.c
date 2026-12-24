
#include <stdio.h>

#include "debug.h"
#include "chunk.h"
#include "object.h"
#include "value.h"

static int simpleInstruction(const char* name, int offset) {
	printf("%s\n", name);
	return offset + 1;
}

static int constantInstruction(const char* name, Chunk* chunk, int offset) {
    uint8_t constant = chunk->code[offset + 1];
    printf("%-16s %4d '", name, constant);
    printValue(chunk->constants.values[constant]);
    printf("'\n");
    return offset + 2;
}

static int byteInstruction(const char* name, Chunk* chunk, int offset) {
	uint8_t slot = chunk->code[offset + 1];
	printf("%-16s %4d\n", name, slot);
	return offset + 2;
}

static int jumpInstruction(const char* name, int sign, Chunk* chunk, int offset) {
	uint16_t jump = (uint16_t)(chunk->code[offset + 1] << 8);
	jump |= chunk->code[offset + 2];
	int target = offset + 3 + sign * jump;
	printf("%-16s %4d -> %d\n", name, offset, target);
    return offset + 3;
}

void disassembleChunk(Chunk* chunk, const char* name) {
	printf("== %s ==\n", name);

	int offset = 0;
	while (offset < chunk->count) {
		offset = disassembleInstruction(chunk, offset);
	}
}

int disassembleInstruction(Chunk* chunk, int offset) {
	printf("%04d ", offset);
	if (offset > 0 && chunk->lines[offset] == chunk->lines[offset - 1]) {
		printf("   | ");
	} else {
		printf("%4d ", chunk->lines[offset]);
	}

	uint8_t instruction = chunk->code[offset];
	switch (instruction) {
		case OP_CONSTANT: {
			return constantInstruction("OP_CONSTANT", chunk, offset);
		} break;
		case OP_RETURN: {
			return simpleInstruction("OP_RETURN", offset);
		} break;
		case OP_ADD: {
			return simpleInstruction("OP_ADD", offset);
		} break;
		case OP_SUB: {
			return simpleInstruction("OP_SUB", offset);
		} break;
		case OP_MUL: {
			return simpleInstruction("OP_MUL", offset);
		} break;
		case OP_DIV: {
			return simpleInstruction("OP_DIV", offset);
		} break;
		case OP_NEG: {
			return simpleInstruction("OP_NEG", offset);
		} break;
		case OP_NIL: {
			return simpleInstruction("OP_NIL", offset);
		} break;
		case OP_TRUE: {
			return simpleInstruction("OP_TRUE", offset);
		} break;
		case OP_FALSE: {
			return simpleInstruction("OP_FALSE", offset);
		} break;
		case OP_NOT: {
			return simpleInstruction("OP_NOT", offset);
		} break;
		case OP_EQ: {
			return simpleInstruction("OP_EQ", offset);
		} break;
		case OP_LT: {
			return simpleInstruction("OP_LT", offset);
		} break;
		case OP_GT: {
			return simpleInstruction("OP_GT", offset);
		} break;
		case OP_MOD: {
			return simpleInstruction("OP_MOD", offset);
		} break;
		case OP_POP: {
			return simpleInstruction("OP_POP", offset);
		} break;
		case OP_DEFINE_GLOBAL: {
			return constantInstruction("OP_DEFINE_GLOBAL", chunk, offset);
		} break;
		case OP_GET_GLOBAL: {
			return constantInstruction("OP_GET_GLOBAL", chunk, offset);
		} break;
		case OP_SET_GLOBAL: {
			return constantInstruction("OP_SET_GLOBAL", chunk, offset);
		} break;
		case OP_GET_LOCAL: {
			return byteInstruction("OP_GET_LOCAL", chunk, offset);
		} break;
		case OP_SET_LOCAL: {
			return byteInstruction("OP_SET_LOCAL", chunk, offset);
		} break;
		case OP_JUMP: {
		    return jumpInstruction("OP_JUMP", 1, chunk, offset);
		} break;
		case OP_JUMP_IF_FALSE: {
		    return jumpInstruction("OP_JUMP_IF_FALSE", 1, chunk, offset);
		} break;
		case OP_LOOP: {
		    return jumpInstruction("OP_LOOP", -1, chunk, offset);		
		} break;
		case OP_CALL: {
			return byteInstruction("OP_CALL", chunk, offset);
		} break;
		case OP_GET_UPVALUE: {
			return byteInstruction("OP_GET_UPVALUE", chunk, offset);
		} break;
		case OP_SET_UPVALUE: {
			return byteInstruction("OP_SET_UPVALUE", chunk, offset);
		} break;
		case OP_CLOSE_UPVALUE: {
			return simpleInstruction("OP_CLOSE_UPVALUE", offset);
		} break;
		case OP_BUILD_LIST: {
			return byteInstruction("OP_BUILD_LIST", chunk, offset);
		} break;
		case OP_INDEX_GET: {
			return simpleInstruction("OP_INDEX_GET", offset);
		} break;
		case OP_INDEX_SET: {
			return simpleInstruction("OP_INDEX_SET", offset);
		} break;
		case OP_CLOSURE: {
			offset++;
			uint8_t constant = chunk->code[offset++];
			printf("%-16s %4d ", "OP_CLOSURE", constant);
			printValue(chunk->constants.values[constant]);
			printf("\n");

			ObjFunction* function = AS_FUNCTION(chunk->constants.values[constant]);
			for (int j = 0; j < function->upvalueCount; j++) {
				int isLocal = chunk->code[offset++];
				int index = chunk->code[offset++];
				printf("%04d      |                     %s %d\n",
				       offset - 2, isLocal ? "local" : "upvalue", index);
			}
			return offset;
		} break;
		case OP_BUILD_MAP: {
			return byteInstruction("OP_BUILD_MAP", chunk, offset);
		} break;
		case OP_IMPORT: {
			return constantInstruction("OP_IMPORT", chunk, offset);
		} break;
		default: {
			printf("Unknown opcode %d\n", instruction);
		}
	}

	return offset + 1;
}
