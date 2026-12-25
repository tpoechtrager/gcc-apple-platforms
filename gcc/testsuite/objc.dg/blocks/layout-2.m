/* The extended layout of the captured variables of a block matches Clang
   where padding is involved.  A run of object pointers reaches up to the
   next member, so the padding behind it counts as part of the run, except
   behind the last member.  On 32-bit ARM a capture that needs more
   alignment than the header leaves the padding in front of it, and an
   object pointer in that padding is part of the same run.  A union counts
   with its first largest member.  */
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
#define HAS_SIGNATURE (1 << 30)
#define HAS_EXTENDED_LAYOUT (1u << 31)

/* True if the layout of the block literal B is the integer VALUE, or the
   string STR if that is not null.  */
static int
layout_is_1 (void *b, unsigned long value, const char *str)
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

#define W (2 * sizeof (void *))

/* The expected layouts as the arguments VALUE and STR of layout_is_1.  */
#if defined (__arm__)
#define SP_LAYOUT 0, "\x20\x32"
#define STI_LAYOUT 0x200, 0
#define ST_LAYOUT 0, "\x20\x30"
#define IV_LAYOUT 0x300, 0
#define SV_LAYOUT 0, "\x22\x33"
#elif __SIZEOF_POINTER__ == 8
#define SP_LAYOUT 0x300, 0
#define STI_LAYOUT 0x300, 0
#define ST_LAYOUT 0x100, 0
#define IV_LAYOUT 0, "\x21\x30"
#define SV_LAYOUT 0x200, 0
#else
/* The layout of other 32-bit targets is not known.  */
#define NO_EXPECTATION
#define SP_LAYOUT 0, 0
#define STI_LAYOUT 0, 0
#define ST_LAYOUT 0, 0
#define IV_LAYOUT 0, 0
#define SV_LAYOUT 0, 0
#endif
#define U_LAYOUT 0x100, 0
#define UL_LAYOUT 0, ""
#define V_LAYOUT 0, ""

typedef float v4 __attribute__ ((vector_size (16)));
typedef struct { id a; id b __attribute__ ((aligned (W))); } SP;
typedef struct { id a __attribute__ ((aligned (W))); } ST;
typedef struct { id a; v4 v; } SV;
typedef union { char c; id a; } U;
typedef union { id a; long l; char s[2 * sizeof (void *) + 1]; } UL;

@interface Obj { Class isa; } @end
@implementation Obj @end

id gid;
SP gsp;
ST gst;
SV gsv;
U gu;
UL gul;
v4 gv;

#ifdef NO_EXPECTATION
#define CHECK(c) do { (void) (c); } while (0)
#else
#define CHECK(c) do { if (!(c)) abort (); } while (0)
#endif

/* The blocks have different return types: the descriptor of a block is
   shared with blocks of the same size, signature and copy helpers.  */
int
main (void)
{
  id i = gid;
  SP sp = gsp;
  ST st = gst;
  SV sv = gsv;
  U u = gu;
  UL ul = gul;
  v4 v = gv;

  /* The padding between two members of a structure.  */
  char (^b1) (void) = ^char { (void) sp; return 0; };
  CHECK (layout_is_1 ((void *) b1, SP_LAYOUT));
  /* The padding behind a structure, in front of the next capture.  */
  short (^b2) (void) = ^short { (void) st; (void) i; return 0; };
  CHECK (layout_is_1 ((void *) b2, STI_LAYOUT));
  /* The padding behind the last member is not part of the layout.  */
  int (^b3) (void) = ^int { (void) st; return 0; };
  CHECK (layout_is_1 ((void *) b3, ST_LAYOUT));
  long (^b4) (void) = ^long { (void) u; return 0; };
  CHECK (layout_is_1 ((void *) b4, U_LAYOUT));
  /* The union is as large as its array, which has no object.  */
  float (^b5) (void) = ^float { (void) ul; return 0; };
  CHECK (layout_is_1 ((void *) b5, UL_LAYOUT));
  /* On 32-bit ARM, the vector is at offset 32 and the header has 20 bytes.  */
  double (^b6) (void) = ^double { (void) i; (void) v; return 0; };
  CHECK (layout_is_1 ((void *) b6, IV_LAYOUT));
  long long (^b7) (void) = ^long long { (void) v; return 0; };
  CHECK (layout_is_1 ((void *) b7, V_LAYOUT));
  unsigned char (^b8) (void) = ^unsigned char { (void) sv; return 0; };
  CHECK (layout_is_1 ((void *) b8, SV_LAYOUT));
  return 0;
}
