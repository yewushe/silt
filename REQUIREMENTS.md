
# Silt (`.slt`) — Language Requirements & Architecture Specification

**Version:** 0.1.0  
**Implementation Language:** C (C11, zero external dependencies)  
**Execution Model:** Single-pass Bytecode Compiler + Stack-Based Virtual Machine

---

## 1. Purpose & Requirements

### 1.1 Problem Statement & Niche

**Silt** is a lightweight, embeddable, dynamically typed scripting language designed for fast text processing, log filtering, math automation, and command-line utilities.

### 1.2 Functional Requirements

- **FR-1 (Execution Modes):** The `silt` binary must support an interactive REPL, direct execution of `.slt` source files, compilation to `.sltc` binary bytecode, and disassembly inspection.
- **FR-2 (Data Types):** Support `nil`, booleans, 64-bit floating-point numbers, immutable interned strings, dynamic lists, hash maps, first-class closures, and native C functions.
- **FR-3 (Control Flow & Scoping):** Support lexical block scoping, local/global variables, `if/else`, `while`, `for`, ternary expressions, and recursive function calls.
- **FR-4 (Standard Library):** Provide core I/O, string manipulation, type conversion, and timing primitives implemented via a C native function bridge.
- **FR-5 (Memory Safety):** Manage heap objects automatically via a mark-and-sweep garbage collector.

### 1.3 Non-Functional Requirements

- **NFR-1 (Zero Dependencies):** Must compile cleanly using only the C11 standard library (`gcc` or `clang` with `-Wall -Wextra -Werror -pedantic`).
- **NFR-2 (Portability):** Must run on Linux, macOS, and Windows without platform-specific assembly.
- **NFR-3 (Self-Contained Learning):** Built manually from scratch to master memory layout, parsing, VM dispatch, and garbage collection.

---

## 2. CLI Specification

The Silt executable provides four primary execution modes.

```text
silt                            # Launch interactive Read-Eval-Print Loop (REPL)
silt <file.slt>                 # Compile and execute source file
silt -c <in.slt> -o <out.sltc>  # Compile source to binary bytecode file
silt -d <file.slt|file.sltc>    # Disassemble bytecode instructions to stdout
```

### 2.1 Execution Modes

- **REPL Mode:** Start an interactive Read-Eval-Print Loop when `silt` is executed without arguments.
- **Script Mode:** Compile and execute a `.slt` source file directly.
- **Compile Mode:** Compile a `.slt` source file into a serialized `.sltc` bytecode file.
- **Disassembly Mode:** Display the bytecode instructions of a source or compiled file in a human-readable format.

### 2.2 CLI Argument Requirements

- The executable must validate command-line arguments.
- Invalid arguments must produce a usage message.
- File-related errors must be reported to `stderr`.
- Compilation errors must return a non-zero exit code.
- Runtime errors must return a non-zero exit code.
- Successful execution must return exit code `0`.

---

## 3. System Architecture & Execution Pipeline

Silt uses a **single-pass compiler** that translates source code directly into bytecode without building an intermediate Abstract Syntax Tree (AST).

### 3.1 Architecture Overview

```text
[.slt Source]
      |
      v
+-----------+    Tokens     +--------------+    Bytecode     +----------------+
|   Lexer   | ------------> |   Compiler   | --------------> |     Chunk      |
| (lexer.c) |               | (compiler.c) |  (Pratt Parser) | (code + consts)|
+-----------+               +--------------+                 +-------+--------+
                                                                     |
                                       +-----------------------------+
                                       |
                                       v
                             +------------------+     Calls     +--------------+
                             |  Stack-Based VM  | ------------> |  Native C Fn |
                             |      (vm.c)      | <------------ |  (natives.c) |
                             +------------------+    Returns    +--------------+

```

### 3.2 How Compilation & Execution Work

1. **Lexer (`lexer.c`):** Scans raw UTF-8 source text on demand and produces `Token` structs (`type`, `start` pointer, `length`, `line`) with zero heap allocations.

2. **Compiler (`compiler.c`):** Uses **Pratt Parsing** (Top-Down Operator Precedence) to parse declarations and expressions in one pass, emitting 1-byte opcodes into a `Chunk`.

3. **Chunk (`chunk.c`):** Holds a dynamic `uint8_t*` bytecode array, a `Value*` constant pool (for literals that exceed 1 byte), and line-number metadata for runtime stack traces.

4. **Virtual Machine (`vm.c`):** Executes the `Chunk` using an Instruction Pointer (`ip`), a `CallFrame` stack for function invocations, and an operand `Value` stack.

5. **Native Bridge (`natives.c`):** Built-in functions like `print()` are written in C using the signature:

   ```c
   typedef Value (*NativeFn)(int argCount, Value* args);
   ```

   Native functions are registered in the VM's global hash table at startup.

