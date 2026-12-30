/* Test that vectors have their natural alignment, up to 16 bytes, and 8 byte
   scalars have the alignment of a word, as in Clang.  */
/* { dg-do compile } */
/* { dg-options "-std=gnu11" } */

typedef int v2si __attribute__ ((vector_size (8)));
typedef short v4hi __attribute__ ((vector_size (8)));
typedef int v4si __attribute__ ((vector_size (16)));
typedef char v16qi __attribute__ ((vector_size (16)));
typedef float v4sf __attribute__ ((vector_size (16)));
typedef long long v2di __attribute__ ((vector_size (16)));

#define CHECK(NAME, X) typedef char NAME[(X) ? 1 : -1]

CHECK (v1, _Alignof (v2si) == 8 && _Alignof (v4hi) == 8);
CHECK (v2, _Alignof (v4si) == 16 && _Alignof (v16qi) == 16);
CHECK (v3, _Alignof (v4sf) == 16 && _Alignof (v2di) == 16);
CHECK (v4, sizeof (struct { char c; v4si v; }) == 32);
CHECK (v5, __builtin_offsetof (struct { char c; v2si v; }, v) == 8);
CHECK (v6, __builtin_offsetof (struct { char c; v4si v; }, v) == 16);
CHECK (v7, _Alignof (struct { char c; v4si v; }) == 16);
CHECK (v8, sizeof (v4si[3]) == 48 && _Alignof (v4si[3]) == 16);

CHECK (s1, _Alignof (long long) == 4 && _Alignof (double) == 4);
CHECK (s2, _Alignof (_Complex double) == 4 && _Alignof (_Complex float) == 4);
CHECK (s3, __builtin_offsetof (struct { char c; long long x; }, x) == 4);
CHECK (s4, __builtin_offsetof (struct { char c; double x; }, x) == 4);
CHECK (s5, __builtin_offsetof (struct { char c; _Complex double x; }, x) == 4);
CHECK (s6, _Alignof (long long[4]) == 4 && _Alignof (struct { long long x; }) == 4);
CHECK (s7, _Alignof (long double) == 4);
CHECK (s8, _Alignof (struct { char c; double d[2]; }) == 4);
CHECK (s9, __BIGGEST_ALIGNMENT__ == 4);

/* { dg-additional-options "-fclang-abi-compat=latest" { target *-*-darwin* } } */
