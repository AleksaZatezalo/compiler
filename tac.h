#ifndef TAC_H
#define TAC_H

// Three Address Code (TAC): a flat list of simple instructions that sits between
// the AST and the assembly. Every instruction has at most three operands (two
// sources and one destination), so nested expressions are broken into single
// steps that store their results in temporaries (tmp.0, tmp.1, ...). Control
// flow is expressed with labels and jumps; for now they are only emitted to
// short-circuit the logical operators && and ||.

// Forward declaration (the AST is only needed by generate_tac)
struct ASTNode;

// A TAC value is either a constant or a temporary variable
typedef enum {
    TAC_VAL_CONSTANT,
    TAC_VAL_TEMP
} TacValKind;

typedef struct {
    TacValKind kind;
    int value;              // the constant itself, or the temporary's number
} TacVal;

// Unary operators
typedef enum {
    TAC_COMPLEMENT,         // ~
    TAC_NEGATE,             // -
    TAC_NOT                 // ! (gives 0 or 1)
} TacUnaryOp;

// Binary operators. The comparisons give 0 or 1. && and || are not here: they are
// lowered with jumps instead, because they must not evaluate their right operand
// when the left one already decides the result.
typedef enum {
    TAC_ADD,                // +
    TAC_SUBTRACT,           // -
    TAC_MULTIPLY,           // *
    TAC_DIVIDE,             // /
    TAC_REMAINDER,          // %
    TAC_EQUAL,              // ==
    TAC_NOT_EQUAL,          // !=
    TAC_LESS_THAN,          // <
    TAC_LESS_OR_EQUAL,      // <=
    TAC_GREATER_THAN,       // >
    TAC_GREATER_OR_EQUAL    // >=
} TacBinaryOp;

// A jump target, printed as "<prefix>.<id>" (e.g. and_false.0). The id is unique
// across the whole program, so it alone identifies the label; the prefix only
// makes the output readable and must be a string literal (it is not copied).
typedef struct {
    const char *prefix;
    int id;
} TacLabel;

// Instruction types
typedef enum {
    TAC_RETURN,             // return value
    TAC_UNARY,              // dst = op src
    TAC_COPY,               // dst = src
    TAC_JUMP,               // jump target
    TAC_JUMP_IF_ZERO,       // jump_if_zero condition, target
    TAC_JUMP_IF_NOT_ZERO,   // jump_if_not_zero condition, target
    TAC_LABEL,              // name:
    TAC_BINARY              // dst = src1 op src2
} TacInstrType;

// TAC instruction structure
typedef struct {
    TacInstrType type;
    union {
        // Return instruction
        struct {
            TacVal value;
        } ret;

        // Unary instruction
        struct {
            TacUnaryOp op;
            TacVal src;
            TacVal dst;
        } unary;

        // Binary instruction
        struct {
            TacBinaryOp op;
            TacVal src1;
            TacVal src2;
            TacVal dst;
        } binary;

        // Copy instruction
        struct {
            TacVal src;
            TacVal dst;
        } copy;

        // Unconditional jump
        struct {
            TacLabel target;
        } jump;

        // Conditional jump, used by both TAC_JUMP_IF_ZERO and
        // TAC_JUMP_IF_NOT_ZERO. It jumps to target if the condition is zero
        // (or nonzero, respectively); otherwise execution falls through.
        struct {
            TacVal condition;
            TacLabel target;
        } jump_if;

        // Label instruction: marks the position that jumps to `name` land on
        struct {
            TacLabel name;
        } label;
    };
} TacInstr;

// A function is a flat list of instructions in execution order
typedef struct {
    char *name;
    TacInstr *instrs;       // heap-allocated, grows as instructions are emitted
    int count;              // number of instructions in use
    int capacity;           // allocated size of instrs
    int temp_count;         // number of temporaries used (sets the stack frame size)
} TacFunction;

// The whole program. For now it always holds exactly one function (main).
typedef struct {
    TacFunction *function;
} TacProgram;

// Lower a NODE_PROGRAM AST into TAC. The AST is only read, not freed.
// Release the result with free_tac(). Exits on an unsupported construct.
TacProgram* generate_tac(struct ASTNode *ast);

// Print the TAC in a readable form, e.g. "tmp.1 = ~tmp.0" or
// "jump_if_zero tmp.0, and_false.0" (for debugging).
void print_tac(TacProgram *program);

// Free the program, its function and the instruction array. Accepts NULL.
void free_tac(TacProgram *program);

#endif // TAC_H
