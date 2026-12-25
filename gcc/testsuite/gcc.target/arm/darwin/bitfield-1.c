/* Test that a bit-field as wide as its type does not get the alignment of the
   type: the layout of Clang for iOS, which the offsets of the other
   members and the size of the structure show.  */
/* { dg-do compile } */
/* { dg-options "-std=gnu99" } */

union u1 { char c; int a : 32; };
union u2 { char c; short a : 16; };
union u3 { int a : 32; char c[5]; };
union u4 { long long a : 64; char c; };
struct s1 { int a : 32; int b : 32; char d; };
struct s2 { short a : 16; short b : 16; char d; };
struct s3 { int : 32; char c; };
struct s4 { char c; int a : 32; char d; };
struct s5 { long long a : 64; char d; };

#define CHECK(NAME, X) typedef char NAME[(X) ? 1 : -1]

CHECK (c1, sizeof (union u1) == 4 && __alignof__ (union u1) == 1);
CHECK (c2, sizeof (union u2) == 2 && __alignof__ (union u2) == 1);
CHECK (c3, sizeof (union u3) == 5 && __alignof__ (union u3) == 1);
CHECK (c4, sizeof (union u4) == 8 && __alignof__ (union u4) == 1);
CHECK (c5, sizeof (struct s1) == 9 && __alignof__ (struct s1) == 1);
CHECK (c6, sizeof (struct s2) == 5 && __alignof__ (struct s2) == 1);
CHECK (c7, sizeof (struct s3) == 5 && __alignof__ (struct s3) == 1);
CHECK (c8, sizeof (struct s4) == 6 && __alignof__ (struct s4) == 1);
CHECK (c9, sizeof (struct s5) == 9 && __alignof__ (struct s5) == 1);
