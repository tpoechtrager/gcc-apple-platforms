/* Test the addresses of PIC for armv6, which has no movw and movt: the
   distance from the code is in the constant pool.  */
/* { dg-do compile } */
/* { dg-options "-O2 -arch armv6 -fstack-protector-all" } */

extern int ext, extfn (void);
static int local = 2;
int defined = 1;

int *a1 (void) { return &ext; }
int *a2 (void) { return &defined; }
int *a3 (void) { return &local; }
void *a4 (void) { return extfn; }
const char *a5 (void) { return "text"; }
void set (int x) { local = x; }

/* { dg-final { scan-assembler "ldr\tr\[0-9\]+, L\[0-9\]+\[^\n\]*\n(\[^\n\]*\n)?LPIC\[0-9\]+:\n\t(add\tr\[0-9\]+, pc, r\[0-9\]+|ldr\tr\[0-9\]+, \\\[pc, r\[0-9\]+\\\])" } } */
/* { dg-final { scan-assembler "\\.word\t_defined-\\(LPIC\[0-9\]+\\+8\\)" } } */
/* { dg-final { scan-assembler "\\.word\t_local-\\(LPIC\[0-9\]+\\+8\\)" } } */
/* { dg-final { scan-assembler "\\.word\tL.str.0-\\(LPIC\[0-9\]+\\+8\\)" } } */
/* { dg-final { scan-assembler "\\.word\tL_ext\\\$non_lazy_ptr-\\(LPIC\[0-9\]+\\+8\\)" } } */
/* { dg-final { scan-assembler "\\.word\tL_extfn\\\$non_lazy_ptr-\\(LPIC\[0-9\]+\\+8\\)" } } */
/* { dg-final { scan-assembler "\\.word\tL___stack_chk_guard\\\$non_lazy_ptr-" } } */
/* { dg-final { scan-assembler-not "movw|movt|GLOBAL_OFFSET_TABLE|GOT|\\.word\t_\[a-z\]*\n" } } */
