# Compiler Architecture

## Overview

This is a five-stage compiler that translates C source code to executable binaries:

```
Source Code (.c) → Lexer → Tokens → Parser → AST → TAC Generator → TAC → Code Generator → Assembly → Assembler → Executable
```

The compiler outputs executables directly (default: `a.out`).

## Components

### 1. Lexer (`lexer.h`, `lexer.c`)

**Purpose**: Converts source code into tokens (lexical analysis)

**Key Functions**:
- `Token* lex(char **input)` - Tokenizes one token from input
- `Token** tokenize(char *source, int *count)` - Tokenizes entire source
- `print_tokens()` - Debug output
- `free_tokens()` - Memory cleanup

**Token Types**:
- Keywords: `int`, `main`, `void`, `return`
- Symbols: `(`, `)`, `{`, `}`, `;`
- Arithmetic operators: `~` (`TOKEN_TILDE`), `-` (`TOKEN_MINUS`), `+` (`TOKEN_PLUS`), `*` (`TOKEN_MULTIPLY`), `/` (`TOKEN_DIVIDE`), `%` (`TOKEN_REMAINDER`), and `--` (`TOKEN_DECREMENT`, lexed as one token so `--2` is rejected instead of being read as `-(-2)`; the parser does not accept it yet)
- Logical operators: `!` (`TOKEN_NOT`), `&&` (`TOKEN_LOGICAL_AND`), `||` (`TOKEN_LOGICAL_OR`)
- Relational operators: `==` (`TOKEN_EQUAL`), `!=` (`TOKEN_NOT_EQUAL`), `<` (`TOKEN_LESS_THAN`), `>` (`TOKEN_GREATER_THAN`), `<=` (`TOKEN_LESS_OR_EQUAL`), `>=` (`TOKEN_GREATER_OR_EQUAL`)
- The longest match wins, so `!=`, `<=` and `>=` are single tokens. A lone `&`, `|` or `=` is an unrecognized character (bitwise operators and assignment are not supported yet)
- Literals: Integer numbers
- Special: `TOKEN_EOF`

**Example**:
```c
Input:  "int main(void) { return 2; }"
Output: [TOKEN_INT] [TOKEN_MAIN] [TOKEN_LPAREN] [TOKEN_VOID] ...
```

---

### 2. Parser (`parser.h`, `parser.c`)

**Purpose**: Converts tokens into Abstract Syntax Tree (syntax analysis)

**Key Functions**:
- `ASTNode* parse_program(Token **tokens)` - Entry point, parses entire program
- `ASTNode* parse_function()` - Parses function definition
- `ASTNode* parse_statement()` - Parses statements (return)
- `ASTNode* parse_expression(int min_precedence)` - Parses an expression, including binary operators, using precedence climbing (see **Operator Precedence** below). `parse_statement` passes `0`, which accepts every operator
- `ASTNode* parse_factor()` - Parses an integer literal, a unary `~` / `-` / `!` applied to another factor (so they nest), or a parenthesized expression
- `void free_ast(ASTNode *)` - Memory cleanup
- `void print_ast(ASTNode *, int)` - Debug output

**AST Node Types**:
- `NODE_PROGRAM` - Root node, contains function
- `NODE_FUNCTION` - Function definition with name and body
- `NODE_STATEMENT_RETURN` - Return statement with expression
- `NODE_EXPRESSION_INT` - Integer literal value
- `NODE_EXPRESSION_UNARY` - Unary operator (`UNARY_COMPLEMENT` for `~`, `UNARY_NEGATE` for `-`, `UNARY_NOT` for `!`) applied to an operand expression
- `NODE_EXPRESSION_BINARY` - Binary operator (a `BinaryOperator` such as `BINARY_ADD`) applied to a `left` and a `right` operand expression

**Example**:
```
Input Tokens: [int][main][(][void][)]...
Output AST:
  Program
    Function: main
      Return Statement
        Int Literal: 2
```

**Operator Precedence**: a higher number binds tighter, and every binary operator is left-associative.

- 50: `*` `/` `%`
- 45: `+` `-`
- 35: `<` `<=` `>` `>=`
- 30: `==` `!=`
- 10: `&&`
- 5: `||`

