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

// Label numbers count up across the whole program (not per function), so every
// label stays unique in the assembly file. generate_tac() resets the counter.
static int next_label_id;

// Create a new, unique label. `prefix` says what it is for (e.g. "and_false").
static TacLabel make_label(const char *prefix) {
    TacLabel label;
    label.prefix = prefix;
    label.id = next_label_id++;
    return label;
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

// Append "dst = src1 op src2"
static void emit_binary(TacFunction *func, TacBinaryOp op, TacVal src1, TacVal src2, TacVal dst) {
    TacInstr instr;
    instr.type = TAC_BINARY;
    instr.binary.op = op;
    instr.binary.src1 = src1;
    instr.binary.src2 = src2;
    instr.binary.dst = dst;
    emit(func, instr);
}

// Append "dst = src"
static void emit_copy(TacFunction *func, TacVal src, TacVal dst) {
    TacInstr instr;
    instr.type = TAC_COPY;
    instr.copy.src = src;
    instr.copy.dst = dst;
    emit(func, instr);
}

// Append "jump target"
static void emit_jump(TacFunction *func, TacLabel target) {
    TacInstr instr;
    instr.type = TAC_JUMP;
    instr.jump.target = target;
    emit(func, instr);
}

// Append "jump_if_zero condition, target"
static void emit_jump_if_zero(TacFunction *func, TacVal condition, TacLabel target) {
    TacInstr instr;
    instr.type = TAC_JUMP_IF_ZERO;
    instr.jump_if.condition = condition;
    instr.jump_if.target = target;
    emit(func, instr);
}

// Append "jump_if_not_zero condition, target"
static void emit_jump_if_not_zero(TacFunction *func, TacVal condition, TacLabel target) {
    TacInstr instr;
    instr.type = TAC_JUMP_IF_NOT_ZERO;
    instr.jump_if.condition = condition;
    instr.jump_if.target = target;
    emit(func, instr);
}

// Append the label "name:"
static void emit_label(TacFunction *func, TacLabel name) {
    TacInstr instr;
    instr.type = TAC_LABEL;
    instr.label.name = name;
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
        case UNARY_NOT:
            return TAC_NOT;
    }

    fprintf(stderr, "Error: unknown unary operator\n");
    exit(1);
}

// Translate an AST binary operator into its TAC equivalent. && and || never get
// here: lower_expression() lowers them with jumps.
static TacBinaryOp convert_binary_op(BinaryOperator op) {
    switch (op) {
        case BINARY_ADD:
            return TAC_ADD;
        case BINARY_SUBTRACT:
            return TAC_SUBTRACT;
        case BINARY_MULTIPLY:
            return TAC_MULTIPLY;
        case BINARY_DIVIDE:
            return TAC_DIVIDE;
        case BINARY_REMAINDER:
            return TAC_REMAINDER;
        case BINARY_LESS_THAN:
            return TAC_LESS_THAN;
        case BINARY_LESS_OR_EQUAL:
            return TAC_LESS_OR_EQUAL;
        case BINARY_GREATER_THAN:
            return TAC_GREATER_THAN;
        case BINARY_GREATER_OR_EQUAL:
            return TAC_GREATER_OR_EQUAL;
        case BINARY_EQUAL:
            return TAC_EQUAL;
        case BINARY_NOT_EQUAL:
            return TAC_NOT_EQUAL;
        case BINARY_LOGICAL_AND:
        case BINARY_LOGICAL_OR:
            break;
    }

    fprintf(stderr, "Error: unknown binary operator\n");
    exit(1);
}

static TacVal lower_expression(ASTNode *node, TacFunction *func);

// Lower "left && right" with short-circuit evaluation: if left is zero the result
// is 0 and right is never evaluated, because its instructions sit after a jump
// that skips them.
//
//         <left>
//         jump_if_zero left, and_false
//         <right>
//         jump_if_zero right, and_false
//         result = 1
//         jump and_end
//     and_false:
//         result = 0
//     and_end:
static TacVal lower_logical_and(ASTNode *node, TacFunction *func) {
    TacLabel false_label = make_label("and_false");
    TacLabel end_label = make_label("and_end");

    TacVal left = lower_expression(node->binary_expr.left, func);
    emit_jump_if_zero(func, left, false_label);

    TacVal right = lower_expression(node->binary_expr.right, func);
    emit_jump_if_zero(func, right, false_label);

    // Neither operand was zero
    TacVal result = make_temp(func);
    emit_copy(func, make_constant(1), result);
    emit_jump(func, end_label);
    emit_label(func, false_label);
    emit_copy(func, make_constant(0), result);
    emit_label(func, end_label);
    return result;
}

