# Test Suite

This directory contains test cases for the C compiler.

## Current Tests

| Test | Returns | Expected exit code |
|------|---------|--------------------|
| `return_0.c` | `0` | 0 |
| `return_42.c` | `42` | 42 |
| `return_100.c` | `100` | 100 |
| `complement.c` | `~2` | 253 |
| `complement_nested.c` | `~~5` | 5 |
| `negate.c` | `-5` | 251 |
| `negate_complement.c` | `~-2` | 1 |
| `unary_deep.c` | `-~-~~-~2` | 254 |
| `neg.c` | `~(-2)` | 1 |

`unary_deep.c` exercises seven temporaries. `neg.c` exercises a parenthesized expression.

## Running Tests

From the project root directory:

```bash
# Run all tests
make test-all

# Run all tests with verbose output
make test-verbose

# Run single test
make test
```

## Adding New Tests

To add a new test case:

1. Create a new `.c` file in this directory
2. Add a line `<name> <expected exit code>` to `expected_exit_codes.txt` (the name is the file name without `.c`)
3. The test will automatically be picked up by `make test-all`

`make test-all` compiles each test. For every test listed in `expected_exit_codes.txt` it also runs the program and checks that it exits with that code; a test with no entry only has to compile. To check one by hand:

```bash
./compiler tests/negate.c t && ./t; echo $?   # 251
```

## Test File Format

Currently supports a single return statement:

```c
int main(void) {
    return <expression>;
}
```

where `<expression>` is an integer literal preceded by any number of `~` and `-` operators, optionally wrapped in parentheses.

More complex features will be added as the compiler develops.