The table is the `binary_ops` array in `parser.c`. `parse_expression(min_precedence)` parses one factor, then keeps absorbing binary operators whose precedence is at least `min_precedence`. Each operator's right operand is parsed with a minimum one higher than the operator's own, so an operator of equal precedence is left for the loop (`1 - 2 - 3` is `(1 - 2) - 3`) while a tighter one is absorbed into the operand (`1 + 2 * 3` is `1 + (2 * 3)`). Unary operators are part of a factor, so they bind tighter than every binary operator (`-2 * 3` is `(-2) * 3`). Parentheses are part of a factor too: inside them `parse_expression` starts over at precedence `0`, so `(1 + 2) * 3` adds first. They leave no node in the AST and need nothing from the lexer or the TAC generator: `(` and `)` are ordinary tokens, and the shape of the tree already says how the expression is grouped.

**Example** (`return 1 + 2 * 3;`):
```
Return Statement
  Binary Operator: Add (+)
    Int Literal: 1
    Binary Operator: Multiply (*)
      Int Literal: 2
      Int Literal: 3
```

**Example** (`return (1 + 2) * 3;`):
```
Return Statement
  Binary Operator: Multiply (*)
    Binary Operator: Add (+)
      Int Literal: 1
      Int Literal: 2
    Int Literal: 3
```

Everything the parser accepts is lowered by the TAC generator and translated by the code generator.

---

### 3. TAC Generator (`tac.h`, `tac.c`)

**Purpose**: Lowers the AST into Three Address Code (TAC), a flat list of simple instructions that sits between the AST and the assembly. Every instruction has at most three operands (two sources and one destination), so nested expressions are broken into single steps whose results are stored in temporaries (`tmp.0`, `tmp.1`, ...). Control flow (the short-circuit operators `&&` and `||`) is expressed with labels and jumps.

**Key Functions**:
- `TacProgram* generate_tac(ASTNode *ast)` - Entry point, lowers the whole program
- `void print_tac(TacProgram *)` - Debug output
- `void free_tac(TacProgram *)` - Memory cleanup

**TAC Values** (`TacVal`):
- `TAC_VAL_CONSTANT` - An integer constant
- `TAC_VAL_TEMP` - A temporary variable (`tmp.N`)

**TAC Instructions** (`TacInstr`):
- `TAC_RETURN` - `return value`
- `TAC_UNARY` - `dst = op src`, where `op` is `TAC_COMPLEMENT` (`~`), `TAC_NEGATE` (`-`) or `TAC_NOT` (`!`, which gives `1` if `src` is `0` and `0` otherwise)
- `TAC_BINARY` - `dst = src1 op src2`, where `op` is `TAC_ADD`, `TAC_SUBTRACT`, `TAC_MULTIPLY`, `TAC_DIVIDE`, `TAC_REMAINDER`, or a comparison (`TAC_EQUAL`, `TAC_NOT_EQUAL`, `TAC_LESS_THAN`, `TAC_LESS_OR_EQUAL`, `TAC_GREATER_THAN`, `TAC_GREATER_OR_EQUAL`) that gives `0` or `1`
- `TAC_COPY` - `dst = src`
- `TAC_JUMP` - `jump target`: continue at a label
- `TAC_JUMP_IF_ZERO` - `jump_if_zero condition, target`: jump if the condition is zero, otherwise fall through to the next instruction
- `TAC_JUMP_IF_NOT_ZERO` - `jump_if_not_zero condition, target`: jump if the condition is not zero, otherwise fall through
- `TAC_LABEL` - `name:`, the position that jumps to `name` land on

**Labels** (`TacLabel`) are a prefix plus a number, printed like `and_false.0`. The numbers count up across the whole program, so every label is unique; the prefix only makes the output readable.

**How it works**: `lower_expression` walks the expression tree depth first. An integer literal becomes a constant and emits nothing. A unary expression lowers its operand first, then emits one instruction that stores its result in a new temporary. A binary expression (other than `&&` and `||`) lowers its left operand, then its right operand, then emits one `TAC_BINARY` that stores the result in a new temporary. Instruction order is therefore evaluation order (innermost operation first), and each temporary is assigned exactly once (the result of `&&` / `||` is the one exception: it is assigned in two places, but only one of them runs). `TacFunction.temp_count` records how many temporaries were used so the code generator can size the stack frame.

**Short-circuit evaluation**: `&&` and `||` must not evaluate their right operand when the left one already decides the result (`0 && x` is `0`, `1 || x` is `1`), so they cannot be a single instruction like the other operators. `lower_logical_and` emits the left operand, then `jump_if_zero` to a false label, then the right operand, then another `jump_if_zero`. The right operand's instructions come after the first jump, so a zero left operand skips them. Falling through both jumps means the result is `1`; the false label sets it to `0`. `lower_logical_or` is the mirror image: `jump_if_not_zero` to a true label, with the two results swapped. The result is always exactly `0` or `1`. The short-circuit also means a right operand that would crash (`0 && (1 / 0)`) never runs.

