# C Compiler

A C compiler implementation following the book [**Writing a C Compiler**](https://nostarch.com/writing-c-compiler) by Nora Sandler (No Starch Press).

## About

This project is a working implementation of a C compiler written from scratch. The compiler translates C source code into x86-64 assembly, following the step-by-step approach outlined in the book.

## Features

The compiler is being built incrementally with support for:

- Lexical analysis (tokenization)
- Parsing C syntax into an Abstract Syntax Tree (AST)
- Semantic analysis and type checking (planned)
- Lowering the AST into Three Address Code (TAC), an intermediate representation
- Code generation for x86-64 assembly
- Progressive feature implementation following the book's chapters

## Building

```bash
# Build the parser
make

# Clean and rebuild
make rebuild

# See all available commands
make help
```

## Usage

Our compiler generates executables directly!

### Simple Usage

```bash
# Compile C to executable
./compiler <source> <dest>

# Example
./compiler return_2.c my_program

# Run the executable
./my_program
echo $?  # Check exit code (should be 2)
```

### Complete Example

```bash
# Create a test program
cat > test.c << 'EOF'
int main(void) {
    return 42;
}
EOF

# Compile it (specify output name)
./compiler test.c test

# Run it
./test
echo $?  # Outputs: 42
```

### Standalone Parser (for debugging)

```bash
# Build and run parser to see tokens and AST
make parser
./parser return_2.c
```

See [QUICKSTART.md](QUICKSTART.md) and [USAGE.md](USAGE.md) for more examples.

## Project Structure

```
compiler/
├── lexer.h         # Lexer declarations
├── lexer.c         # Lexer implementation (tokenization)
├── parser.h        # Parser declarations
├── parser.c        # Parser implementation (AST building)
├── tac.h           # Three Address Code (IR) declarations
├── tac.c           # AST → TAC lowering and TAC printing
├── codegen.h       # Code generator declarations
├── codegen.c       # Code generator (TAC → x86-64 assembly)
├── assembler.h     # Assembler declarations
├── assembler.c     # Assembler (assembly → executable)
├── compiler.c      # Main compiler program
├── Makefile        # Build system
├── run_tests.sh    # Test runner (used by make test-all)
├── tests/          # Test cases (see tests/README.md)
├── return_2.c      # Example input, used by make test
├── README.md       # This file
├── QUICKSTART.md   # 5-minute tutorial
├── USAGE.md        # Usage guide
├── TESTING.md      # Testing guide
└── ARCHITECTURE.md # Design and internals
```

## Current Status

### ✅ Completed (Chapters 1 to 4)
- **Lexical Analysis** - Tokenizes C source code into tokens
- **Syntax Analysis** - Parses tokens into Abstract Syntax Tree (AST)
- **TAC Generation** - Lowers the AST into Three Address Code
- **Code Generation** - Generates x86-64 assembly from TAC
- **Assembling and Linking** - Runs `as` and `ld` to produce an executable
- **Test Suite** - Automated testing framework (each test must compile, and its exit code is checked against `tests/expected_exit_codes.txt`)

### Supported C Features
- `int main(void) { ... }` function definition
- `return <expression>;` statements
- Integer literals
- Unary operators `~` (bitwise complement), `-` (negation) and `!` (logical not), which can be nested, e.g. `~-2` or `!!7`
- Binary operators `+ - * / %`, with the usual precedence and left associativity
- Comparisons `< <= > >= == !=` (each gives 0 or 1)
- Logical `&&` and `||`, which skip their right operand when the left one already decides the result (so `0 && (1 / 0)` is safe)
- Parenthesized expressions, e.g. `(1 + 2) * 3`

### 📋 Next Steps (Following the Book)
- Chapter 5: Local variables
- Control flow: `if` statements and loops
- And more...

## Requirements

- GCC or Clang (for building the compiler itself)
- GNU Make
- GNU binutils (`as`, `ld`) and glibc's startup files (`crt1.o`, `crti.o`, `crtn.o`) in `/usr/lib/x86_64-linux-gnu/`
- Linux on x86-64 (or WSL). macOS is not supported: the assembler stage relies on GNU `ld` and the Linux file layout.

## Testing

```bash
# Compile and run return_2.c
make test

# Run all tests
make test-all

# Run all tests with verbose output (shows tokens and AST)
make test-verbose
```

The test suite will automatically find and run all `.c` files in the `tests/` directory.

## Documentation

- **[QUICKSTART.md](QUICKSTART.md)** - Get started in 5 minutes
- **[USAGE.md](USAGE.md)** - Detailed usage guide and common mistakes
- **[TESTING.md](TESTING.md)** - Testing guide and debugging tips
- **[ARCHITECTURE.md](ARCHITECTURE.md)** - Technical design and internals
- **[tests/README.md](tests/README.md)** - The test cases and their expected exit codes

## References

- **Book**: [Writing a C Compiler](https://nostarch.com/writing-c-compiler) by Nora Sandler
- **Author's GitHub**: [nlsandler/writing-a-c-compiler-tests](https://github.com/nlsandler/writing-a-c-compiler-tests)

## License

This project is for educational purposes, following the examples and exercises from "Writing a C Compiler" by No Starch Press.
