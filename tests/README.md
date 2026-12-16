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
| `and_true.c` | `1 && 2` | 1 |
| `and_false_left.c` | `0 && 5` | 0 |
| `and_false_right.c` | `5 && 0` | 0 |
| `or_true_left.c` | `3 \|\| 0` | 1 |
| `or_true_right.c` | `0 \|\| 7` | 1 |
| `or_false.c` | `0 \|\| 0` | 0 |
| `and_normalizes.c` | `5 && 7` | 1 |
| `or_normalizes.c` | `9 \|\| 0` | 1 |
| `logical_negative.c` | `-1 && -2` | 1 |
| `logical_falsy_unary.c` | `~(-1) \|\| 0` | 0 |
| `and_binds_tighter.c` | `1 \|\| 0 && 0` | 1 |
| `or_after_and.c` | `0 && 1 \|\| 1` | 1 |
| `logical_parens.c` | `(1 \|\| 0) && 0` | 0 |
| `logical_nested.c` | `(1 && (0 \|\| (1 && (0 \|\| 3))))` | 1 |
| `and_chain.c` | `1 && 2 && 3 && 4 && 5` | 1 |
| `and_chain_zero.c` | `1 && 2 && 0 && 4` | 0 |
| `or_chain.c` | `0 \|\| 0 \|\| 0 \|\| 9` | 1 |
| `many_labels.c` | `(1 && 2) && (0 \|\| 3) && (4 && (0 \|\| 5)) && ((6 && 7) \|\| 0)` | 1 |

`unary_deep.c` exercises seven temporaries. `neg.c` exercises a parenthesized expression. `and_normalizes.c` and `or_normalizes.c` check that `&&` and `||` give exactly 1, not the operand's value. `and_binds_tighter.c` and `or_after_and.c` check that `&&` binds tighter than `||`. `many_labels.c` puts sixteen labels in one function, so it would fail to assemble if two labels ever got the same name.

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
