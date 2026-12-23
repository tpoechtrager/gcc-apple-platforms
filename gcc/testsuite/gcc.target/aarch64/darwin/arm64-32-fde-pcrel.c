/* The start of a function in an FDE is a PC-relative difference.  Going
   through the GOT made ld64 fail with "sectionForAddress" for an object file
   with a few dozen functions, when the assembler does not make the unwind
   tables.  */
/* { dg-do compile } */
/* { dg-require-effective-target ilp32 } */
/* { dg-options "-O0 -fno-dwarf2-cfi-asm" } */

int g (int);

int
f (int x)
{
  return g (x) + 1;
}

/* { dg-final { scan-assembler {\.long\tLFB0-\.} } } */
/* { dg-final { scan-assembler-not {LFB0@GOT} } } */
