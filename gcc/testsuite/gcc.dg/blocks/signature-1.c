/* The descriptor of a block has the signature, as with Clang: the return
   type, the size of the arguments and the arguments with their offsets.  */
/* { dg-do compile { target { ! ia32 } } } */

int (^g) (int) = ^(int y) { return y * 2; };

/* BLOCK_IS_GLOBAL | BLOCK_HAS_SIGNATURE.  */
/* { dg-final { scan-assembler "1342177280" } } */
/* { dg-final { scan-assembler "i12@\\?0i8" { target lp64 } } } */
/* { dg-final { scan-assembler "i8@\\?0i4" { target { ! lp64 } } } } */
