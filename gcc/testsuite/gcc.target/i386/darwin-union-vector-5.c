/* Clang passes these in memory, and also a union of the register class if
   it is an unnamed argument or if there is no register of its size.  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -mavx -fomit-frame-pointer -fdump-tree-gimple" } */

typedef __attribute__ ((vector_size (32))) double v4d;
typedef __attribute__ ((vector_size (64))) double v8d;

union c { v4d v; char c; };
union d2 { v4d v; double d[2]; };
union s4 { v4d v; struct { double a, b, c, d; } s; };
union nested { v4d v; struct { double a[4]; } s; };
struct d4 { double d[4]; };
union too_wide { v8d v; double d[8]; };
union reg { v4d v; double d[4]; };

#define TEST(NAME, TYPE)		\
  extern TYPE g_##NAME;			\
  TYPE return_##NAME (void) { return g_##NAME; }

TEST (c, union c)
TEST (d2, union d2)
TEST (s4, union s4)
TEST (nested, union nested)
TEST (d4, struct d4)
TEST (too_wide, union too_wide)

void
variadic (union reg *p, int n, ...)
{
  __builtin_va_list ap;
  __builtin_va_start (ap, n);
  *p = __builtin_va_arg (ap, union reg);
  __builtin_va_end (ap);
}

/* { dg-final { scan-assembler-times {movq\t%rdi, %rax} 6 } } */
/* { dg-final { scan-tree-dump-not {fp_offset} "gimple" } } */
