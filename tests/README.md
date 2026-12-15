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
| `neg.c` | `~(-2)` | 1 (currently fails to compile) |

`unary_deep.c` exercises seven temporaries. `neg.c` needs parenthesized expressions, which the parser doesn't support yet.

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
2. The test will automatically be picked up by `make test-all`

A test passes if it compiles to an executable. The executable is not run, so check the exit code by hand against the table above:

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

where `<expression>` is an integer literal preceded by any number of `~` and `-` operators.

More complex features will be added as the compiler develops.
