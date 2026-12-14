#ifndef CODEGEN_H
#define CODEGEN_H

#include "tac.h"

// Generate assembly code from TAC and return as string
char* generate_code(TacProgram *tac);

// Write assembly code to file
void write_assembly(const char *code, const char *filename);

#endif // CODEGEN_H
