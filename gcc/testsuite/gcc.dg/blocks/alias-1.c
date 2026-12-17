/* A block literal and the byref structure of a __block variable are also
   read through struct types of the Blocks runtime that the program
   declares itself.  Type based alias analysis must not remove the
   stores that initialize them.  */
/* { dg-do run } */
/* { dg-require-effective-target blocks_runtime } */
/* { dg-options "-O2" } */

extern void abort (void);

struct layout
{
  void *isa;
  int flags;
  int reserved;
  void *invoke;
  void *descriptor;
};

struct byref
{
  void *isa;
  struct byref *forwarding;
  int flags;
  unsigned size;
};

struct custom
{
  struct layout layout;
  struct byref *inner;
};

static inline void
check (void (^b) (void))
{
  struct custom *c = (struct custom *) (void *) b;
  if (c->layout.invoke == 0 || c->layout.descriptor == 0)
    abort ();
  if (c->inner->isa != 0 || c->inner->forwarding != c->inner)
    abort ();
}

int
main (void)
{
  __block int i = 0;
  check (^{ ++i; });
  return 0;
}
