/* The layout of unnamed bit-fields, as Clang does it on Darwin for arm64
   (macOS, iOS, simulators).  An unnamed bit-field, also one of zero width,
   places the next field at the alignment of its type, but it does not raise
   the alignment of the structure.  AAPCS64 (and Clang for aarch64-linux)
   says that it does.  */

typedef unsigned char T16 __attribute__ ((aligned (16)));

#define CHECK(S, SIZE, ALIGN) \
  _Static_assert (sizeof (S) == SIZE, "size of " #S); \
  _Static_assert (_Alignof (S) == ALIGN, "alignment of " #S)

struct z1 { char a; long : 0; char b; };
CHECK (struct z1, 9, 1);
_Static_assert (__builtin_offsetof (struct z1, b) == 8, "offset of z1.b");

struct z2 { char a; T16 : 0; };
CHECK (struct z2, 16, 1);

struct z3 { char a; T16 : 0; char b; };
CHECK (struct z3, 17, 1);
_Static_assert (__builtin_offsetof (struct z3, b) == 16, "offset of z3.b");

struct z4 { char a; short : 0; char b; };
CHECK (struct z4, 3, 1);

struct z5 { char a; int : 0; char b; };
CHECK (struct z5, 5, 1);

struct z6 { char a; long long : 0; char b; };
CHECK (struct z6, 9, 1);

struct z7 { char a; char : 0; char b; };
CHECK (struct z7, 2, 1);

struct z8 { char a : 3; long : 0; char b : 2; };
CHECK (struct z8, 9, 1);

struct z9 { char a; long : 0; };
CHECK (struct z9, 8, 1);

/* A named bit-field still sets the alignment of the structure.  */
struct z11 { int a : 3; int : 0; int b : 3; };
CHECK (struct z11, 8, 4);

/* Unnamed bit-fields of nonzero width.  */
struct z12 { char a; int : 5; char b; };
CHECK (struct z12, 3, 1);

struct z13 { char a; long : 5; char b; };
CHECK (struct z13, 3, 1);

struct z14 { char a; long : 9; char b; };
CHECK (struct z14, 4, 1);

struct n2 { char a; long long x : 3; char b; };
CHECK (struct n2, 8, 8);

/* With the packed attribute.  */
struct p1 { char a; long : 0; char b; } __attribute__ ((packed));
CHECK (struct p1, 9, 1);

struct p2 { char a; int : 0; char b; } __attribute__ ((packed));
CHECK (struct p2, 5, 1);

/* Mixed with named bit-fields.  */
struct m1 { char a; long : 0; int x : 4; char b; };
CHECK (struct m1, 12, 4);

struct m2 { char a; long x : 4; long : 0; char b; };
CHECK (struct m2, 16, 8);

struct m3 { char c; short x : 4; int : 0; short y; };
CHECK (struct m3, 6, 2);

struct m4 { short a : 4; long : 0; short y : 4; };
CHECK (struct m4, 10, 2);

struct m5 { char a; int : 0; short y : 4; };
CHECK (struct m5, 6, 2);

struct m6 { char a; T16 : 0; short y : 4; };
CHECK (struct m6, 18, 2);
