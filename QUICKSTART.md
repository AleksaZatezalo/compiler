# Quick Start Guide

## TL;DR

```bash
make                                    # Build compiler
./compiler test.c test                  # Compile C → executable
./test && echo "Exit code: $?"          # Run
```

## 5-Minute Tutorial

### 1. Build the Compiler

```bash
make
```

You should see:
```
gcc -Wall -Wextra -std=c99 -g -c compiler.c -o compiler.o
gcc -Wall -Wextra -std=c99 -g -c lexer.c -o lexer.o
gcc -Wall -Wextra -std=c99 -g -c parser.c -o parser.o
gcc -Wall -Wextra -std=c99 -g -c tac.c -o tac.o
gcc -Wall -Wextra -std=c99 -g -c codegen.c -o codegen.o
gcc -Wall -Wextra -std=c99 -g -c assembler.c -o assembler.o
gcc -Wall -Wextra -std=c99 -g -o compiler compiler.o lexer.o parser.o tac.o codegen.o assembler.o
```

### 2. Create a Test Program

```bash
cat > hello.c << 'EOF'
int main(void) {
    return 42;
}
EOF
```

### 3. Compile It

```bash
./compiler hello.c hello
```

You'll see:
```
=== Three Address Code ===
main:
    return 42
==========================

=== Generated Assembly ===
    .section .text
    .globl main
main:
    pushq   %rbp
    movq    %rsp, %rbp
    movl    $42, %eax
    movq    %rbp, %rsp
    popq    %rbp
    ret
==========================

Assembling to executable...

✓ Success! Executable created: hello
Run it with: hello
```

### 4. Run It

```bash
./hello
echo $?
```

Output: `42` ✅

---

## What Just Happened?

```
hello.c     →  tokens  →  AST  →  TAC        →  assembly         →  hello (executable)
(C source)                         return 42     movl $42, %eax      (machine code)
```

The compiler ran every step itself: lexing, parsing, lowering to Three Address Code (TAC), and generating x86-64 assembly. For the last step it called the GNU assembler (`as`) and linker (`ld`). See [ARCHITECTURE.md](ARCHITECTURE.md) for details.

---

## Run the Test Suite

```bash
make test-all
```

Expected output:
```
======================================
Running Parser Tests
======================================

Testing add ... PASS
Testing and_binds_tighter ... PASS
Testing and_chain ... PASS
Testing and_chain_zero ... PASS
Testing and_evaluates_right ... PASS
...
Testing sub_left_assoc ... PASS
Testing sub_negative_result ... PASS
Testing unary_deep ... PASS
Testing unary_with_binary ... PASS

======================================
Test Results
======================================
Total:  88
Passed: 88
Failed: 0

All tests passed!
```

Each test is compiled, run, and its exit code compared with the one listed in `tests/expected_exit_codes.txt`. (The middle of the list is left out above, and the total grows as tests are added.)

---

## Try Different Values

```bash
# Return 0
echo 'int main(void) { return 0; }' > zero.c
./compiler zero.c zero && ./zero; echo $?
# Output: 0

# Return 255
echo 'int main(void) { return 255; }' > max.c
./compiler max.c max && ./max; echo $?
# Output: 255

# Unary operators
echo 'int main(void) { return ~-2; }' > unary.c
./compiler unary.c unary && ./unary; echo $?
# Output: 1

# Arithmetic, comparisons and parentheses
echo 'int main(void) { return (2 + 3) * 4 - 100 / 7 % 5; }' > math.c
./compiler math.c math && ./math; echo $?
# Output: 16

# && and || skip their right side when the left one decides the result,
# so this does not crash even though it divides by zero
echo 'int main(void) { return 0 && (1 / 0); }' > skip.c
./compiler skip.c skip && ./skip; echo $?
# Output: 0
```

---

## Makefile Commands

| Command | What It Does |
|---------|--------------|
| `make` | Build the compiler |
| `make test` | Compile and run return_2.c |
| `make test-all` | Run all tests |
| `make clean` | Remove build files |
| `make help` | Show all commands |

---

## Project Structure

```
compiler/           # Your current directory
├── compiler        # Executable (built by make)
├── compiler.c      # Main program
├── lexer.c/h       # Tokenizer
├── parser.c/h      # AST builder
├── tac.c/h         # AST → Three Address Code
├── codegen.c/h     # TAC → assembly
├── assembler.c/h   # Runs as + ld to make the executable
├── Makefile        # Build system
└── tests/          # Test files
```

---

## Common Issues

### "command not found: ./compiler"

**Problem:** Compiler not built  
**Solution:** Run `make` first

### "Error: Assembly failed" / "Error: Linking failed"

**Problem:** `as` or `ld` is missing, or the C startup files aren't in `/usr/lib/x86_64-linux-gnu/`  
**Solution:** Install binutils and the libc development files (e.g. `sudo apt install binutils libc6-dev`)

### "No such file or directory"

**Problem:** Wrong file path  
**Solution:** Use `ls` to check files exist

---

## Next Steps

1. **Read the docs:**
   - `README.md` - Project overview
   - `USAGE.md` - Detailed usage guide
   - `ARCHITECTURE.md` - How it works
   - `TESTING.md` - Testing guide

2. **Explore the code:**
   ```bash
   cat lexer.c      # See how tokenization works
   cat parser.c     # See how parsing works
   cat tac.c        # See how the AST becomes TAC
   cat codegen.c    # See how code generation works
   ```

3. **Follow the book:**
   This implements Chapters 1 to 4 of "Writing a C Compiler".
   Next up: local variables (Chapter 5), then control flow.

---

## Getting Help

```bash
# See all make commands
make help

# View a source file
cat compiler.c

# Check what files exist
ls -lh

# Test if compiler works
make test-all
```

---

## Clean Up

```bash
# Remove build files and assembly
make clean

# Remove everything generated
make distclean

# Rebuild from scratch
make rebuild
```

---

**You're ready to go! Try compiling something!** 🚀
