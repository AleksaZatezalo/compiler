#ifndef TAC_H
#define TAC_H

// Three Address Code (TAC): a flat list of simple instructions that sits between
// the AST and the assembly. Every instruction has at most three operands (two
// sources and one destination), so nested expressions are broken into single
// steps that store their results in temporaries (tmp.0, tmp.1, ...).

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
    TAC_NEGATE              // -
} TacUnaryOp;

// Instruction types
typedef enum {
    TAC_RETURN,             // return value
    TAC_UNARY               // dst = op src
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

// Print the TAC in a readable form, e.g. "tmp.1 = ~tmp.0" (for debugging).
void print_tac(TacProgram *program);

// Free the program, its function and the instruction array. Accepts NULL.
void free_tac(TacProgram *program);

#endif // TAC_H
