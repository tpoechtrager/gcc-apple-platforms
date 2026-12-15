/* A dylib for the self test: an initializer, a pointer table (rebased with the slide of the image),
   a data pointer and an import from libSystem (bound). */
#include <string.h>
static int init_val;
static void init(void) __attribute__((constructor));
static void init(void) { init_val = 40; }
int lib_add(int a, int b) { return a + b; }
int lib_val(void) { return init_val; }
static int (*table[])(int, int) = { lib_add };
static const char *const names[] = { "dylib", "names" };
int lib_call(int i, int a, int b) { return table[i](a, b); }
int lib_len(int i) { return (int) strlen(names[i]); }