### 3.3 Execution Pipeline

The execution pipeline follows these steps:

1. Source code is passed to the lexer.
2. The lexer produces tokens on demand.
3. The compiler parses tokens using Pratt parsing.
4. Bytecode instructions are emitted directly into a Chunk.
5. Constants are stored in the Chunk's constant pool.
6. The VM executes the generated bytecode.
7. Native C functions are invoked when required.
8. The VM returns the final execution result.

### 3.4 Design Constraints

- No intermediate AST is generated.
- Compilation must happen in a single pass.
- The compiler must emit bytecode directly.
- The VM must use a stack-based execution model.
- Native functions must communicate through the `Value` interface.
- The architecture must remain portable C11.

---

## 4. Lexical Rules

The Silt lexer is responsible for converting raw source code into a stream of tokens that the compiler can consume.

### 4.1 Comments & Whitespace

- **Whitespace:** Spaces (`' '`), tabs (`'\t'`), carriage returns (`'\r'`), and newlines (`'\n'`) separate tokens and are otherwise ignored.
- **Line Comments:** Start with `//` and run until `\n` or `EOF`.
- **Block Comments:** Enclosed in `/* ... */` (non-nesting).

### 4.2 Identifiers & Keywords

**Identifiers** must match the following pattern:

```regex
[a-zA-Z_][a-zA-Z0-9_]*
```

Identifiers are case-sensitive.

**Reserved Keywords:**

```text
and
break
continue
else
false
fn
for
if
let
nil
or
return
true
while
```

Reserved keywords cannot be used as variable names or function names.

### 4.3 Literals

#### Numbers

Numbers use IEEE-754 double-precision floating-point representation.

Examples:

```silt
42
3.1415
0.5
1000
```

#### Strings

Strings are enclosed in double quotes.

Example:

```silt
"hello world"
"hello\nworld"
"escaped \"quotes\""
```

Supported escape sequences:

| Escape | Meaning |
|---|---|
| `\n` | Newline |
| `\r` | Carriage return |
| `\t` | Tab |
| `\\` | Backslash |
| `\"` | Double quote |

### 4.4 Token Requirements

Each token must contain:

```c
typedef struct {
    TokenType type;
    const char* start;
    int length;
    int line;
} Token;
```

- `type`: Token classification.
- `start`: Pointer to the beginning of the token in the source.
- `length`: Token length in bytes.
- `line`: Source line number.

### 4.5 Lexer Requirements

- The lexer must not allocate heap memory for ordinary token generation.
- Tokens must reference the original source buffer.
- The lexer must track line numbers.
- Invalid characters must produce lexer errors.
- Unterminated strings must produce lexer errors.
- Unterminated block comments must produce lexer errors.
- The lexer must recognize all reserved keywords.
- The lexer must distinguish identifiers from keywords.

---

## 5. Syntax & Grammar (EBNF)

Statements end with `;`. Operator precedence flows from lowest (`assignment`) to highest (`primary`).

### 5.1 Grammar

```ebnf
program        := declaration* EOF ;

declaration    := fn_decl
                | let_decl
                | statement ;

fn_decl        := "fn" IDENT "(" parameters? ")" block ;
parameters     := IDENT ( "," IDENT )* ;

let_decl       := "let" IDENT ( "=" expression )? ";" ;

statement      := expr_stmt
                | if_stmt
                | while_stmt
                | for_stmt
                | return_stmt
                | break_stmt
                | continue_stmt
                | block ;

expr_stmt      := expression ";" ;
if_stmt        := "if" "(" expression ")" statement ( "else" statement )? ;
while_stmt     := "while" "(" expression ")" statement ;
for_stmt       := "for" "(" ( let_decl | expr_stmt | ";" ) expression? ";" expression? ")" statement ;
return_stmt    := "return" expression? ";" ;
break_stmt     := "break" ";" ;
continue_stmt  := "continue" ";" ;
block          := "{" declaration* "}" ;

expression     := assignment ;

assignment     := ( IDENT | call "." IDENT | call "[" expression "]" ) "=" assignment
                | ternary ;

ternary        := logic_or ( "?" expression ":" ternary )? ;

logic_or       := logic_and ( "or" logic_and )* ;
logic_and      := equality ( "and" equality )* ;

equality       := comparison ( ( "==" | "!=" ) comparison )* ;
comparison     := term ( ( "<" | "<=" | ">" | ">=" ) term )* ;

term           := factor ( ( "+" | "-" ) factor )* ;
factor         := unary ( ( "*" | "/" | "%" ) unary )* ;

unary          := ( "!" | "-" ) unary
                | call ;

call           := primary ( "(" arguments? ")"
                          | "[" expression "]"
                          | "." IDENT )* ;

arguments      := expression ( "," expression )* ;

primary        := "nil"
                | "true"
                | "false"
                | NUMBER
                | STRING
                | IDENT
                | list_literal
                | map_literal
                | "(" expression ")" ;

list_literal   := "[" ( expression ( "," expression )* ","? )? "]" ;

map_literal    := "{" ( ( STRING | IDENT ) ":" expression
                       ( "," ( STRING | IDENT ) ":" expression )* ","? )? "}" ;
```

