/* The extended layout of the captured variables of a block, and the layout
   string of a __block variable, match Clang where an array has no
   elements, where objects are in nested structures and where a class has
   a base class or a table pointer.  A member that is
   an array without elements ends the run of objects in front of it,
   unless its elements are objects.  The objects of a __block variable of a
   structure type are unretained, those in a structure inside it are
   strong.  A member without a name that is the last one counts as bytes
   that are not objects.  Only the data members that a class declares
   count, not the table pointer and not the members of a base class.  */
/* { dg-do run } */
/* { dg-additional-options "-Wno-pedantic -fno-rtti" } */
/* { dg-require-effective-target blocks_runtime } */

#include <stdlib.h>

struct block_literal
{
  void *isa;
  int flags;
  int reserved;
  void *invoke;
  struct block_descriptor *descriptor;
};

struct block_descriptor
{
  unsigned long reserved;
  unsigned long size;
};

#define HAS_COPY_DISPOSE (1 << 25)
#define HAS_SIGNATURE (1 << 30)
#define HAS_EXTENDED_LAYOUT (1u << 31)

/* True if V is the integer VALUE, or the string STR if that is not
   null.  */
static int
value_is (unsigned long v, unsigned long value, const char *str)
{
  if (!str)
    return v == value;
  return v >= 0x1000 && !__builtin_strcmp ((const char *) v, str);
}

/* True if the layout of the block literal B is the integer VALUE, or the
   string STR if that is not null.  */
static int
layout_is (void *b, unsigned long value, const char *str)
{
  struct block_literal *l = (struct block_literal *) b;
  unsigned flags = l->flags;
  if (!(flags & HAS_EXTENDED_LAYOUT) || !(flags & HAS_SIGNATURE))
    return 0;
  char *d = (char *) l->descriptor + 2 * sizeof (unsigned long);
  if (flags & HAS_COPY_DISPOSE)
    d += 2 * sizeof (void *);
  d += sizeof (void *);
  return value_is (*(unsigned long *) d, value, str);
}

/* True if the layout of the __block variable that is the first capture of
   the block B is the integer VALUE, or the string STR if that is not null.
   The structure has the layout behind the two helper functions.  */
static int
byref_layout_is (void *b, unsigned long value, const char *str)
{
  char *p = (char *) b + sizeof (struct block_literal);
  char *br = *(char **) p;
  unsigned flags = *(unsigned *) (br + 2 * sizeof (void *));
  if (((flags >> 28) & 0xf) != 1)
    return 0;
  br += 2 * sizeof (void *) + 8;
  if (flags & HAS_COPY_DISPOSE)
    br += 2 * sizeof (void *);
  return value_is (*(unsigned long *) br, value, str);
}

typedef struct { id a; char z[0]; id b; } E0;
typedef struct { char z[0]; id a; } E1;
typedef struct { id a; char z[0]; } E2;
typedef struct { id a; char c; char z[0]; id b; } E4;
typedef struct { id a; id z[0]; id b; } E5;
typedef struct { id a; char z[0]; char y[0]; id b; } E6;
typedef struct { E0 s; id o; } E7;
typedef struct { id a; int b; } S1;
typedef struct { int x; S1 in; id z; } N1;
typedef struct { S1 in; } N2;
typedef struct { id a[2]; char z[0]; id b[2]; } N3;
typedef struct { id a; union { id b; int i; }; id c; } A1;
typedef struct { int x; union { id b; int i; }; } A2;
typedef struct { id a; int d : 5; } B1;
typedef struct { id a; } O1;

struct Base { id a; int x; };
struct Derived : Base { id b; };
struct Virt { virtual void f () {} id a; };
struct VDerived : Virt { id b; };
struct VOnly { virtual void f () {} int i; };
struct DerivedI : Base { int c; };

@interface Obj { Class isa; } @end
@implementation Obj @end

id gid;
E0 ge0;
E1 ge1;
E2 ge2;
E4 ge4;
E5 ge5;
E6 ge6;
E7 ge7;
A1 ga1;
A2 ga2;
B1 gb1;
Derived gd;
VDerived gvd;
VOnly gvo;
DerivedI gdi;
O1 go1;

#define CHECK(c) do { if (!(c)) abort (); } while (0)

/* The blocks have different return types: the descriptor of a block is
   shared with blocks of the same size, signature and copy helpers.  */
