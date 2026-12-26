/* With APCS, Clang returns a structure of size zero that has an array member
   in memory: the caller passes the result address in r0 and the first
   argument in r1.  As an argument the structure takes no space.  */
/* { dg-do run { target { ! armv7k-*-darwin* } } } */
/* { dg-options "-std=gnu99 -w" } */

struct Z { int z[0]; };
struct __attribute__ ((aligned (8))) A { char z[0]; };
union U { short z[0]; };
struct O { struct Z a[2]; };

#define TEST(T, N)						\
  __attribute__ ((noipa)) T					\
  ret_##N (int y)						\
  {								\
    T r;							\
    if (y != 1)							\
      __builtin_abort ();					\
    return r;							\
  }								\
  __attribute__ ((noipa)) void					\
  addr_##N (void *p, int y)					\
  {								\
    if (p == 0 || y != 2)					\
      __builtin_abort ();					\
  }								\
  __attribute__ ((noipa)) void					\
  arg_##N (T x, int y, T w, int z)				\
  {								\
    if (y != 3 || z != 4)					\
      __builtin_abort ();					\
  }								\
  static void							\
  test_##N (void)						\
  {								\
    T t;							\
    char buf[8];						\
    ((void (*) (void *, int)) ret_##N) (buf, 1);		\
    ((T (*) (int)) addr_##N) (2);				\
    arg_##N (t, 3, t, 4);					\
  }

TEST (struct Z, z)
TEST (struct A, a)
TEST (union U, u)
TEST (struct O, o)

int
main (void)
{
  test_z ();
  test_a ();
  test_u ();
  test_o ();
  return 0;
}
