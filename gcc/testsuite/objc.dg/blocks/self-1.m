/* A block in a method captures 'self' when it uses an instance variable,
   'self' or a message to 'self'.  The block retains the object when it is
   copied.  */
/* { dg-do run } */
/* { dg-require-effective-target blocks_runtime } */

#include <Block.h>
#include <objc/runtime.h>

extern void abort (void);

struct block_rr
{
  unsigned long size;
  void (*retain) (const void *);
  void (*release) (const void *);
  void (*destruct) (const void *);
};
extern void _Block_use_RR2 (const struct block_rr *);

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

@interface Obj
{
@public
  Class isa;
  int val;
}
+ (id) make;
- (int (^) (int)) adder;
- (int) zero;
- (int) twice;
+ (int (^) (void)) classBlock;
+ (int) number;
@end

@implementation Obj
+ (id) make
{
  return class_createInstance (self, 0);
}
- (int) zero
{
  return 0;
}
- (int (^) (int)) adder
{
  return Block_copy (^(int x) { val += x; return val + [self zero]; });
}
- (int) twice
{
  int (^b) (int) = ^(int x) { return self->val * 2 + x; };
  return b (1);
}
+ (int) number
{
  return 7;
}
+ (int (^) (void)) classBlock
{
  return Block_copy (^{ return [self number] + 1; });
}
@end

int
main (void)
{
  struct block_rr cb = { sizeof cb, do_retain, do_release, do_destruct };
  _Block_use_RR2 (&cb);

  Obj *o = [Obj make];
  o->val = 10;
  int (^a) (int) = [o adder];
  if (retains != 1)
    abort ();
  if (a (5) != 15 || a (1) != 16 || o->val != 16)
    abort ();
  Block_release (a);
  if (releases != 1)
    abort ();
  if ([o twice] != 33)
    abort ();
  int (^c) (void) = [Obj classBlock];
  if (c () != 8)
    abort ();
  Block_release (c);
  return 0;
}