### 5.2 Operator Precedence

Operators are evaluated according to the following precedence, from lowest to highest.

| Precedence | Operators | Description |
|---|---|---|
| 1 | `=` | Assignment |
| 2 | `? :` | Ternary |
| 3 | `or` | Logical OR |
| 4 | `and` | Logical AND |
| 5 | `==`, `!=` | Equality |
| 6 | `<`, `<=`, `>`, `>=` | Comparison |
| 7 | `+`, `-` | Addition and subtraction |
| 8 | `*`, `/`, `%` | Multiplication, division, modulo |
| 9 | `!`, `-` | Unary operators |
| 10 | `()`, `[]`, `.` | Function calls, indexing, property access |
| 11 | Literals, identifiers, grouping | Primary expressions |

### 5.3 Example Program

```silt
// Filter comma-separated scores above a threshold
let threshold = 75;

fn parse_valid_score(line) {
    let cols = split(trim(line), ",");

    if (len(cols) < 2) {
        return nil;
    }

    let score = to_num(cols[1]);

    return score >= threshold ? score : nil;
}

let samples = ["alice,88", "bob,62", "charlie,95"];
let passed = [];

for (let i = 0; i < len(samples); i = i + 1) {
    let result = parse_valid_score(samples[i]);

    if (result != nil) {
        push(passed, result);
    }
}

print("Passed scores:", passed);
```

### 5.4 Expected Output

```text
Passed scores: [88, 95]
```

### 5.5 Language Syntax Requirements

- Every statement must end with `;`.
- Blocks must be enclosed in `{}`.
- Function declarations must use the `fn` keyword.
- Variable declarations must use the `let` keyword.
- Function arguments must be separated by commas.
- Lists must use square brackets.
- Maps must use curly brackets.
- Assignment must be right-associative.
- Ternary expressions must support conditional evaluation.
- Logical operators must support short-circuit evaluation.
- Function calls must support recursive execution.

---

## 6. Runtime Data Structures

Silt uses a dynamically typed runtime representation based on tagged values and heap-allocated objects.

### 6.1 Value Representation

Use a tagged union to represent dynamically typed values.

```c
typedef enum {
    VAL_NIL,
    VAL_BOOL,
    VAL_NUM,
    VAL_OBJ
} ValueType;

typedef struct {
    ValueType type;
    union {
        bool boolean;
        double number;
        Obj* obj;
    } as;
} Value;
```

### 6.2 Object Model

All heap objects begin with a common header to support garbage collection.

```c
typedef enum {
    OBJ_STRING,
    OBJ_LIST,
    OBJ_MAP,
    OBJ_FUNCTION,
    OBJ_CLOSURE,
    OBJ_UPVALUE,
    OBJ_NATIVE
} ObjType;

struct Obj {
    ObjType type;
    bool isMarked;
    struct Obj* next;
};
```

### 6.3 Object Types

#### ObjString

- Immutable string object.
- Stores a null-terminated character array.
- Stores string length.
- Stores a cached FNV-1a hash.
- Strings must be interned to avoid duplicates.

#### ObjList

Dynamic array of `Value` elements.

```c
typedef struct {
    Obj obj;
    Value* items;
    int count;
    int capacity;
} ObjList;
```

#### ObjMap

Hash table mapping `ObjString*` keys to `Value` values.

```c
typedef struct {
    Obj obj;
    Table table;
} ObjMap;
```

#### ObjFunction

Stores function metadata and compiled bytecode.

```c
typedef struct {
    Obj obj;
    int arity;
    int upvalueCount;
    Chunk chunk;
    ObjString* name;
} ObjFunction;
```

#### ObjClosure

Wraps an `ObjFunction*` and contains an array of `ObjUpvalue*`.

```c
typedef struct {
    Obj obj;
    ObjFunction* function;
    ObjUpvalue** upvalues;
    int upvalueCount;
} ObjClosure;
```

#### ObjUpvalue

Points to a stack slot while open, or stores a closed `Value` on the heap.

```c
typedef struct ObjUpvalue {
    Obj obj;
    Value* location;
    Value closed;
    struct ObjUpvalue* next;
} ObjUpvalue;
```

