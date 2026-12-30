/* With -fclang-abi-compat=4, _Alignof gives the preferred alignment of a
   type, as in Clang 4, while _Alignas with a type keeps the alignment of
   the ABI.  They differ for i386 and 32-bit ARM.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-std=c11 -fclang-abi-compat=4" } */

struct member_d { char c; double x; };
struct member_ll { char c; long long x; };

#define CHECK(T, NAME)							\
  _Static_assert (_Alignof (T) == 8, "_Alignof");			\
  _Static_assert (_Alignof (T[3]) == 8, "_Alignof array");		\
  struct as_type_##NAME { char c; _Alignas (T) char x; };		\
  _Static_assert (__builtin_offsetof (struct as_type_##NAME, x)		\
		  == __builtin_offsetof (struct member_##NAME, x),	\
		  "_Alignas (T)");					\
  struct as_value_##NAME { char c; _Alignas (_Alignof (T)) char x; };	\
  _Static_assert (__builtin_offsetof (struct as_value_##NAME, x) == 8,	\
		  "_Alignas (_Alignof (T))")

CHECK (double, d);
CHECK (long long, ll);
_Static_assert (_Alignof (_Complex double) == 8, "_Complex double");

/* A complex type under _Atomic has no preferred alignment, neither for
   _Alignof nor for __alignof__, while _Atomic double has one.  */
#if defined (__i386__) || (defined (__arm__) && !defined (__ARM_ARCH_7K__))
#define COMPLEX_ALIGN 4
#elif defined (__arm__)
#define COMPLEX_ALIGN 8
#else
#define COMPLEX_ALIGN 16
#endif
typedef _Atomic (_Complex double) atomic_cd;
_Static_assert (_Alignof (atomic_cd) == COMPLEX_ALIGN, "_Atomic _Complex");
_Static_assert (__alignof__ (atomic_cd) == COMPLEX_ALIGN, "__alignof__");
_Static_assert (__alignof__ (atomic_cd[2]) == COMPLEX_ALIGN, "array");
_Static_assert (_Alignof (_Atomic double) == 8, "_Atomic double");

double *p;
_Static_assert (_Alignof (*p) == 8, "expression");
