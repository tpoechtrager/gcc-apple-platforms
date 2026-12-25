/* The captured variables follow the header of the block literal as Clang
   orders them: the variables with the largest alignment first, among
   those of the same alignment blocks, then __block variables, then the
   others, each in the order of first use.  The size in the descriptor does
   not include the padding behind the last variable.  */
/* { dg-do run } */
/* { dg-require-effective-target blocks_runtime } */

extern void abort (void);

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

typedef int (^intblk) (void);

static void
check (long z, intblk b, char c, void *p)
{
  __block long q = 3;
  void (^blk) (void) = ^{ (void) z; (void) b; (void) c; (void) p; q++; };
  void **w = (void **) ((char *) blk + sizeof (struct block_literal));
  /* The block is the first, the __block variable the second one.  */
  if (w[0] != (void *) b)
    abort ();
  if (((void **) w[1])[1] != w[1])
    abort ();
  if (w[2] != (void *) z || w[3] != p)
    abort ();
  if (*(char *) &w[4] != c)
    abort ();
  struct block_literal *l = (struct block_literal *) blk;
  if (l->descriptor->size
      != sizeof (struct block_literal) + 4 * sizeof (void *) + 1)
    abort ();
}

int
main (void)
{
  intblk b = ^{ return 1; };
  check (7, b, 'x', (void *) &b);
  return 0;
}