#### ObjNative

Stores a C function pointer.

```c
typedef Value (*NativeFn)(int argCount, Value* args);

typedef struct {
    Obj obj;
    NativeFn function;
} ObjNative;
```

### 6.4 Runtime Requirements

- All runtime values must use the `Value` representation.
- Heap objects must begin with the common `Obj` header.
- All heap objects must be tracked by the garbage collector.
- Strings must be immutable.
- Strings must support hashing and interning.
- Lists must support dynamic resizing.
- Maps must support string-keyed lookup and insertion.
- Functions must store their compiled bytecode.
- Closures must support captured variables.
- Native functions must be callable from Silt code.
- Object memory must be released by the garbage collector.

---

## 7. Bytecode Instruction Set

Instructions use a 1-byte opcode followed by optional operand bytes.

### 7.1 Instruction Reference

| Opcode | Operands | Stack Effect | Description |
|---|---|---|---|
| `OP_CONSTANT` | `u8 index` | `0 → +1` | Push `chunk->constants[idx]` onto stack |
| `OP_NIL` | None | `0 → +1` | Push `nil` |
| `OP_TRUE` | None | `0 → +1` | Push `true` |
| `OP_FALSE` | None | `0 → +1` | Push `false` |
| `OP_POP` | None | `-1 → 0` | Pop and discard top of stack |
| `OP_GET_LOCAL` | `u8 slot` | `0 → +1` | Push local variable at `frame->slots[slot]` |
| `OP_SET_LOCAL` | `u8 slot` | `0 → 0` | Store top of stack into `frame->slots[slot]` (leaves value on stack) |
| `OP_GET_GLOBAL` | `u8 idx` | `0 → +1` | Lookup global name `constants[idx]` and push value |
| `OP_DEFINE_GLOBAL` | `u8 idx` | `-1 → 0` | Pop top of stack and bind to global `constants[idx]` |
| `OP_SET_GLOBAL` | `u8 idx` | `0 → 0` | Update existing global `constants[idx]` with top of stack |
| `OP_GET_UPVALUE` | `u8 slot` | `0 → +1` | Push closed-over variable |
| `OP_SET_UPVALUE` | `u8 slot` | `0 → 0` | Set closed-over variable |
| `OP_ADD` | None | `-2 → +1` | Pop `b`, `a`; push `a + b` (numeric add or string concat) |
| `OP_SUB` | None | `-2 → +1` | Pop `b`, `a`; push `a - b` |
| `OP_MUL` | None | `-2 → +1` | Pop `b`, `a`; push `a * b` |
| `OP_DIV` | None | `-2 → +1` | Pop `b`, `a`; push `a / b` |
| `OP_MOD` | None | `-2 → +1` | Pop `b`, `a`; push `fmod(a, b)` |
| `OP_NEG` | None | `-1 → +1` | Pop `a`; push `-a` |
| `OP_NOT` | None | `-1 → +1` | Pop `a`; push `!isTruthy(a)` |
| `OP_EQ` | None | `-2 → +1` | Pop `b`, `a`; push `valuesEqual(a, b)` |
| `OP_LT` | None | `-2 → +1` | Pop `b`, `a`; push `a < b` |
| `OP_GT` | None | `-2 → +1` | Pop `b`, `a`; push `a > b` |
| `OP_JUMP` | `u16 offset` | `0 → 0` | `ip += offset` |
| `OP_JUMP_IF_FALSE` | `u16 offset` | `0 → 0` | If `!isTruthy(peek(0))`, `ip += offset` |
| `OP_LOOP` | `u16 offset` | `0 → 0` | `ip -= offset` |
| `OP_BUILD_LIST` | `u8 count` | `-count → +1` | Pop count items and push new `ObjList` |
| `OP_BUILD_MAP` | `u8 pairs` | `-(2 * pairs) → +1` | Pop key/value pairs and push new `ObjMap` |
| `OP_INDEX_GET` | None | `-2 → +1` | Pop index and target; push `target[index]` |
| `OP_INDEX_SET` | None | `-3 → +1` | Pop value, index, target; set `target[index] = value`; push value |
| `OP_CLOSURE` | `u8 idx` | `0 → +1` | Wrap `ObjFunction` at `constants[idx]` in `ObjClosure` |
| `OP_CLOSE_UPVALUE` | None | `-1 → 0` | Hoist top local from stack to heap |
| `OP_CALL` | `u8 argc` | `-(argc + 1) → +1` | Invoke callable below argc arguments |
| `OP_RETURN` | None | `-1 → 0` | Pop return value, tear down CallFrame, push result to caller |

### 7.2 Instruction Requirements

