/* Test the alignment of the types of armv7k: 8 bytes for the types of 8 bytes,
   16 for vectors of 16 bytes, and that bit-fields and packed structures are
   as in the APCS.  */
/* { dg-do compile } */
/* { dg-additional-options "-std=gnu11 -arch armv7k" } */

typedef int v4si __attribute__ ((vector_size (16)));
struct s1 { char c; double d; };
struct s2 { char c; long long l; };
struct s3 { char c; v4si v; };
struct s4 { char a; int b : 3; char c; };
struct s5 { char c; long long l : 3; char d; };
struct __attribute__ ((packed)) s6 { char c; double d; };
struct s7 { char c; _Complex double d; };

_Static_assert (_Alignof (double) == 8, "double");
_Static_assert (_Alignof (long long) == 8, "long long");
_Static_assert (_Alignof (long double) == 8 && sizeof (long double) == 8, "long double");
_Static_assert (_Alignof (v4si) == 16, "v4si");
_Static_assert (sizeof (struct s1) == 16 && _Alignof (struct s1) == 8, "s1");
_Static_assert (sizeof (struct s2) == 16 && _Alignof (struct s2) == 8, "s2");
_Static_assert (sizeof (struct s3) == 32 && _Alignof (struct s3) == 16, "s3");
_Static_assert (sizeof (struct s4) == 3 && _Alignof (struct s4) == 1, "s4");
_Static_assert (sizeof (struct s5) == 3 && _Alignof (struct s5) == 1, "s5");
_Static_assert (sizeof (struct s6) == 9 && _Alignof (struct s6) == 1, "s6");
_Static_assert (sizeof (struct s7) == 24 && _Alignof (struct s7) == 8, "s7");

int dummy;
