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

// Generate code for "dst = op src"
static void generate_unary(TacInstr *instr, StringBuilder *sb) {
    TacVal src = instr->unary.src;
    TacVal dst = instr->unary.dst;
    char src_text[32];
    char dst_text[32];
    format_operand(src, src_text, sizeof(src_text));
    format_operand(dst, dst_text, sizeof(dst_text));
    
    // Copy the source into the destination, then apply the operator to it in place
    if (src.kind == TAC_VAL_TEMP && dst.kind == TAC_VAL_TEMP) {
        // movl can't take two memory operands, so go through a scratch register
        sb_append_fmt(sb, "    movl    %s, %%r10d\n", src_text);
        sb_append_fmt(sb, "    movl    %%r10d, %s\n", dst_text);
    } else {
        sb_append_fmt(sb, "    movl    %s, %s\n", src_text, dst_text);
    }
    
    switch (instr->unary.op) {
        case TAC_COMPLEMENT:
            sb_append_fmt(sb, "    notl    %s\n", dst_text);
            break;
        case TAC_NEGATE:
            sb_append_fmt(sb, "    negl    %s\n", dst_text);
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
        case TAC_JUMP:
        case TAC_JUMP_IF_ZERO:
        case TAC_JUMP_IF_NOT_ZERO:
        case TAC_LABEL:
            // TAC generation emits these for && and ||, but they are not
            // translated to assembly yet. Stop here rather than silently drop
            // them, which would compile to a wrong program.
            fprintf(stderr, "Error: unsupported TAC instruction in code generation\n");
            exit(1);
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