- Every instruction must have a unique opcode.
- Opcodes must fit within one byte.
- Operand sizes must be explicitly defined.
- Constants must be referenced through the constant pool.
- Jump instructions must support forward and backward execution.
- The VM must validate stack operations.
- Invalid opcodes must produce runtime errors.
- Function calls must create and manage CallFrames.
- Return instructions must restore the caller's execution state.

### 7.3 Stack-Based Execution

The VM uses a stack to store operands and temporary values.

The following operations illustrate basic stack behavior:

```text
OP_CONSTANT 0
OP_CONSTANT 1
OP_ADD
OP_RETURN
```

If constant `0` contains `10` and constant `1` contains `20`, execution produces:

```text
10
20
30
```

The `OP_ADD` instruction removes the two operands and pushes their sum.

---

## 8. Standard Library Specification (Native C Functions)

Silt provides a small standard library implemented in C.

All native functions must be registered in `vm.globals` during VM initialization.

### 8.1 Native Function Signature

All native functions use the following function pointer signature:

```c
typedef Value (*NativeFn)(int argCount, Value* args);
```

- `argCount`: Number of arguments passed by the Silt program.
- `args`: Pointer to the array of argument values.
- Return value: A dynamically typed `Value`.

### 8.2 Standard Library Functions

| Function | Return Type | Behavior |
|---|---|---|
| `print(...args)` | `nil` | Print space-separated values followed by `\n` |
| `len(val)` | `num` | Length of string (bytes), list (elements), or map (keys) |
| `push(list, val)` | `nil` | Append `val` to the end of a list |
| `pop(list)` | `any` | Remove and return the last element of a list |
| `split(str, delim)` | `list` | Split `str` by `delim` into a list of strings |
| `trim(str)` | `str` | Strip leading and trailing ASCII whitespace |
| `to_num(val)` | `num \| nil` | Parse a string to a number; return `nil` on failure |
| `to_str(val)` | `str` | Convert any value to its string representation |
| `read_file(path)` | `str \| nil` | Read an entire file into a string; return `nil` on I/O error |
| `write_file(path, data)` | `bool` | Write string data to a path; return `true` on success |
| `clock()` | `num` | Return elapsed process CPU time in seconds |
| `exit(code)` | `never` | Terminate the process with an integer exit code |

### 8.3 Function Behavior

#### print(...args)

- Accepts zero or more arguments.
- Converts each argument to its string representation.
- Prints arguments separated by a single space.
- Appends a newline after printing.

Example:

```silt
print("Hello", "Silt", 42);
```

#### len(val)

- Returns the byte length of a string.
- Returns the element count of a list.
- Returns the number of keys in a map.
- Produces a runtime error for unsupported types.

#### push(list, val)

- Appends a value to the end of a list.
- Dynamically increases list capacity when required.
- Produces a runtime error if the first argument is not a list.

#### pop(list)

- Removes and returns the last element of a list.
- Produces a runtime error if the list is empty.
- Produces a runtime error if the argument is not a list.

#### split(str, delim)

- Splits a string using the specified delimiter.
- Returns a list containing the resulting strings.
- Supports multi-character delimiters.
- Produces a runtime error if either argument is not a string.

#### trim(str)

- Removes leading and trailing ASCII whitespace.
- Returns a new string containing the trimmed result.
- Does not modify the original string.

#### to_num(val)

- Converts a valid numeric string into a floating-point number.
- Returns `nil` if conversion fails.
- Must reject strings containing invalid trailing characters.

#### to_str(val)

- Converts any supported Silt value into a string.
- Must support `nil`, booleans, numbers, strings, lists, maps, functions, and native functions.

#### read_file(path)

- Opens the specified file in binary read mode.
- Reads the entire file into memory.
- Returns the file contents as a Silt string.
- Returns `nil` if the file cannot be opened or read.

#### write_file(path, data)

- Opens the specified file in binary write mode.
- Writes the supplied string data.
- Returns `true` if the complete write succeeds.
- Returns `false` if the operation fails.

#### clock()

- Returns process CPU time in seconds.
- Uses the standard C `clock()` function.
- Must handle clock errors appropriately.

#### exit(code)

- Terminates the Silt process.
- Uses the supplied integer exit code.

### 8.4 Native Function Requirements

- Native functions must validate their argument counts.
- Native functions must validate argument types.
- Invalid arguments must produce descriptive runtime errors.
- Native functions must use the `Value` representation.
- Native functions must not bypass garbage collector tracking.
- Memory allocated by native functions must be compatible with the Silt memory manager.
- File operations must handle errors safely.
- All native functions must be registered during VM initialization.

---

## 9. Memory Management & Garbage Collection

Silt uses automatic memory management through a **Mark-and-Sweep Garbage Collector (GC)**.

