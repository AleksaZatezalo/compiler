#ifndef ASSEMBLER_H
#define ASSEMBLER_H

// Assembler driver: the last stage of the compiler. It does not assemble
// anything itself; it runs the GNU binutils `as` and `ld` as child processes.

// Assemble assembly code to executable
// Takes assembly string and output filename
// Returns 0 on success, -1 on error (an error message is printed to stderr)
//
// Requirements: `as` and `ld` on PATH, and glibc's startup files in
// /usr/lib/x86_64-linux-gnu (the Debian/Ubuntu x86-64 layout).
// Uses the fixed paths /tmp/compiler_temp.s and /tmp/compiler_temp.o, so two
// compilations must not run at the same time.
int assemble(const char *assembly_code, const char *output_file);

#endif // ASSEMBLER_H
