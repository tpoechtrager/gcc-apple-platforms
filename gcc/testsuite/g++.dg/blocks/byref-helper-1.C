// The byref structure of a __block variable of class type has the copy and
// dispose helpers, even if the class has a trivial copy constructor and
// destructor, as in Clang.  Unions, pointers and references have none.
// { dg-do run }
// { dg-require-effective-target blocks_runtime }

#include <Block.h>

extern "C" void abort (void);

struct byref_head
{
  void *isa;
  struct byref_head *forwarding;
  int flags;
  unsigned size;
};

struct block_literal
{
  void *isa;
  int flags;
  int reserved;
  void *invoke;
  void *descriptor;
};

struct plain { int n; };
struct ctor { int n; ctor () : n (1) {} };
union un { int n; float f; };

typedef void (^blk) ();

#define BYREF_HAS_COPY_DISPOSE (1 << 25)

static struct byref_head *
head (blk b)
{
  void **w = (void **) ((char *) b + sizeof (struct block_literal));
  return (struct byref_head *) w[0];
}

#define CHECK(decl, copy)						\
  {									\
    __block decl;							\
    blk b = ^{ (void) &s; };						\
    if (!!(head (b)->flags & BYREF_HAS_COPY_DISPOSE) != (copy))		\
      abort ();								\
    blk c = Block_copy (b);						\
    if (!!(head (c)->flags & BYREF_HAS_COPY_DISPOSE) != (copy))		\
      abort ();								\
    Block_release (c);							\
  }

int
main ()
{
  int i = 0;
  CHECK (int s, 0);
  CHECK (plain s, 1);
  CHECK (ctor s, 1);
  CHECK (un s, 0);
  CHECK (plain *s, 0);
  CHECK (int &s = i, 0);

  // The value survives the copy of the block.
  __block plain p = { 5 };
  blk b = ^{ p.n++; };
  blk c = Block_copy (b);
  c ();
  if (p.n != 6)
    abort ();
  Block_release (c);
  return 0;
}