The garbage collector is responsible for tracking heap-allocated objects and freeing objects that are no longer reachable.

### 9.1 String Interning

All `ObjString` instances must be deduplicated using a global hash table:

```c
Table strings;
```

String interning requirements:

- Use FNV-1a hashing.
- Strings with identical contents must share the same interned object.
- Strings must remain immutable.
- Hash values must be cached inside each `ObjString`.
- String comparisons should use pointer equality when both strings are interned.

### 9.2 Garbage Collection Strategy

The garbage collector uses a **Tri-Color Mark-and-Sweep** approach.

Collection is triggered when:

```c
bytesAllocated > nextGC
```

The collector performs three conceptual stages:

1. **Mark Roots:** Identify all objects currently reachable from the VM.
2. **Trace References:** Recursively identify objects referenced by marked objects.
3. **Sweep:** Free all unmarked objects.

### 9.3 Garbage Collection Roots

The following objects must be treated as GC roots:

- VM value stack.
- Active `CallFrame` closures.
- Open upvalues.
- Global variable table.
- String intern table, with appropriate weak-reference handling.
- Active compiler state.
- Temporary objects protected during allocation.

### 9.4 Object Tracking

All heap-allocated objects must be stored in an intrusive linked list:

```c
Obj* objects;
```

Each object must contain a mark flag and a pointer to the next object.

```c
struct Obj {
    ObjType type;
    bool isMarked;
    struct Obj* next;
};
```

### 9.5 Mark Phase

The mark phase must:

- Mark objects referenced by the VM stack.
- Mark objects referenced by active call frames.
- Mark open upvalues.
- Mark global values.
- Trace references inside lists and maps.
- Trace function constants and closures.
- Trace object references held by other heap objects.

### 9.6 Sweep Phase

During sweeping:

- Traverse the linked list of allocated objects.
- Preserve marked objects.
- Free unmarked objects.
- Reset the mark flag on surviving objects.
- Update the allocation accounting.

After collection, update the next collection threshold:

```c
nextGC = bytesAllocated * 2;
```

### 9.7 Memory Management Requirements

- Every heap object must be tracked by the garbage collector.
- Every object type must have an appropriate destruction routine.
- Object references must be traced correctly.
- Temporary allocations must be protected from collection.
- Open upvalues must remain valid while referenced.
- The collector must not free reachable objects.
- All allocated memory must eventually be released.
- GC must work with nested lists, maps, functions, and closures.

### 9.8 Debugging & Stress Testing

The implementation must support a debug configuration:

```c
#define DEBUG_STRESS_GC
```

When enabled, garbage collection should run aggressively during allocations to expose missing GC roots and unprotected temporary objects.

The implementation must also be tested with:

```bash
-fsanitize=address,undefined
```

AddressSanitizer and UndefinedBehaviorSanitizer should report no memory errors during the test suite.


---

## 10. Binary Bytecode Format (`.sltc`)

Silt supports compiling source files into portable binary bytecode files using:

```bash
silt -c input.slt -o output.sltc
```

The `.sltc` format stores compiled instructions and their associated constants.

### 10.1 File Header

Every `.sltc` file must begin with a fixed binary header.

| Offset | Size | Field | Description |
|---|---|---|---|
| `0x00` | 4 bytes | Magic Header | ASCII `"SLTC"` (`0x53 0x4C 0x54 0x43`) |
| `0x04` | 2 bytes | Version | Major (`u8`), Minor (`u8`) — `0x00 0x01` |
| `0x06` | 4 bytes | Constant Count | Little-endian `u32` count of constants |
| `0x0A` | Variable | Constant Pool | Type tag + serialized value bytes |
| ... | 4 bytes | Code Length | Little-endian `u32` byte length of instructions |
| ... | Variable | Bytecode | Raw `uint8_t` instruction stream |

### 10.2 Serialization Rules

- All integer fields must use little-endian byte order.
- Floating-point values must use IEEE-754 64-bit representation.
- Strings must store their byte length followed by their raw UTF-8 bytes.
- Boolean values must use a defined type tag and one-byte value.
- `nil` must use a dedicated type tag.
- Constants must be serialized in the order they appear in the constant pool.
- The bytecode section must contain the complete instruction stream.

### 10.3 Constant Type Tags

The initial format must support the following constant types:

| Type Tag | Constant Type | Serialized Data |
|---|---|---|
| `0x00` | `nil` | No additional data |
| `0x01` | Boolean | One byte (`0` or `1`) |
| `0x02` | Number | IEEE-754 64-bit double |
| `0x03` | String | Little-endian `u32` length + string bytes |

Complex runtime objects such as lists, maps, closures, and native functions must not be serialized as ordinary constants in version 0.1.0.

### 10.4 File Validation

The bytecode loader must validate:

