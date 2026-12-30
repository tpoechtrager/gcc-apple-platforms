/* Clang 4 passes and returns a union in memory if a member is smaller than
   the union, as it does for a structure.  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -mavx512f -fomit-frame-pointer -fclang-abi-compat=4" } */

typedef __attribute__ ((vector_size (32))) double v4d;
typedef __attribute__ ((vector_size (64))) double v8d;

union x { v4d v; double x; };
union d3 { v4d v; double d[3]; };
union x8 { v8d v; double x; };
union half { v8d v; v4d h; };

#define TEST(NAME, TYPE)		\
  extern TYPE g_##NAME;			\
  TYPE return_##NAME (void) { return g_##NAME; }

TEST (x, union x)
TEST (d3, union d3)
TEST (x8, union x8)
TEST (half, union half)

/* Each is returned through the pointer in rdi.  */
/* { dg-final { scan-assembler-times {movq\t%rdi, %rax} 4 } } */
