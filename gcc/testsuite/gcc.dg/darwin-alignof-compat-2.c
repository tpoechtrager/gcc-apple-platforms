/* By default, _Alignof gives the alignment of the ABI, which is that of a
   member of a structure.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-std=c11" } */

struct member_d { char c; double x; };
struct member_ll { char c; long long x; };

_Static_assert (_Alignof (double)
		== __builtin_offsetof (struct member_d, x), "double");
_Static_assert (_Alignof (long long)
		== __builtin_offsetof (struct member_ll, x), "long long");

/* { dg-additional-options "-fclang-abi-compat=latest" { target *-*-darwin* } } */