- Magic header.
- Supported format version.
- Constant count.
- Constant type tags.
- String lengths.
- Code length.
- Instruction stream boundaries.
- Operand boundaries.
- Truncated or corrupted files.

Invalid bytecode files must produce descriptive errors and must not be executed.

### 10.5 Portability Requirements

- The format must be independent of host endianness.
- The format must not serialize raw C pointers.
- The format must not serialize compiler-specific structure layouts.
- The format must use fixed-width integer types.
- The format must remain compatible across supported operating systems.

### 10.6 Versioning

The initial format version is:

```text
Major: 0
Minor: 1
```

Future incompatible format changes must increment the major version.

Compatible format extensions may increment the minor version.

The loader must reject unsupported major versions.


---

## 11. Repository Structure

The Silt project must use a modular directory structure.

Each subsystem must have a clearly defined responsibility and should be separated into its own source and header files.

### 11.1 Directory Layout

```text
silt/
├── REQUIREMENTS.md
├── Makefile
├── tests/
│   ├── arithmetic.slt
│   ├── variables.slt
│   ├── functions.slt
│   ├── closures.slt
│   ├── control_flow.slt
│   ├── lists.slt
│   ├── maps.slt
│   ├── strings.slt
│   └── gc.slt
└── src/
    ├── main.c
    ├── common.h
    ├── memory.h
    ├── memory.c
    ├── value.h
    ├── value.c
    ├── object.h
    ├── object.c
    ├── table.h
    ├── table.c
    ├── chunk.h
    ├── chunk.c
    ├── debug.h
    ├── debug.c
    ├── lexer.h
    ├── lexer.c
    ├── compiler.h
    ├── compiler.c
    ├── vm.h
    ├── vm.c
    ├── natives.h
    └── natives.c
```

### 11.2 File Responsibilities

| File | Responsibility |
|---|---|
| `main.c` | Entry point, CLI argument parsing, REPL, and file loader |
| `common.h` | Standard includes, debug flags, and shared definitions |
| `memory.h/.c` | Reallocation wrapper, object tracking, and mark-and-sweep GC |
| `value.h/.c` | Value representation, dynamic ValueArray, and `printValue()` |
| `object.h/.c` | Heap objects: String, List, Map, Function, Closure, Upvalue, and Native |
| `table.h/.c` | Open-addressing hash table with tombstone deletion |
| `chunk.h/.c` | Bytecode Chunk structure, `writeChunk()`, and line encoding |
| `debug.h/.c` | `disassembleChunk()` and `disassembleInstruction()` |
| `lexer.h/.c` | Scanner and Token definitions |
| `compiler.h/.c` | Pratt parser, local variable resolution, and bytecode emitter |
| `vm.h/.c` | VM structure, CallFrame stack, and main execution loop |
| `natives.h/.c` | C implementations of standard library functions |

### 11.3 Build Requirements

The project must include a Makefile supporting:

- Normal compilation.
- Debug compilation.
- Clean build artifact removal.
- Test execution.
- AddressSanitizer and UndefinedBehaviorSanitizer builds.

The default build must use:

```makefile
-std=c11 -Wall -Wextra -Werror -pedantic
```

### 11.4 Modular Design Requirements

- Every subsystem must expose a clear public interface through its header file.
- Implementation details should remain inside corresponding `.c` files.
- Circular dependencies between modules should be avoided.
- Shared types must be defined in appropriate headers.
- All source files must compile without warnings under the required compiler flags.

---

## 12. Implementation Roadmap

Silt must be implemented incrementally through seven development milestones.

Each milestone must be completed and tested before moving on to the next one.

### 12.1 Milestone 1 — Chunk & Disassembler

**Objective:** Establish the basic bytecode infrastructure.

Implement:

- `common.h`
- `memory.h/.c`
- `value.h/.c`
- `chunk.h/.c`
- `debug.h/.c`
- Initial `main.c` for testing.

Requirements:

- Implement the Chunk structure.
- Implement dynamic bytecode allocation.
- Implement the constant pool.
- Implement line-number tracking.
- Implement bytecode writing.
- Implement bytecode disassembly.
- Verify instructions by manually assembling a small Chunk.

Testing:

```bash
-fsanitize=address,undefined
```

**Completion Criteria:** A manually assembled Chunk must be disassembled correctly without memory errors.

### 12.2 Milestone 2 — Arithmetic VM

**Objective:** Build the initial stack-based virtual machine.

Implement:

- `vm.h/.c`
- Operand stack.
- Instruction pointer.
- Bytecode dispatch loop.

Initial opcodes:

- `OP_CONSTANT`
- `OP_ADD`
- `OP_SUB`
- `OP_MUL`
- `OP_DIV`
- `OP_NEG`
- `OP_RETURN`

