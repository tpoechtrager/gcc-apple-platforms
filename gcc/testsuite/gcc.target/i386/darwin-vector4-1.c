/* Clang passes and returns a vector of 4 bytes of _Float16 or __bf16 in a
   general register on x86_64 Darwin, and returns a structure or union with a
   vector of one float-like element in %eax on i386 Darwin, as an int.  */
/* { dg-do run { target *-*-darwin* } } */
/* { dg-options "-O2 -msse2" } */

typedef float __attribute__ ((vector_size (4))) v1sf;
typedef _Float16 __attribute__ ((vector_size (2))) v1hf;
typedef __bf16 __attribute__ ((vector_size (2))) v1bf;
typedef _Float16 __attribute__ ((vector_size (4))) v2hf;
typedef __bf16 __attribute__ ((vector_size (4))) v2bf;

#ifdef __LP64__
struct s2h { v2hf v; };
union u2b { v2bf v; };
struct fs { float f; v2hf v; };
#else
struct s1f { v1sf v; };
union u1h { v1hf v; };
struct s1b { v1bf v; };
struct s2f { v1sf a, b; };
#endif

static const unsigned long long pattern = 0x4142434445464748ULL;

/* Call a function that returns T as one that returns the integer type I, and
   the other way round.  */
#define RET(N, T, I)						\
  __attribute__ ((noipa)) I plain_##N (void) { return (I) pattern; }	\
  __attribute__ ((noipa)) T make_##N (void)			\
  { T t; I i = (I) pattern; __builtin_memcpy (&t, &i, sizeof t); return t; }	\
  static void							\
  check_##N (void)						\
  {								\
    I (*volatile as_int) (void) = (I (*) (void)) make_##N;	\
    T (*volatile as_type) (void) = (T (*) (void)) plain_##N;	\
    I want = (I) pattern, got = as_int ();				\
    T t = as_type ();						\
    if (got != want || __builtin_memcmp (&t, &want, sizeof t))	\
      __builtin_abort ();					\
  }

/* The same for an argument, followed by another one.  */
#define ARG(N, T)						\
  __attribute__ ((noipa)) void take_##N (T t, int n)		\
  {								\
    unsigned int want = (unsigned int) pattern;				\
    if (n != 7 || __builtin_memcmp (&t, &want, sizeof t))	\
      __builtin_abort ();					\
  }								\
  static void							\
  pass_##N (void)						\
  {								\
    void (*volatile as_int) (unsigned int, int)			\
      = (void (*) (unsigned int, int)) take_##N;		\
    as_int ((unsigned int) pattern, 7);					\
  }

#ifdef __LP64__
RET (v2hf, v2hf, unsigned int)
RET (s2h, struct s2h, unsigned int)
RET (u2b, union u2b, unsigned int)
RET (fs, struct fs, unsigned long long)
ARG (v2hf, v2hf)
ARG (s2h, struct s2h)
ARG (u2b, union u2b)
#else
RET (s1f, struct s1f, unsigned int)
RET (u1h, union u1h, unsigned short)
RET (s1b, struct s1b, unsigned short)
RET (s2f, struct s2f, unsigned long long)
#endif

int
main (void)
{
#ifdef __LP64__
  check_v2hf ();
  check_s2h ();
  check_u2b ();
  pass_v2hf ();
  pass_s2h ();
  pass_u2b ();
  /* The float and the vector share the first eightbyte.  */
  check_fs ();
#else
  check_s1f ();
  check_u1h ();
  check_s1b ();
  check_s2f ();
#endif
  return 0;
}
