# Silt (`.slt`)

**Silt** is a lightweight, zero-dependency, dynamically typed scripting language written in pure C11. It compiles source code in a single pass directly to bytecode and executes it on a stack-based virtual machine with automatic mark-and-sweep garbage collection.

---

## Features

- **Zero External Dependencies:** Compiles cleanly with standard C11 (`-Wall -Wextra -Werror -pedantic`).
- **Single-Pass Bytecode Compiler:** Pratt parser compiling straight to bytecode without building an intermediate AST.
- **Stack-Based VM:** Supports closures, upvalues, lexical block scoping, recursion, and a C native function bridge.
- **Rich Built-in Data Types:** `nil`, booleans, 64-bit numbers, interned strings, dynamic lists (`[]`), and string-keyed maps (`{}`).
- **Mark-and-Sweep Garbage Collector:** Automatic heap management with `DEBUG_STRESS_GC` and ASan/UBSan verification.
- **Portable `.sltc` Bytecode:** Compile `.slt` scripts ahead of time into validated binary bytecode files.

---

## Quick Start

### Build & Test

```bash
make          # Build the silt binary
make test     # Run unit tests with AddressSanitizer & UndefinedBehaviorSanitizer
```

### Usage

```bash
./silt                            # Launch interactive REPL
./silt script.slt                 # Compile and execute a source file
./silt -c script.slt -o out.sltc  # Compile source to binary bytecode
./silt out.sltc                   # Execute pre-compiled bytecode
./silt -d script.slt              # Disassemble bytecode instructions
```

---

## Example

```silt
// Filter comma-separated scores above a threshold
let threshold = 75;

fn parse_valid_score(line) {
    let cols = split(trim(line), ",");
    if (len(cols) < 2) {
        return nil;
    }

    let score = to_num(cols[1]);
    return (score != nil and score >= threshold) ? score : nil;
}

let samples = ["alice,88", "bob,62", "charlie,95"];
let passed = [];

for (let i = 0; i < len(samples); i = i + 1) {
    let result = parse_valid_score(samples[i]);
    if (result != nil) {
        push(passed, result);
    }
}

print("Passed scores:", passed); // Passed scores: [88, 95]
```

---

## Standard Library (Built-in Natives)

| Function | Description |
| :--- | :--- |
| `print(...args)` | Print space-separated values followed by a newline |
| `len(val)` | Length of a string, list, or map |
| `push(list, val)` | Append `val` to a list |
| `pop(list)` | Remove and return the last element of a list |
| `split(str, delim)` | Split `str` by `delim` into a list of strings |
| `trim(str)` | Strip leading and trailing ASCII whitespace |
| `to_num(val)` | Parse a string/bool into a number (returns `nil` on failure) |
| `to_str(val)` | Convert any value to a string |
| `read_file(path)` | Read an entire file as a string (returns `nil` on error) |
| `write_file(path, data)` | Write string data to a file (returns `true` on success) |
| `clock()` | Elapsed process CPU time in seconds |
| `exit(code)` | Terminate the process with exit code `code` |

---

## Architecture

```text
[.slt Source] ──> Lexer ──> Single-Pass Compiler ──> Chunk (Bytecode) ──> Stack VM <──> Native C Bridge
                                                         │
                                                         └──> .sltc Binary File
```

## License

MIT License — see [LICENSE](LICENSE) for details.
