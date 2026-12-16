#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "codegen.h"

// TAC -> x86-64 assembly. Each TAC instruction is translated on its own into a
// short, fixed instruction sequence; there is no register allocation or
// optimization yet.

// ===== STRING BUILDER =====

// Helper to append to a dynamically growing string
typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} StringBuilder;

// Create an empty builder with a small initial buffer
static StringBuilder* sb_create() {
    StringBuilder *sb = malloc(sizeof(StringBuilder));
    sb->capacity = 1024;
    sb->length = 0;
    sb->data = malloc(sb->capacity);
    sb->data[0] = '\0';
    return sb;
}

// Append a string, doubling the buffer until it fits
static void sb_append(StringBuilder *sb, const char *str) {
    size_t str_len = strlen(str);
    while (sb->length + str_len + 1 > sb->capacity) {
        sb->capacity *= 2;
        sb->data = realloc(sb->data, sb->capacity);
    }
    strcpy(sb->data + sb->length, str);
    sb->length += str_len;
}

// Append printf-style formatted text. Each call is limited to 511 characters
// (longer output is truncated), which is plenty for one line of assembly.
static void sb_append_fmt(StringBuilder *sb, const char *fmt, ...) {
    char buffer[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);
    sb_append(sb, buffer);
}

// Free the builder and hand ownership of its string to the caller
static char* sb_finalize(StringBuilder *sb) {
    char *result = sb->data;
    free(sb);
    return result;
}

// ===== TAC -> ASSEMBLY =====

// Each temporary lives in its own 4-byte stack slot below the saved %rbp:
// tmp.0 -> -4(%rbp), tmp.1 -> -8(%rbp), and so on.
#define TEMP_SLOT_SIZE 4

// Write a TAC value as an assembly operand ($5 for a constant, -4(%rbp) for tmp.0)
static void format_operand(TacVal val, char *buffer, size_t size) {
    if (val.kind == TAC_VAL_CONSTANT) {
        snprintf(buffer, size, "$%d", val.value);
    } else {
        snprintf(buffer, size, "%d(%%rbp)", -TEMP_SLOT_SIZE * (val.value + 1));
    }
}

// Write a TAC label as an assembly label: and_false.0 becomes .Land_false.0
// (the .L prefix keeps it out of the symbol table)
static void format_label(TacLabel label, char *buffer, size_t size) {
    snprintf(buffer, size, ".L%s.%d", label.prefix, label.id);
}

// Generate code for "dst = src"
static void generate_move(TacVal src, TacVal dst, StringBuilder *sb) {
    char src_text[32];
    char dst_text[32];
    format_operand(src, src_text, sizeof(src_text));
    format_operand(dst, dst_text, sizeof(dst_text));

    if (src.kind == TAC_VAL_TEMP && dst.kind == TAC_VAL_TEMP) {
        // movl can't take two memory operands, so go through a scratch register
        sb_append_fmt(sb, "    movl    %s, %%r10d\n", src_text);
        sb_append_fmt(sb, "    movl    %%r10d, %s\n", dst_text);
    } else {
        sb_append_fmt(sb, "    movl    %s, %s\n", src_text, dst_text);
    }
}

// Compare a value with 0, setting the flags for je / jne / sete. cmpl can't
// compare an immediate with an immediate, so a constant is loaded into %r10d first.
static void generate_compare_with_zero(TacVal value, StringBuilder *sb) {
    char text[32];
    format_operand(value, text, sizeof(text));

    if (value.kind == TAC_VAL_CONSTANT) {
        sb_append_fmt(sb, "    movl    %s, %%r10d\n", text);
        sb_append(sb, "    cmpl    $0, %r10d\n");
    } else {
        sb_append_fmt(sb, "    cmpl    $0, %s\n", text);
    }
}

// Generate code for "dst = !src": dst becomes 1 if src is 0, and 0 otherwise. As
// with the comparisons, dst is cleared after the compare (movl does not change
// the flags), so that sete, which writes only one byte, leaves the whole slot 0 or 1.
static void generate_not(TacInstr *instr, StringBuilder *sb) {
    char dst_text[32];
    format_operand(instr->unary.dst, dst_text, sizeof(dst_text));

    generate_compare_with_zero(instr->unary.src, sb);
    sb_append_fmt(sb, "    movl    $0, %s\n", dst_text);
    sb_append_fmt(sb, "    sete    %s\n", dst_text);
}