`tac.h` only forward-declares the AST type, so the code generator never depends on the AST.

**Example** (`return ~-2;`):
```
main:
    tmp.0 = -2
    tmp.1 = ~tmp.0
    return tmp.1
```

**Example** (`return (2 + 3) * 4 - 6 / 3 % 5;`):
```
main:
    tmp.0 = 2 + 3
    tmp.1 = tmp.0 * 4
    tmp.2 = 6 / 3
    tmp.3 = tmp.2 % 5
    tmp.4 = tmp.1 - tmp.3
    return tmp.4
```

**Example** (`return 1 && -2;`):
```
main:
    jump_if_zero 1, and_false.0
    tmp.0 = -2
    jump_if_zero tmp.0, and_false.0
    tmp.1 = 1
    jump and_end.1
and_false.0:
    tmp.1 = 0
and_end.1:
    return tmp.1
```
If the left operand were `0`, the first jump would skip `tmp.0 = -2` altogether.

---

### 4. Code Generator (`codegen.h`, `codegen.c`)

**Purpose**: Converts TAC into x86-64 assembly code

**Key Functions**:
- `char* generate_code(TacProgram *tac)` - Generates assembly from TAC
- `void write_assembly(const char *code, const char *filename)` - Writes to file

**Generated Assembly Structure**:
```asm
    .section .text          # Code section directive
    .globl main             # Make main visible to linker
main:                       # Function label
    pushq   %rbp            # Save base pointer
    movq    %rsp, %rbp      # Set up stack frame
    subq    $<size>, %rsp   # Reserve stack space for temporaries (only if there are any)
    ...                     # Code for each TAC instruction
    movl    <value>, %eax   # return: put the value in %eax
    movq    %rbp, %rsp      # Release the stack frame
    popq    %rbp            # Restore base pointer
    ret                     # Return from function
```

**Register Usage**:
- `%eax` - Return value (32-bit); also the dividend and the quotient of a division
- `%edx` - Remainder of a division (and the sign extension of the dividend)
- `%r10d` - Scratch register (memory-to-memory moves, arithmetic, comparisons, constant jump conditions)
- `%rbp` - Base pointer (stack frame)
- `%rsp` - Stack pointer

**Temporaries**: each temporary lives in its own 4-byte stack slot below the saved `%rbp` (`tmp.0` → `-4(%rbp)`, `tmp.1` → `-8(%rbp)`, ...). The frame size is `4 * temp_count` rounded up to a multiple of 16. The epilogue restores `%rsp` from `%rbp` before `popq %rbp`, because `%rsp` has moved.

