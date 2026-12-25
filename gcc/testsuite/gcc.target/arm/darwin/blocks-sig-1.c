/* The signature of a block on 32-bit ARM Darwin spells a 32-bit long as Clang
   does, as l and L, and does not confuse it with int.  */
/* { dg-do compile } */

void (^f1) (long, unsigned long, int) = ^(long a, unsigned long b, int c) { };
long (^f2) (void) = ^long (void) { return 0; };

/* { dg-final { scan-assembler {v16@\?0l4L8i12} } } */
/* { dg-final { scan-assembler {l4@\?0} } } */
