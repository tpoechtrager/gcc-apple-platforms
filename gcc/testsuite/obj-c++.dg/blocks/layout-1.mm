/* In Objective-C the descriptor of a block that captures variables has the
   extended layout of Clang: an integer with the number of strong words
   (object pointers and blocks) and byref words, or a string of runs.  A
   __block variable gets the layout bits of its type in its flags.  */
/* { dg-do run } */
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
#define IS_GLOBAL (1 << 28)
#define HAS_SIGNATURE (1 << 30)
#define HAS_EXTENDED_LAYOUT (1u << 31)

/* The layout of the block literal B: the integer, or the string if it is
   not an integer.  */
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
  unsigned long v = *(unsigned long *) d;
  if (!str)
    return v == value;
  const char *s = (const char *) v;
  return v >= 0x1000 && !__builtin_strcmp (s, str);
}

/* The flags of the byref structure that the first capture of the block B
   points to.  */
static unsigned
byref_flags (void *b)
{
  char *p = (char *) b + sizeof (struct block_literal);
  char *br = *(char **) p;
  return *(unsigned *) (br + 2 * sizeof (void *));
}

typedef struct { id a; int b; } S1;

@interface Obj { Class isa; } @end
@implementation Obj @end

id gid;
S1 gs;

#define CHECK(c) do { if (!(c)) abort (); } while (0)

static void
check (id i, Obj *n, Class c, long l, int k, int (^bl) (void))
{
  void (^b) (void);
  id o1 = gid, o2 = gid, o3 = gid, o4 = gid, o5 = gid, o6 = gid, o7 = gid;
  id o8 = gid, o9 = gid, o10 = gid, o11 = gid, o12 = gid, o13 = gid;
  id o14 = gid, o15 = gid, o16 = gid, o17 = gid;
  S1 s = gs;

  b = ^{ (void) k; };
  CHECK (layout_is ((void *) b, 0, ""));
  CHECK (!(((struct block_literal *) (void *) b)->flags & HAS_COPY_DISPOSE));
  b = ^{ (void) i; };
  CHECK (layout_is ((void *) b, 0x100, 0));
  CHECK (((struct block_literal *) (void *) b)->flags & HAS_COPY_DISPOSE);
  b = ^{ (void) k; (void) i; };
  CHECK (layout_is ((void *) b, 0x100, 0));
  b = ^{ (void) i; (void) n; (void) c; (void) l; };
  CHECK (layout_is ((void *) b, 0x300, 0));
  b = ^{ (void) bl; (void) l; (void) i; };
  CHECK (layout_is ((void *) b, 0x200, 0));
  b = ^{ (void) s; (void) i; };
  CHECK (layout_is ((void *) b, 0x200, 0));
  b = ^{ (void) o1; (void) o2; (void) o3; (void) o4; (void) o5; (void) o6;
         (void) o7; (void) o8; (void) o9; (void) o10; (void) o11; (void) o12;
         (void) o13; (void) o14; (void) o15; };
  CHECK (layout_is ((void *) b, 0xf00, 0));
  b = ^{ (void) o1; (void) o2; (void) o3; (void) o4; (void) o5; (void) o6;
         (void) o7; (void) o8; (void) o9; (void) o10; (void) o11; (void) o12;
         (void) o13; (void) o14; (void) o15; (void) o16; };
  CHECK (layout_is ((void *) b, 0, "?"));
  b = ^{ (void) o1; (void) o2; (void) o3; (void) o4; (void) o5; (void) o6;
         (void) o7; (void) o8; (void) o9; (void) o10; (void) o11; (void) o12;
         (void) o13; (void) o14; (void) o15; (void) o16; (void) o17; };
  CHECK (layout_is ((void *) b, 0, "?0"));
}

static void
check_byref (id i)
{
  void (^b) (void);
  __block id v = i;
  __block int w = 1;
  __block int (^vb) (void) = 0;

  b = ^{ v = 0; };
  CHECK (byref_flags ((void *) b) == (HAS_COPY_DISPOSE | (5u << 28)));
  CHECK (layout_is ((void *) b, 0x10, 0));
  b = ^{ w++; };
  CHECK (byref_flags ((void *) b) == (2u << 28));
  b = ^{ vb = 0; };
  CHECK (byref_flags ((void *) b) == (HAS_COPY_DISPOSE | (5u << 28)));
  b = ^{ w++; (void) i; v = 0; };
  CHECK (layout_is ((void *) b, 0x120, 0));
}

int
main (void)
{
  void (^g) (void) = ^{ };
  CHECK (((struct block_literal *) (void *) g)->flags & IS_GLOBAL);
  CHECK (!(((struct block_literal *) (void *) g)->flags & HAS_EXTENDED_LAYOUT));
  check (0, 0, 0, 1, 2, 0);
  check_byref (0);
  return 0;
}
