# Usage Guide

## Understanding the Compilation Process

The compiler takes a C source file and produces a **runnable executable** in one step. Internally it runs five stages; the last one calls the GNU assembler (`as`) and linker (`ld`) for you:

```
┌────────────┐   ┌────────┐   ┌─────┐   ┌─────┐   ┌──────────┐   ┌────────────┐
│ Source .c  │ → │ Tokens │ → │ AST │ → │ TAC │ → │ Assembly │ → │ Executable │
└────────────┘   └────────┘   └─────┘   └─────┘   └──────────┘   └────────────┘
                   lexer       parser    tac.c     codegen        as + ld
```

See [ARCHITECTURE.md](ARCHITECTURE.md) for what each stage does.

## Basic Usage

```bash
./compiler <source.c> <output>
```

- `<source.c>` - the C file to compile
- `<output>` - the name of the executable to create

**Example:**
```bash
./compiler return_2.c return_2
./return_2
echo $?  # Should print: 2
```

The program's result is its **exit code**, so use `echo $?` right after running it to see it. Exit codes are 0-255: a negative or larger value is reduced modulo 256 (e.g. `return -5;` exits with 251).

## What Gets Printed

The compiler prints its intermediate results to stdout:

```
=== Three Address Code ===
main:
    tmp.0 = -2
    tmp.1 = ~tmp.0
    return tmp.1
==========================

=== Generated Assembly ===
    .section .text
    .globl main
main:
    pushq   %rbp
    ...
==========================

Assembling to executable...

✓ Success! Executable created: my_program
Run it with: my_program
```

No `.s` or `.o` files are left behind: they are written to `/tmp/compiler_temp.s` and `/tmp/compiler_temp.o` and deleted afterwards.

---

## Supported C

Only a tiny subset of C is accepted so far:

```c
int main(void) {
    return <expression>;
}
```

where `<expression>` is an integer literal, optionally preceded by any number of the unary operators `~` (bitwise complement) and `-` (negation), and optionally wrapped in parentheses:

```c
return 42;
return ~2;       // exit code 253
return -~-2;     // exit code 255
return ~(-2);    // exit code 1
return -(-2);    // exit code 2
return ((7));    // exit code 7
```

Not supported yet: `--` (rejected, since it is the decrement operator), binary operators, variables, other functions, and anything else.

---

## Common Mistakes

### ❌ Missing output argument

```bash
./compiler test.c
# Usage: ./compiler <source> <dest>
```

Both arguments are required.

### ❌ Checking `$?` too late

```bash
./test
ls
echo $?    # Prints ls's exit code, not ./test's
```

### ❌ Writing `--2`

```c
return --2;   // Parse error: -- is one token (decrement), not two minus signs
return -(-2); // OK: parentheses keep the two minus signs apart
return - -2;  // OK: a space makes it two separate minus signs
```

---

## Debugging Tips

### See the tokens and the AST

```bash
make parser
./parser test.c
```

### Compare with GCC's assembly

```bash
gcc -S -O0 test.c -o gcc.s
cat gcc.s
```

### Assemble the output by hand

Copy the text between `=== Generated Assembly ===` and the closing `===` line into a file, then:

```bash
as test.s -o test.o
ld -dynamic-linker /lib64/ld-linux-x86-64.so.2 \
   /usr/lib/x86_64-linux-gnu/crt1.o /usr/lib/x86_64-linux-gnu/crti.o \
   test.o /usr/lib/x86_64-linux-gnu/crtn.o -lc -o test
./test; echo $?
```

This is exactly what `assembler.c` does. (`gcc test.s -o test` also works.)

---

## Requirements

- Linux on x86-64
- GNU binutils (`as`, `ld`) on your `PATH`
- glibc startup files in `/usr/lib/x86_64-linux-gnu/` (`crt1.o`, `crti.o`, `crtn.o`). This is the Debian/Ubuntu layout; on other distributions the paths in `assembler.c` may need changing.