// Generate code for "dst = op src"
static void generate_unary(TacInstr *instr, StringBuilder *sb) {
    TacVal src = instr->unary.src;
    TacVal dst = instr->unary.dst;
    char dst_text[32];
    format_operand(dst, dst_text, sizeof(dst_text));

    switch (instr->unary.op) {
        case TAC_COMPLEMENT:
            // Copy the source into the destination, then flip its bits in place
            generate_move(src, dst, sb);
            sb_append_fmt(sb, "    notl    %s\n", dst_text);
            break;
        case TAC_NEGATE:
            // Copy the source into the destination, then negate it in place
            generate_move(src, dst, sb);
            sb_append_fmt(sb, "    negl    %s\n", dst_text);
            break;
        case TAC_NOT:
            generate_not(instr, sb);
            break;
    }
}

// Generate code for "dst = src1 op src2" where op is addl, subl or imull. The
// work is done in %r10d: these instructions can't take two memory operands, and
// imull can't write to memory at all.
static void generate_arithmetic(TacInstr *instr, const char *mnemonic, StringBuilder *sb) {
    char src1_text[32];
    char src2_text[32];
    char dst_text[32];
    format_operand(instr->binary.src1, src1_text, sizeof(src1_text));
    format_operand(instr->binary.src2, src2_text, sizeof(src2_text));
    format_operand(instr->binary.dst, dst_text, sizeof(dst_text));

    sb_append_fmt(sb, "    movl    %s, %%r10d\n", src1_text);
    sb_append_fmt(sb, "    %-8s%s, %%r10d\n", mnemonic, src2_text);
    sb_append_fmt(sb, "    movl    %%r10d, %s\n", dst_text);
}

// Generate code for "dst = src1 / src2" or "dst = src1 % src2". idivl divides the
// 64-bit value %edx:%eax by its operand and leaves the quotient in %eax and the
// remainder in %edx; cdq fills %edx with the sign of %eax first. idivl can't take
// an immediate, so the divisor goes through %r10d.
static void generate_division(TacInstr *instr, const char *result_register, StringBuilder *sb) {
    char src1_text[32];
    char src2_text[32];
    char dst_text[32];
    format_operand(instr->binary.src1, src1_text, sizeof(src1_text));
    format_operand(instr->binary.src2, src2_text, sizeof(src2_text));
    format_operand(instr->binary.dst, dst_text, sizeof(dst_text));

    sb_append_fmt(sb, "    movl    %s, %%eax\n", src1_text);
    sb_append(sb, "    cdq\n");
    sb_append_fmt(sb, "    movl    %s, %%r10d\n", src2_text);
    sb_append(sb, "    idivl   %r10d\n");
    sb_append_fmt(sb, "    movl    %s, %s\n", result_register, dst_text);
}

// Generate code for "dst = src1 <comparison> src2": compare, then set dst to 0 or
// 1 with the given setcc instruction. cmpl can't take two memory operands, so
// src1 goes through %r10d. dst is cleared after the comparison (movl does not
// change the flags), and setcc then writes only its low byte.
static void generate_comparison(TacInstr *instr, const char *set, StringBuilder *sb) {
    char src1_text[32];
    char src2_text[32];
    char dst_text[32];
    format_operand(instr->binary.src1, src1_text, sizeof(src1_text));
    format_operand(instr->binary.src2, src2_text, sizeof(src2_text));
    format_operand(instr->binary.dst, dst_text, sizeof(dst_text));

    sb_append_fmt(sb, "    movl    %s, %%r10d\n", src1_text);
    sb_append_fmt(sb, "    cmpl    %s, %%r10d\n", src2_text);
    sb_append_fmt(sb, "    movl    $0, %s\n", dst_text);
    sb_append_fmt(sb, "    %-8s%s\n", set, dst_text);
}

// Generate code for "dst = src1 op src2"
static void generate_binary(TacInstr *instr, StringBuilder *sb) {
    switch (instr->binary.op) {
        case TAC_ADD:
            generate_arithmetic(instr, "addl", sb);
            break;
        case TAC_SUBTRACT:
            generate_arithmetic(instr, "subl", sb);
            break;
        case TAC_MULTIPLY:
            generate_arithmetic(instr, "imull", sb);
            break;
        case TAC_DIVIDE:
            generate_division(instr, "%eax", sb);
            break;
        case TAC_REMAINDER:
            generate_division(instr, "%edx", sb);
            break;
        case TAC_EQUAL:
            generate_comparison(instr, "sete", sb);
            break;
        case TAC_NOT_EQUAL:
            generate_comparison(instr, "setne", sb);
            break;
        case TAC_LESS_THAN:
            generate_comparison(instr, "setl", sb);
            break;
        case TAC_LESS_OR_EQUAL:
            generate_comparison(instr, "setle", sb);
            break;
        case TAC_GREATER_THAN:
            generate_comparison(instr, "setg", sb);
            break;
        case TAC_GREATER_OR_EQUAL:
            generate_comparison(instr, "setge", sb);
            break;
    }
}

