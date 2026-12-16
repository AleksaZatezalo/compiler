# Testing Guide

## Quick Start

```bash
# Build the compiler
make

# Run all tests
make test-all

# Run single test with output
make test

# Run all tests with full output
make test-verbose
```

## Test Commands

| Command | Description |
|---------|-------------|
| `make test` | Compile and run `return_2.c`, showing TAC, assembly and the exit code |
| `make test-all` | Compile all tests in `tests/`, run them, and check their exit codes |
| `POISON_STACK=1 make test-all` | The same, with the stack filled with junk before each program starts. Catches generated code that reads a stack slot it never wrote, which a clean (all-zero) stack can hide |
| `make test-verbose` | Compile all tests showing full output (does not run them) |
| `./run_tests.sh` | Run test script directly |

## Manual Testing

```bash
# Build the compiler
make

# Compile a specific file straight to an executable
./compiler tests/return_42.c test_42

# Run it and check the exit code
./test_42
echo $?  # Should print 42
```

## Understanding Test Output

### Normal Output (test-all)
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

(The middle of the list is left out here, and the total grows as tests are added.)

**Important:** a test passes if the compiler succeeds and produces an executable and, when `tests/expected_exit_codes.txt` lists the test, the executable exits with that code. A wrong exit code shows up as `FAIL (exit code 4, expected 3)`. A test with no entry in that file only has to compile.

### Verbose Output (test-verbose)
Shows the TAC and the generated assembly for every test:
```
=== Compiling tests/return_42.c ===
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

✓ Success! Executable created: a.out
Run it with: a.out
```

## Adding New Tests

1. Create a new `.c` file in `tests/` directory:
   ```bash
   echo 'int main(void) { return 255; }' > tests/return_255.c
   ```

2. Run tests - new file is automatically detected:
   ```bash
   make test-all
   ```

## Test File Requirements

Currently, test files must follow this format:

```c
int main(void) {
    return <expression>;
}
```

Where `<expression>` is built from integer literals, the unary operators `~ - !`, the binary operators `+ - * / % < <= > >= == != && ||`, and parentheses (e.g. `(1 + 2) * 3`). See `USAGE.md` for the precedence table.

Add the expected exit code to `tests/expected_exit_codes.txt` (see `tests/README.md`) so the script checks it.

## Debugging Failed Tests

If a test fails:

1. Run it in verbose mode to see output:
   ```bash
   make test-verbose
   ```

2. Run it directly to see errors:
   ```bash
   ./compiler tests/failing_test.c failing_test
   ```

3. Check the error message to see which stage failed:
   - `Error: unrecognized character` - lexer
   - `Parse error: ...` - parser
   - `Error: ... in TAC generation` - TAC generator
   - `Error: ... in code generation` - code generator
   - `Error: Assembly failed` / `Error: Linking failed` - the generated assembly is invalid, or `as`/`ld` are missing

4. Inspect the tokens and AST:
   ```bash
   make parser
   ./parser tests/failing_test.c
   ```

## CI/CD Integration

The test suite can be integrated into CI/CD pipelines:

```bash
# Exit code 0 if all tests pass, 1 if any fail
./run_tests.sh
echo $?  # Check exit code
```

## Test Coverage

Current tests cover:
- ✅ Simple return statements
- ✅ Different integer values (0, 2, 42, 100)
- ✅ Unary `~`, `-` and `!`, including nesting (`~~5`, `~-2`, `-~-~~-~2`, `!!7`)
- ✅ Parenthesized expressions (`neg.c`)
- ✅ Arithmetic `+ - * / %`: precedence, associativity, signed division and remainder
- ✅ The six comparisons, each at its boundaries, signed
- ✅ `&&` and `||`: truth tables, precedence, short-circuiting (a division by zero on the skipped side)
- ✅ Exit codes are checked automatically (`tests/expected_exit_codes.txt`)

Future tests will cover:
- ⏳ Variables
- ⏳ Multiple statements
- ⏳ Function calls
- ⏳ Control flow
