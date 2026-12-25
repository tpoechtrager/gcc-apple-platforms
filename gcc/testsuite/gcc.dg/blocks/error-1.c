/* Misuse of blocks.  */
/* { dg-do compile } */

int
main (void)
{
  int k = 1;
  static int s;
  void (^b) (void) = ^{ k = 2; };	/* { dg-error "read-only" } */
  void (*p) (void) = b;			/* { dg-error "incompatible block pointer" } */
  int (^c) (int) = ^(int x) { return x; };
  void (^d) (void) = c;			/* { dg-error "incompatible" } */
  void *v = b;
  void (^e) (void) = v;
  static __block int bad;		/* { dg-error "not allowed on a static local" } */
  int (^f) = 0;				/* { dg-error "non-function" } */
  return s;
}
