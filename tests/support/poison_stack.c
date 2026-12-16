// Stack poisoning for the test suite. run_tests.sh builds this into a shared
// library and loads it into each test program (via LD_PRELOAD) when it is run
// with POISON_STACK=1.
//
// The constructor runs before main() and fills the stack region that main's frame
// will use with a non-zero pattern. Every temporary of a compiled program lives in
// that frame, so if the generated code ever reads a slot it has not written, or
// assumes a slot starts out as zero, the program returns the wrong exit code.
// Without this, a fresh stack is often all zeros and such a bug goes unnoticed.

#include <string.h>

__attribute__((constructor, noinline))
static void poison_stack(void) {
    volatile char buffer[200000];
    memset((void *)buffer, 0xA5, sizeof buffer);
    __asm__ volatile("" ::: "memory");
}
