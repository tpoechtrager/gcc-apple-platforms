/* A vector of 32 bytes or more goes to a stack slot that is aligned to the
   widest vector register of the function, as with Clang.  */
/* { dg-do compile { target { ia32 && *-*-darwin* } } } */
/* { dg-options "-O2 -mno-avx -maccumulate-outgoing-args" } */

typedef int v8si __attribute__ ((vector_size (32)));
typedef int v16si __attribute__ ((vector_size (64)));

extern void s (int, ...);
extern void a (int, ...);
extern void z (int, ...);

void
fs (v8si *p)
{
  s (1, *p);
}

__attribute__ ((target ("avx"))) void
fa (v8si *p)
{
  a (1, *p);
}

__attribute__ ((target ("avx512f"))) void
fz (v16si *p)
{
  z (1, *p);
}

/* The vector ends at byte 48 of the outgoing arguments in fs.  */
/* { dg-final { scan-assembler "movl\t%\[a-z\]+, 44\\(%esp\\)" } } */
/* { dg-final { scan-assembler "vmovdq\[au\]\t%ymm\[0-9\], 32\\(%esp\\)" } } */
/* { dg-final { scan-assembler "vmovdq\[au\](?:32|64)\t%zmm\[0-9\], 64\\(%esp\\)" } } */
