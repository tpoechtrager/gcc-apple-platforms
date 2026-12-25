/* Blocks are on by default on Darwin, as with Clang, and -fno-blocks turns
   them off.  */
/* { dg-do compile } */

#ifndef __BLOCKS__
# error "blocks are not on by default"
#endif

int
f (int k)
{
  int (^b) (int) = ^(int x) { return x + k; };
  return b (1);
}

int (^g) (int) = ^(int y) { return y * 2; };

/* BLOCK_HAS_SIGNATURE is set, as with Clang.  */
/* { dg-final { scan-assembler "@\\?0i8" { target lp64 } } } */
/* { dg-final { scan-assembler "@\\?0i4" { target ilp32 } } } */
