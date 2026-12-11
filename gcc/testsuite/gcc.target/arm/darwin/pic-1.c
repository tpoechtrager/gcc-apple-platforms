/* Test the addresses of PIC, the default: pc-relative if the symbol is defined
   here, otherwise through a non-lazy pointer.  There is no PIC register.  */
/* { dg-do compile } */
/* { dg-options "-O2 -marm -arch armv7" } */

extern int ext, extfn (void);
extern int hidden __attribute__ ((visibility ("hidden")));
int defined = 1;
static int local = 2;
int common __attribute__ ((common));
int weak __attribute__ ((weak)) = 3;
int weakfn (void) __attribute__ ((weak));
int weakfn (void) { return 1; }
static int __attribute__ ((noinline)) localfn (int x) { return x + local; }

int *a1 (void) { return &ext; }
int *a2 (void) { return &hidden; }
int *a3 (void) { return &defined; }
int *a4 (void) { return &local; }
int *a5 (void) { return &common; }
int *a6 (void) { return &weak; }
void *a7 (void) { return extfn; }
void *a8 (void) { return weakfn; }
void *a9 (void) { return localfn; }
const char *a10 (void) { return "text"; }
void set (int x) { local = x; }
int call (void) { return extfn () + weakfn () + localfn (2); }

/* { dg-final { scan-assembler "movw\tr\[0-9\]+, #:lower16:\\(_defined-\\(LPIC\[0-9\]+\\+8\\)\\)\n\tmovt\tr\[0-9\]+, #:upper16:\\(_defined-\\(LPIC\[0-9\]+\\+8\\)\\)\nLPIC\[0-9\]+:\n\tadd\tr\[0-9\]+, pc, r\[0-9\]+" } } */
/* { dg-final { scan-assembler "lower16:\\(_local-" } } */
/* { dg-final { scan-assembler "lower16:\\(_localfn-" } } */
/* { dg-final { scan-assembler "lower16:\\(L.str.0-" } } */
/* { dg-final { scan-assembler "lower16:\\(L_ext\\\$non_lazy_ptr-" } } */
/* { dg-final { scan-assembler "lower16:\\(L_hidden\\\$non_lazy_ptr-" } } */
/* { dg-final { scan-assembler "lower16:\\(L_common\\\$non_lazy_ptr-" } } */
/* { dg-final { scan-assembler "lower16:\\(L_weak\\\$non_lazy_ptr-" } } */
/* { dg-final { scan-assembler "lower16:\\(L_extfn\\\$non_lazy_ptr-" } } */
/* { dg-final { scan-assembler "lower16:\\(L_weakfn\\\$non_lazy_ptr-" } } */
/* { dg-final { scan-assembler "bl\t_extfn" } } */
/* { dg-final { scan-assembler "bl\t_weakfn" } } */
/* { dg-final { scan-assembler-not "GLOBAL_OFFSET_TABLE|GOT|lower16:_|\\.word\t_" } } */
