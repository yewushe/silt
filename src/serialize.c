#include <stdio.h>
#include <string.h>
#include "memory.h"
#include "object.h"
#include "vm.h"

#define SLTC_MAGIC "SLTC"
#define SLTC_VERSION_MAJOR 0
#define SLTC_VERSION_MINOR 1

enum {
	CONST_TAG_NIL    = 0x00,
	CONST_TAG_BOOL   = 0x01,
	CONST_TAG_NUM    = 0x02,
	CONST_TAG_STRING = 0x03,
	CONST_TAG_FUNC   = 0x04
};

static void writeU32LE(FILE* f, uint32_t v) {
	uint8_t buf[4] = {
		(uint8_t)(v & 0xFF),
		(uint8_t)((v >> 8) & 0xFF),
		(uint8_t)((v >> 16) & 0xFF),
		(uint8_t)((v >> 24) & 0xFF)
	};
	fwrite(buf, 1, 4, f);
}

static bool readU32LE(FILE* f, uint32_t* out) {
	uint8_t buf[4];
	if (fread(buf, 1, 4, f) != 4) return false;
	*out = (uint32_t)buf[0]
	     | ((uint32_t)buf[1] << 8)
	     | ((uint32_t)buf[2] << 16)
	     | ((uint32_t)buf[3] << 24);
	return true;
}

static void writeF64LE(FILE* f, double d) {
	uint64_t bits;
	memcpy(&bits, &d, sizeof(bits));
	uint8_t buf[8];
	for (int i = 0; i < 8; i++) {
		buf[i] = (uint8_t)((bits >> (i * 8)) & 0xFF);
	}
	fwrite(buf, 1, 8, f);
}

static bool readF64LE(FILE* f, double* out) {
	uint8_t buf[8];
	if (fread(buf, 1, 8, f) != 8) return false;
	uint64_t bits = 0;
	for (int i = 0; i < 8; i++) {
		bits |= ((uint64_t)buf[i]) << (i * 8);
	}
	memcpy(out, &bits, sizeof(*out));
	return true;
}

static bool serializeFunction(FILE* f, ObjFunction* fn) {
	Chunk* chunk = &fn->chunk;
	writeU32LE(f, (uint32_t)chunk->constants.count);

	for (int i = 0; i < chunk->constants.count; i++) {
		Value val = chunk->constants.values[i];
		if (IS_NIL(val)) {
			uint8_t tag = CONST_TAG_NIL;
			fwrite(&tag, 1, 1, f);
		} else if (IS_BOOL(val)) {
			uint8_t tag = CONST_TAG_BOOL;
			uint8_t b = AS_BOOL(val) ? 1 : 0;
			fwrite(&tag, 1, 1, f);
			fwrite(&b, 1, 1, f);
		} else if (IS_NUM(val)) {
			uint8_t tag = CONST_TAG_NUM;
			fwrite(&tag, 1, 1, f);
			writeF64LE(f, AS_NUM(val));
		} else if (IS_STRING(val)) {
			uint8_t tag = CONST_TAG_STRING;
			ObjString* str = AS_STRING(val);
			fwrite(&tag, 1, 1, f);
			writeU32LE(f, (uint32_t)str->length);
			fwrite(str->chars, 1, (size_t)str->length, f);
		} else if (IS_FUNCTION(val)) {
			uint8_t tag = CONST_TAG_FUNC;
			ObjFunction* sub = AS_FUNCTION(val);
			uint8_t meta[2] = {(uint8_t)sub->arity, (uint8_t)sub->upvalueCount};
			fwrite(&tag, 1, 1, f);
			fwrite(meta, 1, 2, f);
			uint32_t nameLen = sub->name ? (uint32_t)sub->name->length : 0;
			writeU32LE(f, nameLen);
			if (nameLen > 0) fwrite(sub->name->chars, 1, nameLen, f);
			if (!serializeFunction(f, sub)) return false;
		} else {
			fprintf(stderr, "Error: Unsupported constant type in bytecode serialization.\n");
			return false;
		}
	}

	writeU32LE(f, (uint32_t)chunk->count);
	if (chunk->count > 0) {
		fwrite(chunk->code, 1, (size_t)chunk->count, f);
	}
	return !ferror(f);
}

bool writeSltcFile(const char* path, ObjFunction* function) {
	FILE* f = fopen(path, "wb");
	if (f == NULL) {
		fprintf(stderr, "Could not open output file \"%s\".\n", path);
		return false;
	}

	fwrite(SLTC_MAGIC, 1, 4, f);
	uint8_t version[2] = {SLTC_VERSION_MAJOR, SLTC_VERSION_MINOR};
	fwrite(version, 1, 2, f);

	bool ok = serializeFunction(f, function);
	fclose(f);
	return ok;
}