// Lower "left || right" with short-circuit evaluation: if left is nonzero the
// result is 1 and right is never evaluated. This is the mirror image of &&:
//
//         <left>
//         jump_if_not_zero left, or_true
//         <right>
//         jump_if_not_zero right, or_true
//         result = 0
//         jump or_end
//     or_true:
//         result = 1
//     or_end:
static TacVal lower_logical_or(ASTNode *node, TacFunction *func) {
    TacLabel true_label = make_label("or_true");
    TacLabel end_label = make_label("or_end");

    TacVal left = lower_expression(node->binary_expr.left, func);
    emit_jump_if_not_zero(func, left, true_label);

    TacVal right = lower_expression(node->binary_expr.right, func);
    emit_jump_if_not_zero(func, right, true_label);

    // Both operands were zero
    TacVal result = make_temp(func);
    emit_copy(func, make_constant(0), result);
    emit_jump(func, end_label);
    emit_label(func, true_label);
    emit_copy(func, make_constant(1), result);
    emit_label(func, end_label);
    return result;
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

    if (node->type == NODE_EXPRESSION_BINARY) {
        // && and || skip their right operand when the left one decides the result
        if (node->binary_expr.op == BINARY_LOGICAL_AND) {
            return lower_logical_and(node, func);
        }
        if (node->binary_expr.op == BINARY_LOGICAL_OR) {
            return lower_logical_or(node, func);
        }

        // Every other operator evaluates the left operand, then the right one,
        // then combines them in a new temporary
        TacVal src1 = lower_expression(node->binary_expr.left, func);
        TacVal src2 = lower_expression(node->binary_expr.right, func);
        TacVal dst = make_temp(func);
        emit_binary(func, convert_binary_op(node->binary_expr.op), src1, src2, dst);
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

    next_label_id = 0;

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
        case TAC_NOT:
            return "!";
    }

    return "?";
}

// The C symbol for a binary operator, used when printing TAC
static const char* binary_op_symbol(TacBinaryOp op) {
    switch (op) {
        case TAC_ADD:
            return "+";
        case TAC_SUBTRACT:
            return "-";
        case TAC_MULTIPLY:
            return "*";
        case TAC_DIVIDE:
            return "/";
        case TAC_REMAINDER:
            return "%";
        case TAC_EQUAL:
            return "==";
        case TAC_NOT_EQUAL:
            return "!=";
        case TAC_LESS_THAN:
            return "<";
        case TAC_LESS_OR_EQUAL:
            return "<=";
        case TAC_GREATER_THAN:
            return ">";
        case TAC_GREATER_OR_EQUAL:
            return ">=";
    }

    return "?";
}

// Print a label as "<prefix>.<id>", e.g. and_false.0
static void print_tac_label(TacLabel label) {
    printf("%s.%d", label.prefix, label.id);
}

// Print the function label, then one line per instruction. Instructions are
// indented; labels are flush left, like the function name.
void print_tac(TacProgram *program) {
    TacFunction *func = program->function;
    printf("%s:\n", func->name);

    for (int i = 0; i < func->count; i++) {
        TacInstr *instr = &func->instrs[i];
        if (instr->type != TAC_LABEL) {
            printf("    ");
        }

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

            case TAC_BINARY:
                print_tac_val(instr->binary.dst);
                printf(" = ");
                print_tac_val(instr->binary.src1);
                printf(" %s ", binary_op_symbol(instr->binary.op));
                print_tac_val(instr->binary.src2);
                break;

            case TAC_COPY:
                print_tac_val(instr->copy.dst);
                printf(" = ");
                print_tac_val(instr->copy.src);
                break;

            case TAC_JUMP:
                printf("jump ");
                print_tac_label(instr->jump.target);
                break;

            case TAC_JUMP_IF_ZERO:
                printf("jump_if_zero ");
                print_tac_val(instr->jump_if.condition);
                printf(", ");
                print_tac_label(instr->jump_if.target);
                break;

            case TAC_JUMP_IF_NOT_ZERO:
                printf("jump_if_not_zero ");
                print_tac_val(instr->jump_if.condition);
                printf(", ");
                print_tac_label(instr->jump_if.target);
                break;

            case TAC_LABEL:
                print_tac_label(instr->label.name);
                printf(":");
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