**Unary Operators**: `~` and `-` copy `src` into `dst`'s slot (through `%r10d` when `src` is also a temporary, because `movl` cannot take two memory operands), then apply one instruction to the slot in place:
- `~` → `notl` (flip every bit)
- `-` → `negl` (two's-complement negation)

`!` compares instead: `cmpl $0, src` (a constant is loaded into `%r10d` first), then `movl $0, dst` and `sete dst`, so `dst` is `1` when `src` was `0` and `0` otherwise. As with the comparisons, clearing `dst` first is what makes the whole slot exactly `0` or `1`.

**Copy, jumps and labels** (TAC emits these for `&&` and `||`):
- `TAC_COPY` → `movl` (through `%r10d` when both sides are temporaries, like the unary case)
- `TAC_JUMP` → `jmp .L<name>`
- `TAC_JUMP_IF_ZERO` / `TAC_JUMP_IF_NOT_ZERO` → `cmpl $0, <condition>`, then `je` / `jne`. A constant condition is loaded into `%r10d` first, because `cmpl` cannot compare against an immediate.
- `TAC_LABEL` → `.L<name>:`, flush left. The TAC label `and_false.0` becomes `.Land_false.0`; the `.L` prefix keeps it out of the symbol table.

**Binary operators** (`dst = src1 op src2`):
- `+`, `-`, `*` → `movl src1, %r10d`, then `addl` / `subl` / `imull src2, %r10d`, then `movl %r10d, dst`. Working in a register avoids two memory operands (and `imull` cannot write to memory at all).
- `/`, `%` → `movl src1, %eax`, `cdq` (sign-extend `%eax` into `%edx`), `movl src2, %r10d` (`idivl` cannot take an immediate), `idivl %r10d`, then store `%eax` (the quotient) or `%edx` (the remainder). Both truncate toward zero, like C.
- `==`, `!=`, `<`, `<=`, `>`, `>=` → `movl src1, %r10d`, `cmpl src2, %r10d`, `movl $0, dst`, then `sete` / `setne` / `setl` / `setle` / `setg` / `setge dst`. `setcc` writes only one byte, so the `movl` that clears `dst` first (it does not change the flags) is what makes the whole slot exactly `0` or `1`. The comparisons are signed.

**Example** (`return 7 / 2;`, body only):
```asm
    movl    $7, %eax            # tmp.0 = 7 / 2
    cdq
    movl    $2, %r10d
    idivl   %r10d
    movl    %eax, -4(%rbp)
```

**Example** (`return 1 < 2;`, body only):
```asm
    movl    $1, %r10d           # tmp.0 = 1 < 2
    cmpl    $2, %r10d
    movl    $0, -4(%rbp)
    setl    -4(%rbp)
```

**Example** (`return 1 && -2;`):
```asm
    pushq   %rbp
    movq    %rsp, %rbp
    subq    $16, %rsp
    movl    $1, %r10d           # jump_if_zero 1, and_false.0
    cmpl    $0, %r10d
    je      .Land_false.0
    movl    $2, -4(%rbp)        # tmp.0 = -2
    negl    -4(%rbp)
    cmpl    $0, -4(%rbp)        # jump_if_zero tmp.0, and_false.0
    je      .Land_false.0
    movl    $1, -8(%rbp)        # tmp.1 = 1
    jmp     .Land_end.1         # jump and_end.1
.Land_false.0:
    movl    $0, -8(%rbp)        # tmp.1 = 0
.Land_end.1:
    movl    -8(%rbp), %eax      # return tmp.1
    movq    %rbp, %rsp
    popq    %rbp
    ret
```

**Example** (`return ~-2;`):
```asm
    pushq   %rbp
    movq    %rsp, %rbp
    subq    $16, %rsp
    movl    $2, -4(%rbp)        # tmp.0 = -2
    negl    -4(%rbp)
    movl    -4(%rbp), %r10d     # tmp.1 = ~tmp.0
    movl    %r10d, -8(%rbp)
    notl    -8(%rbp)
    movl    -8(%rbp), %eax      # return tmp.1
    movq    %rbp, %rsp
    popq    %rbp
    ret
```

---

### 5. Assembler (`assembler.h`, `assembler.c`)

**Purpose**: Converts assembly code to executable binary

**Key Functions**:
- `int assemble(const char *assembly_code, const char *output_file)` - Assembles to executable

**How it works (WITHOUT using GCC)**:

**Step 1: Assemble** with `as` (GNU assembler)
1. Writes assembly to `/tmp/compiler_temp.s`
2. Forks and executes: `as /tmp/compiler_temp.s -o /tmp/compiler_temp.o`
3. Creates object file (`.o`)

**Step 2: Link** with `ld` (GNU linker)
1. Forks and executes: `ld` with arguments:
   - `-dynamic-linker /lib64/ld-linux-x86-64.so.2` - Runtime linker
   - `/usr/lib/x86_64-linux-gnu/crt1.o` - C runtime startup
   - `/usr/lib/x86_64-linux-gnu/crti.o` - Constructor prologue
   - `/tmp/compiler_temp.o` - Our compiled code
   - `/usr/lib/x86_64-linux-gnu/crtn.o` - Constructor epilogue
   - `-lc` - Link C standard library
   - `-o a.out` - Output executable
2. Creates final executable

**Step 3: Cleanup**
- Removes temporary `.s` and `.o` files

**Why use `as`/`ld` instead of `gcc`**:
- More control over linking process
- Educational - shows what GCC does behind the scenes
- No dependency on GCC for final assembly
- Direct use of GNU binutils (as, ld)

**Why use fork/exec instead of system()**:
- Better error handling (check exact exit codes)
- More secure (no shell interpretation)
- Direct process control
- Proper architecture separation

---

### 6. Main Compiler (`compiler.c`)

**Purpose**: Orchestrates the entire compilation pipeline

**Workflow**:
1. Read source file → string
2. Lexical analysis → tokens
3. Parsing → AST
4. TAC generation → TAC
5. Print TAC to stdout
6. Code generation → assembly string
7. Print assembly to stdout
8. Assemble to executable → a.out
9. Clean up memory

**Usage**:
```bash
./compiler <source> <dest>
# Example: ./compiler input.c output
```

---

## Build System (`Makefile`)

### Targets

| Target | Description |
|--------|-------------|
| `make` or `make all` | Build the compiler |
| `make parser` | Build standalone parser (for debugging) |
| `make test` | Compile and show assembly for return_2.c |
| `make test-all` | Run all tests |
| `make test-verbose` | Run all tests with full output |
| `make clean` | Remove build artifacts |
| `make rebuild` | Clean and rebuild |

### Build Process

```
lexer.c     → (compile) → lexer.o     ┐
parser.c    → (compile) → parser.o    │
tac.c       → (compile) → tac.o       │
codegen.c   → (compile) → codegen.o   ├→ (link) → compiler
assembler.c → (compile) → assembler.o │
compiler.c  → (compile) → compiler.o  ┘
```

---

## Data Flow Example

### Input: `return_2.c`
```c
int main(void) {
    return 2;
}
```

### Stage 1: Lexer Output
```
TOKEN_INT("int")
TOKEN_MAIN("main")
TOKEN_LPAREN("(")
TOKEN_VOID("void")
TOKEN_RPAREN(")")
TOKEN_LBRACE("{")
TOKEN_RETURN("return")
TOKEN_NUMBER("2")
TOKEN_SEMICOLON(";")
TOKEN_RBRACE("}")
TOKEN_EOF
```

### Stage 2: Parser Output (AST)
```
Program
└── Function: "main"
    └── Return Statement
        └── Int Literal: 2
```

### Stage 3: TAC Generator Output
```
main:
    return 2
```

### Stage 4: Code Generator Output
```asm
    .section .text
    .globl main
main:
    pushq   %rbp
    movq    %rsp, %rbp
    movl    $2, %eax
    movq    %rbp, %rsp
    popq    %rbp
    ret
```

### Stage 5: Assembler Output
```bash
# Assembler automatically creates executable
./a.out
echo $?  # Outputs: 2
```

---

## Memory Management

Each component is responsible for cleaning up its allocations:

- **Lexer**: Allocates tokens and their values → `free_tokens()`
- **Parser**: Allocates AST nodes and strings → `free_ast()`
- **TAC Generator**: Allocates the TAC program, function and instruction array → `free_tac()`
- **Code Generator**: Allocates assembly string → caller must `free()`
- **Main**: Allocates source file buffer → `free(source)`

---

## Testing

### Test Suite (`tests/`)
Each test is a small program, `int main(void) { return <expression>; }`. Its expected exit code is in `tests/expected_exit_codes.txt`, and `tests/README.md` lists every program with its code. They are grouped by what they exercise:
- `return_*.c`, `complement*.c`, `negate*.c`, `unary_deep.c`, `neg.c` - literals, the unary `~` and `-`, nesting, and a parenthesized expression
- `add.c` to `deep_expression.c` - `+ - * / %`: precedence, associativity, signed division and remainder, twenty temporaries
- `*_boundaries.c`, `compare_*.c`, `*_precedence.c` - the six comparisons (each at less / equal / greater), signed comparison, precedence
- `and_*.c`, `or_*.c`, `logical_*.c`, `many_labels.c`, `short_circuit_*.c` - `&&` and `||`: truth tables, precedence, chains, label uniqueness, and short-circuiting past a division by zero
- `not_*.c`, `complement_of_not.c` - the unary `!`

### Test Script (`run_tests.sh`)
Automatically:
1. Compiles each test file
2. Verifies an executable is created, then runs it and compares its exit code with `tests/expected_exit_codes.txt` (a test with no entry only has to compile)
3. Reports pass/fail
4. Cleans up artifacts

With `POISON_STACK=1` it also fills the stack with junk before each program starts (`tests/support/poison_stack.c`), so generated code that reads a stack slot it never wrote fails instead of getting lucky with zeros.

### Manual Verification
```bash
./compiler tests/return_42.c test_42
./test_42
echo $?  # Should output 42
```

---

## Future Extensions

Following the "Writing a C Compiler" book chapters:

1. **Control flow** (`if`, `while`, `for`)
2. **Local variables** and scope
3. **Function calls** and parameters
4. **Pointers** and arrays
5. **Preprocessor** directives

(Unary, binary, logical and relational operators are done.)

Each addition will require updates to all stages: lexer, parser, TAC generator, and code generator.