static void
check_block (void)
{
  id i = gid;
  E0 e0 = ge0;
  E1 e1 = ge1;
  E2 e2 = ge2;
  E4 e4 = ge4;
  E5 e5 = ge5;
  E6 e6 = ge6;
  E7 e7 = ge7;
  A1 a1 = ga1;
  A2 a2 = ga2;
  B1 bf = gb1;
  O1 o1 = go1;
  Derived d = gd;
  VDerived vd = gvd;
  VOnly vo = gvo;
  DerivedI di = gdi;

  /* An array without elements ends the run of objects.  */
  char (^b0) (void) = ^char { (void) e0; return 0; };
  CHECK (layout_is ((void *) b0, 0, "\x30\x30"));
  short (^b1) (void) = ^short { (void) e1; return 0; };
  CHECK (layout_is ((void *) b1, 0x100, 0));
  int (^b2) (void) = ^int { (void) e2; return 0; };
  CHECK (layout_is ((void *) b2, 0x100, 0));
  long long (^b4) (void) = ^long long { (void) e4; return 0; };
  CHECK (layout_is ((void *) b4, 0, "\x30\x20\x30"));
  /* Not if its elements are objects.  */
  float (^b5) (void) = ^float { (void) e5; return 0; };
  CHECK (layout_is ((void *) b5, 0x200, 0));
  double (^b6) (void) = ^double { (void) e6; return 0; };
  CHECK (layout_is ((void *) b6, 0, "\x30\x30"));
  /* Also in a structure inside a structure, and in front of an object.  */
  unsigned char (^b7) (void) = ^unsigned char { (void) e7; return 0; };
  CHECK (layout_is ((void *) b7, 0, "\x30\x31"));
  unsigned short (^b8) (void) = ^unsigned short { (void) e0; (void) i;
						  return 0; };
  CHECK (layout_is ((void *) b8, 0, "\x31\x30"));
  /* A member without a name or a bit-field counts when it is the last
     one, as bytes that are not objects.  */
  unsigned (^b9) (void) = ^unsigned { (void) a1; return 0; };
  CHECK (layout_is ((void *) b9, 0x300, 0));
  unsigned long (^b10) (void) = ^unsigned long { (void) a2; (void) i;
						 return 0; };
  CHECK (layout_is ((void *) b10, 0x100, 0));
  unsigned long long (^b11) (void) = ^unsigned long long { (void) bf;
							   (void) o1;
							   return 0; };
  CHECK (layout_is ((void *) b11, 0, "\x30\x20\x30"));
  /* A class has the objects of its own members, not those of the base
     class, and not the table pointer.  */
  char (^b12) (void) = ^char { (void) d; return 0; };
  CHECK (layout_is ((void *) b12, 0x100, 0));
  short (^b13) (void) = ^short { (void) vd; return 0; };
  CHECK (layout_is ((void *) b13, 0x100, 0));
  int (^b14) (void) = ^int { (void) di; return 0; };
  CHECK (layout_is ((void *) b14, 0, ""));
  long (^b15) (void) = ^long { (void) vo; return 0; };
  CHECK (layout_is ((void *) b15, 0, ""));
  /* The gap in front of the first member of a class is part of the run
     of the object in front of it.  */
  float (^b16) (void) = ^float { (void) vd; (void) i; return 0; };
  CHECK (layout_is ((void *) b16, 0x400, 0));
}

static void
check_byref (id i)
{
  void (^b) (void);
  __block N1 n1;
  __block N2 n2;
  __block N3 n3;
  __block E0 e0;
  __block E6 e6;
  __block A1 a1;
  __block A2 a2;
  __block B1 bf;
  __block Derived d;
  __block VDerived vd;
  __block VOnly vo;
  __block id v = i;

  /* The object in the structure inside is strong.  */
  b = ^{ n1.x = 0; };
  CHECK (byref_layout_is ((void *) b, 0, "\x20\x30\x20\x60"));
  b = ^{ n2.in.b = 0; };
  CHECK (byref_layout_is ((void *) b, 0x100, 0));
  /* The arrays are members of the structure of the variable.  */
  b = ^{ n3.a[0] = 0; };
  CHECK (byref_layout_is ((void *) b, 0, "\x61\x61"));
  b = ^{ e0.a = 0; };
  CHECK (byref_layout_is ((void *) b, 0, "\x60\x60"));
  b = ^{ e6.a = 0; };
  CHECK (byref_layout_is ((void *) b, 0, "\x60\x60"));
  b = ^{ a1.a = 0; };
  CHECK (byref_layout_is ((void *) b, 0, "\x62"));
  b = ^{ a2.x = 0; };
  CHECK (byref_layout_is ((void *) b, 0, ""));
  b = ^{ bf.a = 0; };
  CHECK (byref_layout_is ((void *) b, 0, "\x60"));
  b = ^{ d.b = 0; };
  CHECK (byref_layout_is ((void *) b, 0, "\x60"));
  b = ^{ vd.b = 0; };
  CHECK (byref_layout_is ((void *) b, 0, "\x60"));
  b = ^{ vo.i = 0; };
  CHECK (byref_layout_is ((void *) b, 0, ""));
  /* An object pointer has no layout string of its own.  */
  b = ^{ v = 0; };
  CHECK (!byref_layout_is ((void *) b, 0, 0));
}

int
main (void)
{
  check_block ();
  check_byref (0);
  return 0;
}
