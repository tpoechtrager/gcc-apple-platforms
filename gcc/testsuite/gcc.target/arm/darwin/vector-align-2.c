/* Test that a vector passed in registers and kept in the frame, which is
   aligned to a word, is moved without an alignment hint and without an
   internal error at -O0, and that a vector with the alignment of its type is
   moved with it.  */
/* { dg-do compile } */
/* { dg-options "-O0 -marm" } */

typedef int v4si __attribute__ ((vector_size (16)));
extern void use (void *);

v4si f (v4si x, v4si y)
{
  v4si a = x + y;
  use (&a);
  return a * y;
}

/* { dg-final { scan-assembler-not "\\\[sp\[^\]\]*:" } } */
/* { dg-final { scan-assembler-not "\\\[r7\[^\]\]*:" } } */
