/* A __block variable of class type has the copy and dispose helpers and an
   extended layout in its byref structure, as in Clang: the structure that
   has the object pointers, unions and references have their own flags.  */
/* { dg-do run } */
/* { dg-require-effective-target blocks_runtime } */

#include <Block.h>
#include <stdlib.h>

struct byref_head
{
  void *isa;
  struct byref_head *forwarding;
  int flags;
  unsigned size;
};

struct plain { int n; };
struct objs { id o; int n; };
struct ctor { int n; ctor () : n (1) {} };
union un { int n; id o; };

typedef void (^blk) (void);

#define BYREF_HAS_COPY_DISPOSE (1 << 25)
#define LAYOUT_MASK (0xf << 28)
#define LAYOUT_EXTENDED (1 << 28)
#define LAYOUT_NON_OBJECT (2 << 28)
#define LAYOUT_UNRETAINED (5 << 28)

struct block_literal
{
  void *isa;
  int flags;
  int reserved;
  void *invoke;
  void *descriptor;
};

static struct byref_head *
head (blk b)
{
  void **w = (void **) ((char *) b + sizeof (struct block_literal));
  return (struct byref_head *) w[0];
}

#define CHECK(decl, want, copy)						\
  {									\
    __block decl;							\
    blk b = ^{ (void) &s; };						\
    if ((head (b)->flags & (LAYOUT_MASK | BYREF_HAS_COPY_DISPOSE))	\
	!= (want))							\
      abort ();								\
    blk c = Block_copy (b);						\
    if (!!(head (c)->flags & BYREF_HAS_COPY_DISPOSE) != (copy))		\
      abort ();								\
    Block_release (c);							\
  }

int
main (void)
{
  CHECK (int s, LAYOUT_NON_OBJECT, 0);
  CHECK (id s, LAYOUT_UNRETAINED | BYREF_HAS_COPY_DISPOSE, 1);
  CHECK (plain s, LAYOUT_EXTENDED | BYREF_HAS_COPY_DISPOSE, 1);
  CHECK (objs s, LAYOUT_EXTENDED | BYREF_HAS_COPY_DISPOSE, 1);
  CHECK (ctor s, LAYOUT_EXTENDED | BYREF_HAS_COPY_DISPOSE, 1);
  CHECK (un s, LAYOUT_EXTENDED, 0);
  CHECK (plain *s, LAYOUT_NON_OBJECT, 0);
  return 0;
}