static bool validateBytecode(Chunk* chunk) {
	int ip = 0;
	while (ip < chunk->count) {
		uint8_t op = chunk->code[ip++];
		switch (op) {
			case OP_RETURN: case OP_ADD: case OP_SUB: case OP_MUL: case OP_DIV:
			case OP_MOD: case OP_NEG: case OP_NIL: case OP_TRUE: case OP_FALSE:
			case OP_NOT: case OP_EQ: case OP_LT: case OP_GT: case OP_POP:
			case OP_CLOSE_UPVALUE: case OP_INDEX_GET: case OP_INDEX_SET:
				break;

			case OP_CONSTANT: case OP_DEFINE_GLOBAL: case OP_GET_GLOBAL:

			case OP_SET_GLOBAL: case OP_IMPORT: {
				if (ip >= chunk->count) return false;
				uint8_t idx = chunk->code[ip++];
				if (idx >= chunk->constants.count) return false;
			} break;

			case OP_GET_LOCAL: case OP_SET_LOCAL:
			case OP_GET_UPVALUE: case OP_SET_UPVALUE:
			case OP_CALL: case OP_BUILD_LIST: case OP_BUILD_MAP: {
				if (ip >= chunk->count) return false;
				ip++;
			} break;

			case OP_JUMP: case OP_JUMP_IF_FALSE: case OP_LOOP: {
				if (ip + 1 >= chunk->count) return false;
				ip += 2;
			} break;

			case OP_CLOSURE: {
				if (ip >= chunk->count) return false;
				uint8_t idx = chunk->code[ip++];
				if (idx >= chunk->constants.count) return false;
				Value fnVal = chunk->constants.values[idx];
				if (!IS_FUNCTION(fnVal)) return false;
				int upvals = AS_FUNCTION(fnVal)->upvalueCount;
				if (ip + (upvals * 2) > chunk->count) return false;
				ip += upvals * 2;
			} break;

			default:
				return false; // Unknown opcode
		}
	}
	return true;
}

static ObjFunction* deserializeFunction(FILE* f) {
	uint32_t constCount = 0;
	if (!readU32LE(f, &constCount) || constCount > 256) {
		return NULL;
	}

	ObjFunction* fn = newFunction();
	push(OBJ_VAL(fn)); // Root during allocations

	for (uint32_t i = 0; i < constCount; i++) {
		uint8_t tag = 0;
		if (fread(&tag, 1, 1, f) != 1) { pop(); return NULL; }

		switch (tag) {
			case CONST_TAG_NIL:
				addConstant(&fn->chunk, NIL_VAL);
				break;
			case CONST_TAG_BOOL: {
				uint8_t b = 0;
				if (fread(&b, 1, 1, f) != 1 || (b != 0 && b != 1)) { pop(); return NULL; }
				addConstant(&fn->chunk, BOOL_VAL(b == 1));
			} break;
			case CONST_TAG_NUM: {
				double d = 0.0;
				if (!readF64LE(f, &d)) { pop(); return NULL; }
				addConstant(&fn->chunk, NUM_VAL(d));
			} break;
			case CONST_TAG_STRING: {
				uint32_t len = 0;
				if (!readU32LE(f, &len) || len > 10 * 1024 * 1024) { pop(); return NULL; }
				char* buf = ALLOCATE(char, len + 1);
				if (len > 0 && fread(buf, 1, len, f) != len) {
					FREE_ARRAY(char, buf, len + 1);
					pop();
					return NULL;
				}
				buf[len] = '\0';
				ObjString* str = takeString(buf, (int)len);
				push(OBJ_VAL(str));
				addConstant(&fn->chunk, OBJ_VAL(str));
				pop();
			} break;
			case CONST_TAG_FUNC: {
				uint8_t meta[2];
				uint32_t nameLen = 0;
				if (fread(meta, 1, 2, f) != 2 || !readU32LE(f, &nameLen) || nameLen > 1024) {
					pop();
					return NULL;
				}
				ObjString* fnName = NULL;
				if (nameLen > 0) {
					char* nbuf = ALLOCATE(char, nameLen + 1);
					if (fread(nbuf, 1, nameLen, f) != nameLen) {
						FREE_ARRAY(char, nbuf, nameLen + 1);
						pop();
						return NULL;
					}
					nbuf[nameLen] = '\0';
					fnName = takeString(nbuf, (int)nameLen);
					push(OBJ_VAL(fnName));
				}
				ObjFunction* sub = deserializeFunction(f);
				if (fnName != NULL) pop();
				if (sub == NULL) { pop(); return NULL; }
				sub->arity = meta[0];
				sub->upvalueCount = meta[1];
				sub->name = fnName;
				push(OBJ_VAL(sub));
				addConstant(&fn->chunk, OBJ_VAL(sub));
				pop();
			} break;
			default:
				pop();
				return NULL;
		}
	}

	uint32_t codeLen = 0;
	if (!readU32LE(f, &codeLen) || codeLen > 64 * 1024 * 1024) {
		pop();
		return NULL;
	}

	for (uint32_t i = 0; i < codeLen; i++) {
		uint8_t byte = 0;
		if (fread(&byte, 1, 1, f) != 1) {
			pop();
			return NULL;
		}
		writeChunk(&fn->chunk, byte, 1);
	}

	if (!validateBytecode(&fn->chunk)) {
		pop();
		return NULL;
	}

	pop();
	return fn;
}

ObjFunction* readSltcFile(const char* path) {
	FILE* f = fopen(path, "rb");
	if (f == NULL) {
		fprintf(stderr, "Could not open file \"%s\".\n", path);
		return NULL;
	}

	char magic[4];
	uint8_t version[2];
	if (fread(magic, 1, 4, f) != 4 || memcmp(magic, SLTC_MAGIC, 4) != 0) {
		fprintf(stderr, "Invalid .sltc file: bad magic header.\n");
		fclose(f);
		return NULL;
	}

	if (fread(version, 1, 2, f) != 2 || version[0] != SLTC_VERSION_MAJOR) {
		fprintf(stderr, "Unsupported .sltc bytecode version.\n");
		fclose(f);
		return NULL;
	}

	ObjFunction* fn = deserializeFunction(f);
	if (fn == NULL) {
		fprintf(stderr, "Invalid or corrupted .sltc bytecode file.\n");
		fclose(f);
		return NULL;
	}

	int extra = fgetc(f);
	if (extra != EOF) {
		fprintf(stderr, "Invalid .sltc file: trailing bytes detected.\n");
		fclose(f);
		return NULL;
	}

	fclose(f);
	return fn;
}
