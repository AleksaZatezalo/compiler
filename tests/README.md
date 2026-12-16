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
| `add.c` | `1 + 2` | 3 |
| `sub.c` | `10 - 4` | 6 |
| `sub_negative_result.c` | `3 - 5` | 254 |
| `mul.c` | `6 * 7` | 42 |
| `div.c` | `100 / 7` | 14 |
| `div_truncates_toward_zero.c` | `-7 / 2` | 253 |
| `div_negative_divisor.c` | `7 / -2` | 253 |
| `rem.c` | `100 % 7` | 2 |
| `rem_negative_dividend.c` | `-7 % 3` | 255 |
| `rem_negative_divisor.c` | `7 % -3` | 1 |
| `mul_precedence.c` | `2 + 3 * 4` | 14 |
| `parens_override.c` | `(2 + 3) * 4` | 20 |
| `sub_left_assoc.c` | `10 - 3 - 2` | 5 |
| `div_left_assoc.c` | `100 / 5 / 2` | 10 |
| `rem_left_assoc.c` | `100 % 7 % 3` | 2 |
| `parens_right_group.c` | `10 - (3 - 2)` | 9 |
| `unary_with_binary.c` | `~-5 + 10 - -3` | 17 |
| `many_temps.c` | `1 + 2 + 3 + ... + 20` | 210 |
| `large_constants.c` | `100000 * 3 % 256` | 224 |
| `deep_expression.c` | `((1 + 2) * (3 + 4) - (5 - 6) * 7) / 2 % 100` | 14 |
| `lt_boundaries.c` | `(1 < 2) + (2 < 2) * 2 + (3 < 2) * 4` | 1 |
| `le_boundaries.c` | `(1 <= 2) + (2 <= 2) * 2 + (3 <= 2) * 4` | 3 |
| `gt_boundaries.c` | `(1 > 2) + (2 > 2) * 2 + (3 > 2) * 4` | 4 |
| `ge_boundaries.c` | `(1 >= 2) + (2 >= 2) * 2 + (3 >= 2) * 4` | 6 |
| `eq_boundaries.c` | `(1 == 2) + (2 == 2) * 2 + (3 == 2) * 4` | 2 |
| `ne_boundaries.c` | `(1 != 2) + (2 != 2) * 2 + (3 != 2) * 4` | 5 |
| `compare_signed.c` | `(-1 < 1) + (-5 <= -5) * 2 + (-1 > -2) * 4 + (-2 >= -1) * 8` | 7 |
| `compare_gives_one.c` | `(5 > 3) * 10 + (7 == 7)` | 11 |
| `relational_precedence.c` | `1 + 2 < 4 && 5 - 1 >= 4` | 1 |
| `equality_precedence.c` | `2 < 3 == 1 > 0 != 0` | 1 |
| `relational_left_assoc.c` | `3 > 2 > 1` | 0 |
| `and_table.c` | `(0 && 0) + (0 && 1) * 2 + (1 && 0) * 4 + (1 && 1) * 8` | 8 |
| `or_table.c` | `(0 \|\| 0) + (0 \|\| 1) * 2 + (1 \|\| 0) * 4 + (1 \|\| 1) * 8` | 14 |
| `logical_normalizes_sum.c` | `(5 && 7) + (0 \|\| 9) * 2` | 3 |
| `short_circuit_and.c` | `0 && (1 / 0)` | 0 |
| `short_circuit_or.c` | `1 \|\| (1 / 0)` | 1 |
| `short_circuit_nested.c` | `(0 && (1 % 0)) \|\| (1 \|\| (5 / 0))` | 1 |
| `short_circuit_in_comparison.c` | `2 > 1 \|\| 1 / 0 > 0` | 1 |
| `and_evaluates_right.c` | `1 && (6 / 2)` | 1 |
| `and_right_gives_zero.c` | `1 && (2 - 2)` | 0 |
| `or_evaluates_right.c` | `0 \|\| (6 / 2)` | 1 |
| `labels_many_arith.c` | `(1 && 2) + (0 && 3) + (0 \|\| 4) + (5 && 0) + (6 \|\| 7) + (8 && 9)` | 4 |
| `compare_many.c` | sixty comparisons added together | 60 |
| `false_compare_equals_zero.c` | `(1 > 2) == 0` | 1 |
| `false_compares_in_or.c` | `(2 < 1) \|\| (3 < 2)` | 0 |
| `compare_feeds_division.c` | `100 / ((1 < 2) + 1)` | 50 |
| `not_zero.c` | `!0` | 1 |
| `not_nonzero.c` | `!5` | 0 |
| `not_negative.c` | `!-3` | 0 |
| `not_not.c` | `!!7` | 1 |
| `not_triple.c` | `!!!7` | 0 |
| `not_parens.c` | `!(1 + 2)` | 0 |
| `not_table.c` | `!0 + !1 * 2 + !5 * 4 + !!3 * 8` | 9 |
| `not_binds_tighter.c` | `(!2 == 3) + !(2 == 3) * 2` | 2 |
| `not_of_complement.c` | `!~-1` | 1 |
| `complement_of_not.c` | `~!0` | 254 |
| `not_short_circuit.c` | `!(0 && (1 / 0))` | 1 |
| `not_in_logic.c` | `(!0 && !0) + (!1 \|\| !0) * 2 + (!1 && !0) * 4` | 3 |
| `not_feeds_division.c` | `100 / (!0 + 1)` | 50 |
| `not_false_in_or.c` | `!1 \|\| !2` | 0 |
| `not_equals_zero.c` | `!1 == 0` | 1 |

`unary_deep.c` exercises seven temporaries. `neg.c` exercises a parenthesized expression. `and_normalizes.c` and `or_normalizes.c` check that `&&` and `||` give exactly 1, not the operand's value. `and_binds_tighter.c` and `or_after_and.c` check that `&&` binds tighter than `||`. `many_labels.c` puts sixteen labels in one function, so it would fail to assemble if two labels ever got the same name.

`div_truncates_toward_zero.c`, `div_negative_divisor.c` and the `rem_negative_*.c` tests check C's rules for signed division: the quotient rounds toward zero and the remainder takes the sign of the dividend. Each `*_boundaries.c` test runs one comparison with the left side smaller than, equal to and greater than the right side, weighted 1, 2 and 4, so every operator has its own expected code. The `short_circuit_*.c` tests put a division by zero on the right of `&&` or `||`: the program only survives if that side is never run. `false_compare_equals_zero.c`, `false_compares_in_or.c` and `compare_feeds_division.c` use a false comparison where all 32 bits matter, so they catch generated code that leaves junk in the upper bits of a comparison result; they only fail reliably with `POISON_STACK=1` (see below). The same goes for `not_feeds_division.c`, `not_false_in_or.c` and `not_equals_zero.c`, which use a false `!` result. `not_binds_tighter.c` checks that `!` binds tighter than `==`, so `!2 == 3` means `(!2) == 3`.

## Running Tests

From the project root directory:

```bash
# Run all tests
make test-all

# Run all tests with the stack filled with junk first. Generated code that reads a
# stack slot it never wrote (or assumes a slot starts as zero) then fails instead
# of getting lucky.
POISON_STACK=1 make test-all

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

where `<expression>` is built from integer literals, the unary operators `~ - !`, the binary operators `+ - * / % < <= > >= == != && ||`, and parentheses.

More complex features will be added as the compiler develops.