Requirements:

- Implement stack push and pop operations.
- Implement arithmetic operations.
- Validate operand types.
- Detect stack overflow and underflow.
- Implement runtime error reporting.

**Completion Criteria:** The VM must execute basic arithmetic bytecode correctly.

### 12.3 Milestone 3 — Lexer & Expression Compiler

**Objective:** Compile basic Silt expressions into bytecode.

Implement:

- `lexer.h/.c`
- Pratt parsing in `compiler.h/.c`

Initial language features:

- Numeric literals.
- Boolean literals.
- `nil`.
- Unary operators.
- Binary arithmetic operators.
- Comparison operators.
- Grouping expressions.

Requirements:

- Implement token scanning.
- Implement operator precedence.
- Emit bytecode directly during parsing.
- Report syntax errors with line numbers.

**Completion Criteria:** Silt expressions must compile and execute without requiring an AST.

### 12.4 Milestone 4 — Strings & Hash Tables

**Objective:** Introduce strings and global variables.

Implement:

- `ObjString`
- FNV-1a hashing.
- String interning.
- `table.h/.c`
- Global variable storage.

Initial language features:

```silt
let x = 10;
let name = "Silt";

print(name);
print(x);
```

Requirements:

- Implement open-addressing hash tables.
- Support global variable declaration.
- Support global variable lookup.
- Support global variable assignment.
- Handle hash collisions.
- Implement string equality.

**Completion Criteria:** Silt must support strings and global variables.

### 12.5 Milestone 5 — Local Variables & Control Flow

**Objective:** Implement lexical scoping and conditional execution.

Implement:

- Local variable resolution.
- Block scopes.
- Jump instructions.
- Loop handling.
- Break and continue support.

Initial language features:

- `if`
- `else`
- `while`
- `for`
- `break`
- `continue`

Requirements:

- Implement `OP_GET_LOCAL`.
- Implement `OP_SET_LOCAL`.
- Implement `OP_JUMP`.
- Implement `OP_JUMP_IF_FALSE`.
- Implement `OP_LOOP`.
- Implement jump offset backpatching.
- Ensure local variables are removed when their scope ends.

**Completion Criteria:** Nested blocks, conditional statements, and loops must execute correctly.

### 12.6 Milestone 6 — Functions, Closures & Natives

**Objective:** Introduce function calls and native C integration.

Implement:

- `CallFrame`
- Function objects.
- Closure objects.
- Upvalue objects.
- Native function bridge.
- Function call stack.

Initial language features:

```silt
fn add(a, b) {
    return a + b;
}

print(add(10, 20));
```

Requirements:

- Implement `OP_CLOSURE`.
- Implement `OP_CALL`.
- Implement `OP_RETURN`.
- Implement `OP_GET_UPVALUE`.
- Implement `OP_SET_UPVALUE`.
- Implement `OP_CLOSE_UPVALUE`.
- Support recursive function calls.
- Support captured variables.
- Register native functions in `natives.c`.

**Completion Criteria:** Functions, recursion, closures, and native functions must work correctly.

### 12.7 Milestone 7 — Lists, Maps, GC & .sltc

**Objective:** Complete the core runtime and bytecode serialization.

Implement:

- `ObjList`
- `ObjMap`
- List indexing.
- Map indexing.
- Mark-and-sweep garbage collector.
- `.sltc` serialization.
- `.sltc` loading and validation.

Initial language features:

```silt
let numbers = [10, 20, 30];

push(numbers, 40);

print(numbers[0]);
print(len(numbers));

let user = {
    name: "Alice",
    age: 25
};

print(user.name);
```

Requirements:

- Implement `OP_BUILD_LIST`.
- Implement `OP_BUILD_MAP`.
- Implement `OP_INDEX_GET`.
- Implement `OP_INDEX_SET`.
- Implement garbage collection.
- Implement GC stress testing.
- Implement bytecode serialization.
- Implement bytecode loading.
- Validate corrupted bytecode files.

Testing:

```bash
-fsanitize=address,undefined
```

Enable:

```c
#define DEBUG_STRESS_GC
```

**Completion Criteria:** Silt must support its core data types, automatic memory management, and compiled `.sltc` files.

---

### 12.8 Final Project Completion Criteria

Silt version `0.1.0` is considered complete when:

- All seven milestones are implemented.
- The REPL works.
- Source files execute correctly.
- Bytecode compilation works.
- Bytecode disassembly works.
- All core language features pass tests.
- The standard library works.
- Garbage collection works reliably.
- The project builds with GCC and Clang.
- The project uses only standard C11 dependencies.
- No AddressSanitizer or UndefinedBehaviorSanitizer errors occur during testing.
