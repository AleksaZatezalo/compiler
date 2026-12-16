#ifndef CODEGEN_H
#define CODEGEN_H

#include "tac.h"

// Code generator: turns TAC into x86-64 assembly (AT&T syntax, as accepted by
// the GNU assembler). Temporaries are stored in 4-byte stack slots relative to
// %rbp; see codegen.c for the exact layout.

// Generate assembly for the whole program and return it as a heap-allocated,
// NUL-terminated string. The caller must free() it. Exits on invalid input, and
// on the copy, jump and label instructions, which are not supported yet.
char* generate_code(TacProgram *tac);

// Write assembly code to a file. Exits if the file cannot be opened.
// (The compiler driver does not currently call this; assemble() writes its
// own temporary file.)
void write_assembly(const char *code, const char *filename);

#endif // CODEGEN_H
