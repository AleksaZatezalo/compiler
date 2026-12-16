#!/bin/bash
#
# Compile every tests/*.c file with ./compiler and report PASS/FAIL.
# A test passes if the compiler exits with 0 and produces an executable.
# If tests/expected_exit_codes.txt has a line "<test name> <exit code>" for the
# test, the executable is also RUN and must exit with that code. A test with no
# entry only has to compile.
# POISON_STACK=1 ./run_tests.sh fills the stack with junk before each test program
# starts (tests/support/poison_stack.c), so generated code that reads a stack slot
# it never wrote fails instead of getting lucky with zeros.
# Exits 0 if every test passed, 1 otherwise. Run from the project root.

# Colors for output
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo "======================================"
echo "Running Parser Tests"
echo "======================================"
echo ""

# Check if compiler exists
if [ ! -f "./compiler" ]; then
    echo -e "${RED}Error: compiler executable not found${NC}"
    echo "Run 'make' first to build the compiler"
    exit 1
fi

# Counter for test results
PASSED=0
FAILED=0
TOTAL=0

# Expected exit codes: one "<test name> <exit code>" per line, '#' starts a comment
EXPECTED_FILE="tests/expected_exit_codes.txt"

# Print the expected exit code of a test, or nothing if it has no entry
expected_exit_code() {
    [ -f "$EXPECTED_FILE" ] || return 0
    awk -v name="$1" '$1 == name { print $2; exit }' "$EXPECTED_FILE"
}

# Stop a test program that never finishes (a bug in the generated code could loop)
RUNNER=""
if command -v timeout > /dev/null 2>&1; then
    RUNNER="timeout 10"
fi

# With POISON_STACK=1, build the library that fills each test program's stack
# with junk (it is loaded into the test programs only, not into the compiler)
POISON_LIB=""
if [ -n "$POISON_STACK" ]; then
    POISON_LIB="$(pwd)/test_poison_stack.so"
    if ! gcc -O0 -fPIC -shared -o "$POISON_LIB" tests/support/poison_stack.c; then
        echo -e "${RED}Error: could not build the stack poisoning library${NC}"
        exit 1
    fi
    echo "Stack poisoning is ON: test programs start with junk on the stack"
    echo ""
fi

# Function to run a single test
run_test() {
    local test_file=$1
    local test_name=$(basename "$test_file" .c)
    local output_file="test_${test_name}"
    
    TOTAL=$((TOTAL + 1))
    
    echo -n "Testing $test_name ... "
    
    # Run the compiler on the test file
    if ./compiler "$test_file" "$output_file" > /dev/null 2>&1; then
        # Check if executable was created
        if [ -f "$output_file" ]; then
            local expected
            expected=$(expected_exit_code "$test_name")
            if [ -z "$expected" ]; then
                # No expected exit code listed: compiling is all that is checked
                echo -e "${GREEN}PASS${NC}"
                PASSED=$((PASSED + 1))
            else
                LD_PRELOAD="$POISON_LIB" $RUNNER "./$output_file"
                local actual=$?
                if [ "$actual" = "$expected" ]; then
                    echo -e "${GREEN}PASS${NC}"
                    PASSED=$((PASSED + 1))
                else
                    echo -e "${RED}FAIL (exit code $actual, expected $expected)${NC}"
                    FAILED=$((FAILED + 1))
                fi
            fi
            rm -f "$output_file"  # Clean up
        else
            echo -e "${RED}FAIL (no executable)${NC}"
            FAILED=$((FAILED + 1))
        fi
    else
        echo -e "${RED}FAIL${NC}"
        FAILED=$((FAILED + 1))
    fi
}

# Run all tests in the tests directory
if [ -d "tests" ]; then
    for test_file in tests/*.c; do
        if [ -f "$test_file" ]; then
            run_test "$test_file"
        fi
    done
else
    echo -e "${YELLOW}Warning: tests/ directory not found${NC}"
    echo "Testing with return_2.c only"
    run_test "return_2.c"
fi

[ -n "$POISON_LIB" ] && rm -f "$POISON_LIB"

echo ""
echo "======================================"
echo "Test Results"
echo "======================================"
echo -e "Total:  $TOTAL"
echo -e "${GREEN}Passed: $PASSED${NC}"
echo -e "${RED}Failed: $FAILED${NC}"
echo ""

if [ $FAILED -eq 0 ]; then
    echo -e "${GREEN}All tests passed!${NC}"
    exit 0
else
    echo -e "${RED}Some tests failed${NC}"
    exit 1
fi
