/* The signature of a block spells the Objective-C types as Clang does: @
   for 'id', # for Class, : for SEL, and the class name and protocols of
   an object pointer that is a parameter or the result.  */
/* { dg-do run { target lp64 } } */
/* { dg-require-effective-target blocks_runtime } */
/* { dg-additional-options "-std=gnu++11" } */

#include <string.h>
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

@interface NSObject { Class isa; }
@end
@protocol P
@end

struct S { NSObject *a; id b; SEL c; Class d; };

static const char *
signature (void *b)
{
  struct block_literal *l = (struct block_literal *) b;
  if (!(l->flags & HAS_SIGNATURE))
    abort ();
  char *d = (char *) l->descriptor + 2 * sizeof (unsigned long);
  if (l->flags & HAS_COPY_DISPOSE)
    d += 2 * sizeof (void *);
  return *(const char **) d;
}

#define CHECK(b, str) \
  do { \
    auto blk = b; \
    if (strcmp (signature ((void *) blk), str)) \
      abort (); \
  } while (0)

int
main (void)
{
  id o = 0;
  CHECK (^id (void) { return o; }, "@8@?0");
  CHECK (^NSObject *(void) { return 0; }, "@\"NSObject\"8@?0");
  CHECK (^SEL (void) { return 0; }, ":8@?0");
  CHECK (^(id a, NSObject *b, Class c, SEL d) { (void) o; },
	 "v40@?0@8@\"NSObject\"16#24:32");
  CHECK (^(id<P> a, NSObject<P> *b, Class<P> c) { (void) o; },
	 "v32@?0@\"<P>\"8@\"NSObject<P>\"16#24");
  CHECK (^(struct S s, NSObject **p, id *q, SEL *r, Class *t) { (void) o; },
	 "v72@?0{S=@@:#}8^@40^@48^:56^#64");
  return 0;
}
