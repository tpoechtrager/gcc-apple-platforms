/* A block that captures object pointers retains them when it is copied and
   releases them with the last release of the copy, and a __block variable
   of object type is not retained, as in Clang without ARC.  */
/* { dg-do run } */
/* { dg-require-effective-target blocks_runtime } */

#include <Block.h>

extern void abort (void);

struct block_rr
{
  unsigned long size;
  void (*retain) (const void *);
  void (*release) (const void *);
  void (*destruct) (const void *);
};
extern void _Block_use_RR2 (const struct block_rr *);

@interface Obj { Class isa; } @end
@implementation Obj @end

static int retains, releases;

static void
do_retain (const void *p)
{
  retains++;
}

static void
do_release (const void *p)
{
  releases++;
}

static void
do_destruct (const void *p)
{
}

static void (^keep (id a, Class c, Obj *n, int k)) (void)
{
  return Block_copy (^{ (void) a; (void) c; (void) n; (void) k; });
}

int
main (void)
{
  struct block_rr cb = { sizeof cb, do_retain, do_release, do_destruct };
  _Block_use_RR2 (&cb);

  void (^h) (void) = keep ((id) 0x10, (Class) 0x20, (Obj *) 0x30, 4);
  if (retains != 3 || releases != 0)
    abort ();
  void (^h2) (void) = Block_copy (h);
  if (retains != 3)
    abort ();
  Block_release (h2);
  Block_release (h);
  if (releases != 3)
    abort ();

  __block id v = (id) 0x10;
  void (^b2) (void) = ^{ v = 0; };
  void (^h3) (void) = Block_copy (b2);
  b2 ();
  if (retains != 3 || v != 0)
    abort ();
  Block_release (h3);
  if (releases != 3)
    abort ();
  return 0;
}
