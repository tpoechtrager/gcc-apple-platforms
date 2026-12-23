/* ARM Darwin returns a small _BitInt extended to 32 bits.  A conversion of the
   return value to fewer bits or to the other sign must extend it again, so the
   call is not a tail call.  */
/* { dg-do compile { target { bitint && { aarch64*-*-darwin* arm*-*-darwin* } } } } */
/* { dg-options "-O2 -std=c23 -fdump-tree-optimized" } */

_BitInt(20) s20 (void);
unsigned _BitInt(20) u20 (void);

_BitInt(18) narrow (void) { return s20 (); }
unsigned _BitInt(18) narrow_unsigned (void) { return u20 (); }
unsigned _BitInt(20) to_unsigned (void) { return s20 (); }
_BitInt(20) to_signed (void) { return u20 (); }

/* { dg-final { scan-tree-dump-not "tail call" "optimized" } } */
