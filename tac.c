#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "tac.h"

// AST -> TAC lowering. The lower_* functions walk the AST and append
// instructions to the current TacFunction through the emit_* helpers.

// ===== TAC BUILDING HELPERS =====

// Wrap an integer as a constant TAC value
static TacVal make_constant(int value) {
    TacVal val;
    val.kind = TAC_VAL_CONSTANT;
    val.value = value;
    return val;
}

// Allocate a fresh temporary (tmp.0, tmp.1, ...) for the function
static TacVal make_temp(TacFunction *func) {
    TacVal val;
    val.kind = TAC_VAL_TEMP;
    val.value = func->temp_count++;
    return val;
}

// Append an instruction to the function, growing the array when it is full
static void emit(TacFunction *func, TacInstr instr) {
    if (func->count >= func->capacity) {
        func->capacity *= 2;
        func->instrs = realloc(func->instrs, sizeof(TacInstr) * func->capacity);
    }
    func->instrs[func->count++] = instr;
}

// Append "return value"
static void emit_return(TacFunction *func, TacVal value) {
    TacInstr instr;
    instr.type = TAC_RETURN;
    instr.ret.value = value;
    emit(func, instr);
}

// Append "dst = op src"
static void emit_unary(TacFunction *func, TacUnaryOp op, TacVal src, TacVal dst) {
    TacInstr instr;
    instr.type = TAC_UNARY;
    instr.unary.op = op;
    instr.unary.src = src;
    instr.unary.dst = dst;
    emit(func, instr);
}

// ===== AST -> TAC =====

// Translate an AST unary operator into its TAC equivalent
static TacUnaryOp convert_unary_op(UnaryOperator op) {
    switch (op) {
        case UNARY_COMPLEMENT:
            return TAC_COMPLEMENT;
        case UNARY_NEGATE:
            return TAC_NEGATE;
    }

    fprintf(stderr, "Error: unknown unary operator\n");
    exit(1);
}

// Lower an expression to TAC. Returns the value holding the expression's result;
// the instructions needed to compute it are appended to the function.
static TacVal lower_expression(ASTNode *node, TacFunction *func) {
    if (node->type == NODE_EXPRESSION_INT) {
        // A constant is already a value, so no instruction is needed
        return make_constant(node->int_expr.value);
    }

    if (node->type == NODE_EXPRESSION_UNARY) {
        // Evaluate the operand first, then store the result in a new temporary
        TacVal src = lower_expression(node->unary_expr.operand, func);
        TacVal dst = make_temp(func);
        emit_unary(func, convert_unary_op(node->unary_expr.op), src, dst);
        return dst;
    }

    fprintf(stderr, "Error: unsupported expression in TAC generation\n");
    exit(1);
}

// Lower a statement. A return evaluates its expression, then returns the result.
static void lower_statement(ASTNode *node, TacFunction *func) {
    if (node->type == NODE_STATEMENT_RETURN) {
        TacVal value = lower_expression(node->return_stmt.expression, func);
        emit_return(func, value);
        return;
    }

    fprintf(stderr, "Error: unsupported statement in TAC generation\n");
    exit(1);
}

// Create a TacFunction for a function definition and lower its body into it
static TacFunction* lower_function(ASTNode *node) {
    if (node->type != NODE_FUNCTION) {
        fprintf(stderr, "Error: expected a function in TAC generation\n");
        exit(1);
    }

    TacFunction *func = malloc(sizeof(TacFunction));
    func->name = strdup(node->function.name);
    func->capacity = 8;
    func->count = 0;
    func->temp_count = 0;
    func->instrs = malloc(sizeof(TacInstr) * func->capacity);

    lower_statement(node->function.body, func);

    return func;
}

// Main TAC generation function
TacProgram* generate_tac(ASTNode *ast) {
    if (!ast || ast->type != NODE_PROGRAM) {
        fprintf(stderr, "Error: Invalid AST for TAC generation\n");
        exit(1);
    }

    TacProgram *program = malloc(sizeof(TacProgram));
    program->function = lower_function(ast->program.function);

    return program;
}

// ===== TAC PRINTING (for debugging) =====

// Print a value as it appears in TAC: "5" for a constant, "tmp.0" for a temporary
static void print_tac_val(TacVal val) {
    if (val.kind == TAC_VAL_CONSTANT) {
        printf("%d", val.value);
    } else {
        printf("tmp.%d", val.value);
    }
}

// The C symbol for a unary operator, used when printing TAC
static const char* unary_op_symbol(TacUnaryOp op) {
    switch (op) {
        case TAC_COMPLEMENT:
            return "~";
        case TAC_NEGATE:
            return "-";
    }

    return "?";
}

// Print the function label, then one indented line per instruction
void print_tac(TacProgram *program) {
    TacFunction *func = program->function;
    printf("%s:\n", func->name);

    for (int i = 0; i < func->count; i++) {
        TacInstr *instr = &func->instrs[i];
        printf("    ");

        switch (instr->type) {
            case TAC_RETURN:
                printf("return ");
                print_tac_val(instr->ret.value);
                break;

            case TAC_UNARY:
                print_tac_val(instr->unary.dst);
                printf(" = %s", unary_op_symbol(instr->unary.op));
                print_tac_val(instr->unary.src);
                break;
        }

        printf("\n");
    }
}

// ===== TAC MEMORY MANAGEMENT =====

void free_tac(TacProgram *program) {
    if (!program) return;

    TacFunction *func = program->function;
    if (func) {
        free(func->name);
        free(func->instrs);
        free(func);
    }

    free(program);
}
