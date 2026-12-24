/* The alignment of a generic vector is capped by the widest vector of the
   command line, as in Clang.  The types of the intrinsics keep theirs.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-mavx -mno-avx512f" } */

#include <immintrin.h>

typedef float v8 __attribute__ ((vector_size (8)));
typedef float v16 __attribute__ ((vector_size (16)));
typedef float v32 __attribute__ ((vector_size (32)));
typedef char c64 __attribute__ ((vector_size (64)));
typedef long long l128 __attribute__ ((vector_size (128)));

_Static_assert (_Alignof (v8) == 8, "");
_Static_assert (_Alignof (v16) == 16, "");
_Static_assert (_Alignof (v32) == 32, "");
_Static_assert (_Alignof (c64) == 32, "");
_Static_assert (_Alignof (l128) == 32, "");

struct s { char c; v32 v; };
_Static_assert (sizeof (struct s) == 64, "");

/* A target attribute does not change the alignment of a type.  */
__attribute__ ((target ("avx512f"))) int
f (void)
{
  typedef int local __attribute__ ((vector_size (32)));
  _Static_assert (_Alignof (local) == 32, "");
  return _Alignof (v32);
}

_Static_assert (_Alignof (__m256) == 32, "");
_Static_assert (_Alignof (__m256d) == 32, "");
_Static_assert (_Alignof (__m256i) == 32, "");
_Static_assert (_Alignof (__m256h) == 32, "");
_Static_assert (_Alignof (__m256bh) == 32, "");
_Static_assert (_Alignof (__m512) == 64, "");
_Static_assert (_Alignof (__m512d) == 64, "");
_Static_assert (_Alignof (__m512i) == 64, "");
_Static_assert (_Alignof (__m512h) == 64, "");
_Static_assert (_Alignof (__m512bh) == 64, "");