// Generate code for "return value"
static void generate_return(TacInstr *instr, StringBuilder *sb) {
    char value_text[32];
    format_operand(instr->ret.value, value_text, sizeof(value_text));
    
    // The return value goes in %eax, then the stack frame is torn down
    sb_append_fmt(sb, "    movl    %s, %%eax\n", value_text);
    sb_append(sb, "    movq    %rbp, %rsp\n");
    sb_append(sb, "    popq    %rbp\n");
    sb_append(sb, "    ret\n");
}

// Generate code for "jump target"
static void generate_jump(TacInstr *instr, StringBuilder *sb) {
    char target[64];
    format_label(instr->jump.target, target, sizeof(target));
    sb_append_fmt(sb, "    jmp     %s\n", target);
}

// Generate code for "jump_if_zero" and "jump_if_not_zero": compare the condition
// with 0, then take the given conditional jump (je or jne)
static void generate_conditional_jump(TacInstr *instr, const char *jump, StringBuilder *sb) {
    char target[64];
    format_label(instr->jump_if.target, target, sizeof(target));

    generate_compare_with_zero(instr->jump_if.condition, sb);
    sb_append_fmt(sb, "    %-8s%s\n", jump, target);
}

// Generate code for the label "name:" (flush left, like the function label)
static void generate_label(TacInstr *instr, StringBuilder *sb) {
    char name[64];
    format_label(instr->label.name, name, sizeof(name));
    sb_append_fmt(sb, "%s:\n", name);
}

// Generate code for a single TAC instruction
static void generate_instruction(TacInstr *instr, StringBuilder *sb) {
    switch (instr->type) {
        case TAC_RETURN:
            generate_return(instr, sb);
            break;
        case TAC_UNARY:
            generate_unary(instr, sb);
            break;
        case TAC_COPY:
            generate_move(instr->copy.src, instr->copy.dst, sb);
            break;
        case TAC_JUMP:
            generate_jump(instr, sb);
            break;
        case TAC_JUMP_IF_ZERO:
            generate_conditional_jump(instr, "je", sb);
            break;
        case TAC_JUMP_IF_NOT_ZERO:
            generate_conditional_jump(instr, "jne", sb);
            break;
        case TAC_LABEL:
            generate_label(instr, sb);
            break;
        case TAC_BINARY:
            generate_binary(instr, sb);
            break;
    }
}

// Generate code for a function. The epilogue is emitted by the return
// instruction, so every function body must end in a TAC_RETURN.
static void generate_function(TacFunction *func, StringBuilder *sb) {
    // Function label and prologue
    sb_append_fmt(sb, "    .globl %s\n", func->name);
    sb_append_fmt(sb, "%s:\n", func->name);
    sb_append(sb, "    pushq   %rbp\n");
    sb_append(sb, "    movq    %rsp, %rbp\n");
    
    // Reserve stack space for the temporaries, rounded up to a multiple of 16
    // (the System V ABI requires %rsp to be 16-byte aligned at calls)
    int frame_size = (func->temp_count * TEMP_SLOT_SIZE + 15) / 16 * 16;
    if (frame_size > 0) {
        sb_append_fmt(sb, "    subq    $%d, %%rsp\n", frame_size);
    }
    
    // Generate body
    for (int i = 0; i < func->count; i++) {
        generate_instruction(&func->instrs[i], sb);
    }
}

// Main code generation function
char* generate_code(TacProgram *tac) {
    if (!tac || !tac->function) {
        fprintf(stderr, "Error: Invalid TAC for code generation\n");
        exit(1);
    }
    
    StringBuilder *sb = sb_create();
    
    // Add assembly directives
    sb_append(sb, "    .section .text\n");
    
    // Generate function
    generate_function(tac->function, sb);
    
    return sb_finalize(sb);
}

// Write assembly code to file
void write_assembly(const char *code, const char *filename) {
    FILE *file = fopen(filename, "w");
    if (!file) {
        fprintf(stderr, "Error: cannot open output file %s\n", filename);
        exit(1);
    }
    
    fprintf(file, "%s", code);
    fclose(file);
}
